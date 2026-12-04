#include "wall.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "player.h"
#include "stb_image.h"
#include "xsdk/gpu.h"
#include "xsdk/log.h"
#include "xsdk/thread.h"

enum { W = 640, H = 360, MAX_WALLS = 64, BUFFERS = 3, MAX_FILE = 8 * 1024 * 1024 };

#define LOAD(x) __atomic_load_n(&(x), __ATOMIC_ACQUIRE)
#define STORE(x, v) __atomic_store_n(&(x), (v), __ATOMIC_RELEASE)

static XsdkTexture texture[BUFFERS];
static uint32_t *pixels;
static uint32_t count, want, ready, quit, delay_ms = 100;
static uint32_t current, waited, made;
static int shown = -1;
static HANDLE thread;

// Wallpapers pulados (números mostrados no player: Wallpaper N = arquivo w(N-1).xpw). Para mudar, edite esta lista.
static const uint8_t skip_walls[] = { 3, 13, 16, 25, 30, 33, 34 };
static uint8_t file_of[MAX_WALLS]; // posição na lista -> número do arquivo wNN.xpw

static bool is_skipped(uint32_t file)
{
	for (uint32_t k = 0; k < sizeof skip_walls; k++)
		if (skip_walls[k] == file + 1)
			return true;
	return false;
}

static void path_of(char *out, size_t capacity, uint32_t i)
{
	snprintf(out, capacity, "game:/walls/w%02u.xpw", (unsigned)file_of[i < MAX_WALLS ? i : 0]);
}

static uint32_t be32(const uint8_t *p)
{
	return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static uint8_t *read_file(uint32_t i, size_t *size)
{
	char path[64];
	path_of(path, sizeof path, i);
	FILE *const f = fopen(path, "rb");
	if (!f)
		return NULL;
	long length = 0;
	if (fseek(f, 0, SEEK_END) == 0)
		length = ftell(f);
	uint8_t *data = NULL;
	if (length > 16 && length <= MAX_FILE && fseek(f, 0, SEEK_SET) == 0)
		data = malloc((size_t)length);
	if (data && fread(data, 1, (size_t)length, f) != (size_t)length) {
		free(data);
		data = NULL;
	}
	fclose(f);
	if (data && memcmp(data, "XPW1", 4) != 0) {
		free(data);
		data = NULL;
	}
	*size = data ? (size_t)length : 0;
	return data;
}

static uint32_t wall_thread(void *context)
{
	(void)context;
	uint8_t *data = NULL;
	size_t size = 0, at = 0;
	uint32_t loaded = UINT32_MAX, frames = 0, frame = 0;
	while (!LOAD(quit)) {
		const uint32_t target = LOAD(want);
		if (target != loaded) {
			free(data);
			data = read_file(target, &size);
			loaded = target;
			frames = data ? be32(data + 4) : 0;
			if (data)
				STORE(delay_ms, be32(data + 8));
			else
				xsdk_log_write("xplayer: wallpaper %u não abriu", (unsigned)target);
			frame = 0;
			at = 12;
		}
		// Imagem parada: decodifica uma vez só.
		if (LOAD(ready) || !frames || (frames == 1 && frame == 1)) {
			(void)xsdk_thread_sleep(10);
			continue;
		}
		if (frame >= frames) {
			frame = 0;
			at = 12;
		}
		const size_t length = at + 4 <= size ? be32(data + at) : 0;
		int w = 0, h = 0, n = 0;
		uint8_t *rgba = NULL;
		if (length && length <= size - at - 4)
			rgba = stbi_load_from_memory(data + at + 4, (int)length, &w, &h, &n, 4);
		if (!rgba || w < 64 || h < 36 || w > W || h > H) {
			xsdk_log_write("xplayer: wallpaper %u com quadro ruim", (unsigned)loaded);
			frames = 0;
		} else {
			// Quadro do tamanho certo copia direto; arquivos antigos (512x288) são esticados.
			for (uint32_t y = 0; y < H; y++) {
				const uint8_t *row = rgba + 4 * (size_t)((uint32_t)h * y / H) * (size_t)w;
				for (uint32_t x = 0; x < W; x++) {
					const uint8_t *px = row + 4 * ((uint32_t)w * x / W);
					pixels[y * W + x] = 0xFF000000u | (uint32_t)px[0] << 16 | (uint32_t)px[1] << 8 | px[2];
				}
			}
			at += 4 + length;
			frame++;
			STORE(ready, 1);
		}
		stbi_image_free(rgba);
	}
	free(data);
	return 0;
}

void wall_open(void)
{
	char path[64];
	count = 0;
	for (uint32_t file = 0; file < MAX_WALLS; file++) {
		snprintf(path, sizeof path, "game:/walls/w%02u.xpw", (unsigned)file);
		FILE *const f = fopen(path, "rb");
		if (!f)
			break;
		fclose(f);
		if (!is_skipped(file))
			file_of[count++] = (uint8_t)file;
	}
	xsdk_log_write("xplayer: %u wallpapers", (unsigned)count);
	if (!count)
		return;
	pixels = malloc(W * H * sizeof *pixels);
	while (made < BUFFERS
		&& NT_SUCCESS(xsdk_texture_create(&texture[made], XSDK_FORMAT_A8R8G8B8, W, H, 1, true)))
		made++;
	if (!pixels || made < BUFFERS || !NT_SUCCESS(xsdk_thread_create_on(&thread, 256 * 1024, wall_thread, NULL, 5))) {
		xsdk_log_write("xplayer: wallpapers desligados (memória ou thread)");
		count = 0;
	}
}

void wall_close(void)
{
	STORE(quit, 1);
	if (thread)
		thread_join(thread, "do wallpaper");
	for (uint32_t i = 0; i < made; i++)
		xsdk_texture_free(&texture[i]);
	free(pixels);
}

void wall_step(int32_t delta)
{
	if (count)
		STORE(want, (uint32_t)((int32_t)(LOAD(want) + count) + delta) % count);
}

void wall_update(bool animate)
{
	// Parado: ainda deixa passar 2 quadros depois de uma troca (o primeiro pode ser da imagem antiga).
	static uint32_t last = UINT32_MAX, fresh = 2;
	if (LOAD(want) != last) {
		last = LOAD(want);
		fresh = 2;
	}
	waited++;
	if (!animate && !fresh)
		return;
	// A 60 quadros por segundo; no mínimo 3 quadros entre trocas, para o GPU largar a textura antiga.
	const uint32_t every = LOAD(delay_ms) * 60 / 1000;
	if (!count || !LOAD(ready) || waited < (every < 3 ? 3 : every))
		return;
	current = (current + 1) % BUFFERS;
	xsdk_texture_upload(&texture[current], 0, pixels, W * 4);
	xsdk_gpu_invalidate(texture[current].address, texture[current].size_bytes);
	STORE(ready, 0);
	if (fresh)
		fresh--;
	shown = (int)current;
	waited = 0;
}

const XsdkTexture *wall_texture(void) { return shown < 0 ? NULL : &texture[shown]; }
uint32_t wall_number(void) { return count ? LOAD(want) + 1 : 0; }
uint32_t wall_count(void) { return count; }
