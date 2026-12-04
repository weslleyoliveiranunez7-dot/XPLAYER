#include "covers.h"

#include <stdlib.h>
#include <string.h>

#include "library.h"
#include "player.h"
#include "xsdk/gpu.h"
#include "xsdk/log.h"
#include "xsdk/thread.h"

enum {
	SLOTS = 96, // texturas de 64 KiB na GPU
	REQUESTS = 64,
	RESULTS = 4,
	LOADER_STACK_BYTES = 512 * 1024,
	LOADER_HW_THREAD = 4,
	KEEP_FRAMES = 6, // uma textura usada há menos quadros que isso pode estar na fila da GPU
	NO_SLOT = 0xFFFFFFFF,
};

enum { NONE, REQUESTED, READY, MISSING };

typedef struct {
	uint32_t album;
	uint32_t accent;
	bool found;
	uint32_t pixels[COVER_SIZE * COVER_SIZE];
} Result;

static XsdkTexture slot_texture[SLOTS];
static uint32_t slot_album[SLOTS];
static uint32_t slot_frame[SLOTS];
static uint32_t slots_made;
static uint8_t state[MAX_ALBUMS];
static uint32_t slot_of[MAX_ALBUMS];

// Pedidos (principal escreve, loader lê) e resultados (loader escreve, principal lê): anéis de um produtor e um consumidor.
static uint32_t requests[REQUESTS];
static uint32_t request_head;
static uint32_t request_tail;
static Result *results;
static uint32_t result_head;
static uint32_t result_tail;
static uint32_t quit;
static HANDLE loader;

#define LOAD(x) __atomic_load_n(&(x), __ATOMIC_ACQUIRE)
#define STORE(x, v) __atomic_store_n(&(x), (v), __ATOMIC_RELEASE)

static uint32_t loader_thread(void *context)
{
	(void)context;
	while (!LOAD(quit)) {
		if (LOAD(request_tail) == LOAD(request_head) || LOAD(result_head) - LOAD(result_tail) >= RESULTS) {
			(void)xsdk_thread_sleep(15);
			continue;
		}
		const uint32_t album = requests[LOAD(request_tail) % REQUESTS];
		STORE(request_tail, LOAD(request_tail) + 1);
		Result *const r = &results[LOAD(result_head) % RESULTS];
		r->album = album;
		r->found = library_load_cover(album, r->pixels, &r->accent);
		STORE(result_head, LOAD(result_head) + 1);
	}
	return 0;
}

bool covers_open(void)
{
	results = malloc(RESULTS * sizeof *results);
	if (!results)
		return false;
	memset(slot_of, 0xFF, sizeof slot_of);
	const NTSTATUS status = xsdk_thread_create_on(&loader, LOADER_STACK_BYTES, loader_thread, NULL, LOADER_HW_THREAD);
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("xplayer: thread das capas falhou: 0x%08X", (unsigned)status);
		return false;
	}
	return true;
}

void covers_close(void)
{
	STORE(quit, 1);
	if (loader)
		thread_join(loader, "das capas");
	for (uint32_t i = 0; i < slots_made; i++)
		xsdk_texture_free(&slot_texture[i]);
	free(results);
}

// Uma textura livre, ou a menos usada de há mais de KEEP_FRAMES quadros; NO_SLOT se todas estão em uso.
static uint32_t take_slot(uint32_t frame)
{
	if (slots_made < SLOTS) {
		const uint32_t i = slots_made;
		if (!NT_SUCCESS(xsdk_texture_create(&slot_texture[i], XSDK_FORMAT_A8R8G8B8, COVER_SIZE, COVER_SIZE, 1, true)))
			return NO_SLOT;
		slots_made++;
		slot_album[i] = NO_SLOT;
		return i;
	}
	uint32_t best = NO_SLOT;
	for (uint32_t i = 0; i < SLOTS; i++)
		if (frame - slot_frame[i] > KEEP_FRAMES && (best == NO_SLOT || slot_frame[i] < slot_frame[best]))
			best = i;
	if (best != NO_SLOT && slot_album[best] != NO_SLOT) {
		state[slot_album[best]] = NONE;
		slot_of[slot_album[best]] = NO_SLOT;
	}
	return best;
}

void covers_update(uint32_t frame)
{
	// No máximo duas capas por quadro, para o envio não pesar.
	for (uint32_t n = 0; n < 2 && LOAD(result_tail) != LOAD(result_head); n++) {
		const Result *const r = &results[LOAD(result_tail) % RESULTS];
		if (!r->found) {
			state[r->album] = MISSING;
		} else {
			const uint32_t slot = take_slot(frame);
			if (slot == NO_SLOT)
				return; // tudo em uso: tenta no próximo quadro
			xsdk_texture_upload(&slot_texture[slot], 0, r->pixels, COVER_SIZE * 4);
			xsdk_gpu_invalidate(slot_texture[slot].address, slot_texture[slot].size_bytes);
			slot_album[slot] = r->album;
			slot_frame[slot] = frame;
			slot_of[r->album] = slot;
			state[r->album] = READY;
			albums[r->album].accent = r->accent;
		}
		STORE(result_tail, LOAD(result_tail) + 1);
	}
}

const XsdkTexture *covers_get(uint32_t album, uint32_t frame)
{
	if (album >= album_count)
		return NULL;
	if (state[album] == READY) {
		slot_frame[slot_of[album]] = frame;
		return &slot_texture[slot_of[album]];
	}
	if (state[album] == NONE && LOAD(request_head) - LOAD(request_tail) < REQUESTS) {
		requests[LOAD(request_head) % REQUESTS] = album;
		STORE(request_head, LOAD(request_head) + 1);
		state[album] = REQUESTED;
	}
	return NULL;
}
