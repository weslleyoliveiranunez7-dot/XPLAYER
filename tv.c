#include "tv.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "library.h"
#include "player.h"
#include "stb_image.h"
#include "ui.h"
#include "xsdk/audio.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/texture.h"
#include "xsdk/thread.h"

// Formato .xtv (inteiros big-endian): "XTV1", largura, altura, fps, quadros, depois quadros+1 posições (do começo do
// arquivo) e os JPEGs em sequência. O quadro i vai de pos[i] a pos[i+1].
enum {
	W = 256, // todo vídeo .xtv é 256x144 (o conversor garante)
	H = 144,
	MAX_FRAME_BYTES = 256 * 1024,
	MAX_FRAMES = 200000,
	BUFFERS = 3,
	MAX_ITEMS = 64,
	NAME_BYTES = 72,
	PATH_LEN = 160,
	VISIBLE = 11,
	FAIL_FRAMES = 240, // 4 s sem o áudio andar: desiste
};

#define LOAD(x) __atomic_load_n(&(x), __ATOMIC_ACQUIRE)
#define STORE(x, v) __atomic_store_n(&(x), (v), __ATOMIC_RELEASE)

typedef struct {
	char path[PATH_LEN]; // .xtv
	char name[NAME_BYTES];
	uint8_t kind; // 0 abertura, 1 chamada, 2 vídeo
} Item;

typedef enum { M_LIST, M_PLAY, M_ERROR } Mode;

static const char *const kind_dir[3] = { "abertura", "chamadas", "videos" };
static const char *const kind_label[3] = { "ABERTURA", "CHAMADA", "VIDEO" };

static Item *items;
static uint32_t item_count;
static bool folder_found;
static Mode mode;
static int32_t sel, top;
static uint32_t play_frames; // quadros de tela desde que o vídeo começou
static bool scanlines = true;
static char error_text[96];
static char title[NAME_BYTES];

// Thread de vídeo.
static XsdkTexture texture[BUFFERS];
static uint32_t made;
static uint32_t *pixels;
static HANDLE thread;
static uint32_t quit, ready, req_gen, loaded_gen;
static char req_path[PATH_LEN];
static uint32_t v_frames, v_fps, v_w, v_h, v_state; // v_state: 0 nada, 1 aberto, 2 falhou
static uint32_t current, has_image;
static uint32_t pos_base; // amostras (48 kHz) já passadas quando o áudio recomeça no meio do episódio
static bool open_ok;

static uint32_t be32(const uint8_t *p)
{
	return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static bool ends_with_xtv(const char *name)
{
	const size_t n = strlen(name);
	if (n < 5)
		return false;
	const char *e = name + n - 4;
	return e[0] == '.' && (e[1] == 'x' || e[1] == 'X') && (e[2] == 't' || e[2] == 'T') && (e[3] == 'v' || e[3] == 'V');
}

static void make_title(char *out, size_t capacity, const char *file)
{
	size_t n = 0;
	for (; file[n] && n + 1 < capacity && n < strlen(file) - 4; n++)
		out[n] = file[n] == '_' ? ' ' : file[n];
	out[n] = 0;
}

static int compare(const void *x, const void *y)
{
	const Item *const p = x;
	const Item *const q = y;
	if (p->kind != q->kind)
		return (int)p->kind - (int)q->kind;
	return strcmp(p->path, q->path);
}

static void scan(void)
{
	item_count = 0;
	folder_found = false;
	DIR *const root = opendir("game:/tv");
	if (root) {
		folder_found = true;
		closedir(root);
	}
	for (uint32_t k = 0; k < 3; k++) {
		char dir[48];
		snprintf(dir, sizeof dir, "game:/tv/%s", kind_dir[k]);
		DIR *const folder = opendir(dir);
		if (!folder)
			continue;
		const struct dirent *entry;
		while (item_count < MAX_ITEMS && (entry = readdir(folder)) != NULL) {
			if (entry->d_name[0] == '.' || !ends_with_xtv(entry->d_name))
				continue;
			Item *const it = &items[item_count];
			if (snprintf(it->path, sizeof it->path, "%s/%s", dir, entry->d_name) >= (int)sizeof it->path)
				continue; // caminho longo demais: ignora
			make_title(it->name, sizeof it->name, entry->d_name);
			it->kind = (uint8_t)k;
			item_count++;
		}
		closedir(folder);
	}
	if (item_count > 1)
		qsort(items, item_count, sizeof *items, compare);
	xsdk_log_write("xplayer: TV achou %u vídeos (pasta tv %s)", (unsigned)item_count, folder_found ? "existe" : "não existe");
}

// Thread: segue o relógio do áudio e decodifica o quadro que deve estar na tela.
static uint32_t video_thread(void *context)
{
	(void)context;
	FILE *file = NULL;
	uint32_t *pos = NULL;
	uint8_t *frame = malloc(MAX_FRAME_BYTES);
	uint32_t frames = 0, fps = 24, last = UINT32_MAX;
	while (!LOAD(quit)) {
		const uint32_t gen = LOAD(req_gen);
		if (gen != loaded_gen) {
			if (file)
				fclose(file);
			file = NULL;
			free(pos);
			pos = NULL;
			frames = 0;
			last = UINT32_MAX;
			STORE(ready, 0);
			STORE(v_state, 0);
			char path[PATH_LEN];
			memcpy(path, req_path, sizeof path);
			path[PATH_LEN - 1] = 0;
			loaded_gen = gen;
			if (path[0]) {
				uint8_t head[20];
				file = fopen(path, "rb");
				if (file && fread(head, 1, sizeof head, file) == sizeof head && memcmp(head, "XTV1", 4) == 0) {
					const uint32_t w = be32(head + 4), h = be32(head + 8);
					fps = be32(head + 12);
					frames = be32(head + 16);
					if (w == W && h == H && fps >= 1 && fps <= 60 && frames >= 1
						&& frames <= MAX_FRAMES) {
						pos = malloc(((size_t)frames + 1) * sizeof *pos);
						uint8_t *raw = pos ? (uint8_t *)pos : NULL;
						if (raw && fread(raw, 4, (size_t)frames + 1, file) == (size_t)frames + 1) {
							for (uint32_t i = 0; i <= frames; i++)
								pos[i] = be32(raw + 4 * (size_t)i); // lê sempre de raw antes de escrever pos[i]
							STORE(v_w, w);
							STORE(v_h, h);
							STORE(v_fps, fps);
							STORE(v_frames, frames);
							STORE(v_state, 1);
						} else {
							frames = 0;
						}
					}
				}
				if (LOAD(v_state) != 1) {
					xsdk_log_write("xplayer: TV não abriu %s", path);
					STORE(v_state, 2);
					if (file)
						fclose(file);
					file = NULL;
					free(pos);
					pos = NULL;
					frames = 0;
				}
			}
		}
		if (!file || !pos || !frame || LOAD(ready)) {
			(void)xsdk_thread_sleep(5);
			continue;
		}
		// O quadro certo agora: amostras tocadas (48 kHz) vezes fps.
		const uint64_t target64 = ((uint64_t)player_position() + LOAD(pos_base)) * fps / XSDK_AUDIO_RATE_HZ;
		const uint32_t target = target64 >= frames ? frames - 1 : (uint32_t)target64;
		if (target == last) {
			(void)xsdk_thread_sleep(4);
			continue;
		}
		last = target;
		const uint32_t from = pos[target], to = pos[target + 1];
		if (to <= from || to - from > MAX_FRAME_BYTES || fseek(file, (long)from, SEEK_SET) != 0
			|| fread(frame, 1, to - from, file) != to - from)
			continue; // quadro ruim: pula
		int w = 0, h = 0, n = 0;
		uint8_t *const rgba = stbi_load_from_memory(frame, (int)(to - from), &w, &h, &n, 4);
		if (!rgba || (uint32_t)w != LOAD(v_w) || (uint32_t)h != LOAD(v_h)) {
			stbi_image_free(rgba);
			continue;
		}
		for (uint32_t i = 0; i < (uint32_t)(w * h); i++) {
			const uint8_t *px = rgba + 4 * (size_t)i;
			pixels[i] = 0xFF000000u | (uint32_t)px[0] << 16 | (uint32_t)px[1] << 8 | px[2];
		}
		stbi_image_free(rgba);
		STORE(ready, 1);
	}
	if (file)
		fclose(file);
	free(pos);
	free(frame);
	return 0;
}

static void request(const char *path)
{
	STORE(ready, 0);
	snprintf(req_path, sizeof req_path, "%s", path);
	__atomic_add_fetch(&req_gen, 1, __ATOMIC_RELEASE);
}

bool tv_open(void)
{
	if (open_ok)
		return true;
	items = calloc(MAX_ITEMS, sizeof *items);
	pixels = malloc((size_t)W * H * sizeof *pixels);
	made = 0;
	while (made < BUFFERS
		&& NT_SUCCESS(xsdk_texture_create(&texture[made], XSDK_FORMAT_A8R8G8B8, W, H, 1, true)))
		made++;
	STORE(quit, 0);
	STORE(ready, 0);
	STORE(req_gen, 0);
	loaded_gen = 0;
	req_path[0] = 0;
	if (!items || !pixels || made < BUFFERS
		|| !NT_SUCCESS(xsdk_thread_create_on(&thread, 256 * 1024, video_thread, NULL, 5))) {
		xsdk_log_write("xplayer: TV sem memória ou thread");
		thread = 0;
		tv_close();
		return false;
	}
	open_ok = true;
	scan();
	mode = M_LIST;
	sel = top = 0;
	has_image = 0;
	return true;
}

void tv_close(void)
{
	if (thread) {
		STORE(quit, 1);
		thread_join(thread, "da TV");
		thread = 0;
	}
	if (mode != M_LIST)
		player_stop();
	for (uint32_t i = 0; i < made; i++)
		xsdk_texture_free(&texture[i]);
	made = 0;
	free(pixels);
	pixels = NULL;
	free(items);
	items = NULL;
	item_count = 0;
	open_ok = false;
	mode = M_LIST;
}

bool tv_busy(void) { return open_ok && mode == M_PLAY; }

static void stop_video(void)
{
	player_stop();
	request("");
	has_image = 0;
	mode = M_LIST;
}

static void fail(const char *text)
{
	snprintf(error_text, sizeof error_text, "%s", text);
	xsdk_log_write("xplayer: TV erro: %s", text);
	player_stop();
	request("");
	has_image = 0;
	mode = M_ERROR;
}

static void play_at(const Item *it, uint32_t byte_off, uint32_t base_samples)
{
	// O áudio é o .mp3 de mesmo nome; sem ele não há relógio.
	char audio[PATH_LEN];
	snprintf(audio, sizeof audio, "%s", it->path);
	memcpy(audio + strlen(audio) - 4, ".mp3", 5);
	FILE *const f = fopen(audio, "rb");
	if (!f) {
		snprintf(title, sizeof title, "%s", it->name);
		fail("Falta o .mp3 de mesmo nome ao lado do .xtv");
		return;
	}
	fclose(f);
	snprintf(title, sizeof title, "%s", it->name);
	Track *const t = &tracks[TV_TRACK];
	memset(t, 0, sizeof *t);
	snprintf(t->path, sizeof t->path, "%s", audio);
	snprintf(t->title, sizeof t->title, "%.*s", (int)sizeof t->title - 1, it->name);
	t->audio_off = byte_off;
	STORE(pos_base, base_samples);
	request(it->path);
	player_start(TV_TRACK);
	play_frames = 0;
	has_image = 0;
	mode = M_PLAY;
	xsdk_log_write("xplayer: TV tocando %s", it->path);
}

static void play(const Item *it) { play_at(it, 0, 0); }

bool tv_update(const TvPad *pad)
{
	if (!open_ok)
		return true;
	// Imagem nova pronta: sobe para a GPU (uma textura por vez, em rodízio).
	if (LOAD(ready)) {
		current = (current + 1) % BUFFERS;
		xsdk_texture_upload(&texture[current], 0, pixels, W * 4);
		xsdk_gpu_invalidate(texture[current].address, texture[current].size_bytes);
		STORE(ready, 0);
		has_image = 1 + current;
	}
	if (mode == M_PLAY) {
		play_frames++;
		if (LOAD(v_state) == 2) {
			fail("Arquivo .xtv inválido ou ilegível");
		} else if (play_frames > FAIL_FRAMES && player_position() == 0 && !player_paused()) {
			fail("O áudio não começou (.mp3 ilegível?)");
		} else if (play_frames > 30 && player_finished(false)) {
			if (player_position() == 0)
				fail("O áudio não abriu");
			else
				stop_video();
		} else if (pad->b) {
			stop_video();
		} else if (pad->a) {
			player_toggle_pause();
		} else if (pad->y) {
			scanlines = !scanlines;
		}
		return false;
	}
	if (mode == M_ERROR) {
		if (pad->a || pad->b)
			mode = M_LIST;
		return false;
	}
	if (pad->b)
		return true;
	if (item_count) {
		sel = (sel + (pad->down ? 1 : 0) - (pad->up ? 1 : 0) + (int32_t)item_count) % (int32_t)item_count;
		if (sel < top)
			top = sel;
		if (sel >= top + VISIBLE)
			top = sel - VISIBLE + 1;
		if (pad->a)
			play(&items[sel]);
	}
	return false;
}

static void format_time(char *out, size_t n, uint32_t s)
{
	snprintf(out, n, "%u:%02u", (unsigned)(s / 60), (unsigned)(s % 60));
}

static void draw_list(float w, float h)
{
	ui_gradient(0, 0, w, h, 0xFF1A1A1E, 0xFF08080A);
	ui_text(60, 40, 3, 0xFFF2F2F2, "TV");
	char line[96];
	snprintf(line, sizeof line, "%u videos", (unsigned)item_count);
	ui_text(60, 100, 1, 0xFF9A9AA0, line);
	if (!item_count) {
		ui_text_center(w / 2, 250, 2, 0xFFF2F2F2, folder_found ? "Nenhum video .xtv" : "Pasta TV nao encontrada");
		ui_text_center(w / 2, 310, 1, 0xFF9A9AA0, "Coloque os arquivos em tv/abertura, tv/chamadas e tv/videos");
		ui_text_center(w / 2, 340, 1, 0xFF9A9AA0, "ao lado do .xex (converta com tools/xtv_converter.py)");
	}
	for (int32_t i = 0; i < VISIBLE && top + i < (int32_t)item_count; i++) {
		const Item *const it = &items[top + i];
		const float y = 140 + (float)i * 40;
		const bool on = top + i == sel;
		if (on) {
			ui_gradient(50, y - 6, w - 100, 36, 0xFF4A4A52, 0xFF2A2A30);
			ui_rect(50, y - 6, 4, 36, 0xFFE0B040);
		}
		ui_text(70, y, 1, on ? 0xFFE0B040 : 0xFF70707A, kind_label[it->kind]);
		ui_text(190, y, 1, on ? 0xFFFFFFFF : 0xFFC0C0C8, it->name);
	}
	ui_text(60, h - 50, 1, 0xFF9A9AA0, "A assistir    B voltar    Cima/Baixo escolher");
}

static void draw_play(float w, float h)
{
	ui_rect(0, 0, w, h, 0xFF050506);
	const float vw = (float)LOAD(v_w), vh = (float)LOAD(v_h);
	// A tela da TV: o maior inteiro que cabe, centrada.
	float scale = 1.0f;
	if (vw > 0 && vh > 0) {
		scale = (float)(int)((w - 160) / vw);
		const float sh = (float)(int)((h - 200) / vh);
		if (sh < scale)
			scale = sh;
		if (scale < 1.0f)
			scale = 1.0f;
	}
	const float dw = vw * scale, dh = vh * scale;
	const float x = (w - dw) / 2, y = (h - dh) / 2 - 20;
	ui_rect(x - 24, y - 24, dw + 48, dh + 48, 0xFF2A2A2E);
	ui_rect(x - 10, y - 10, dw + 20, dh + 20, 0xFF000000);
	if (has_image && vw > 0) {
		ui_image(&texture[has_image - 1], x, y, dw, dh, 0xFFFFFFFF);
		if (scanlines) {
			for (float ly = y + scale - 1; ly < y + dh; ly += scale)
				ui_rect(x, ly, dw, 1.0f, 0x38000000);
		}
	} else {
		ui_text_center(w / 2, y + dh / 2 - 10, 1, 0xFF70707A, "CARREGANDO...");
	}
	ui_text_center(w / 2, y + dh + 44, 1, 0xFFE0E0E0, title);
	const uint32_t frames = LOAD(v_frames), fps = LOAD(v_fps);
	char a[16], b[16], line[64];
	format_time(a, sizeof a, player_elapsed_s());
	format_time(b, sizeof b, fps ? frames / fps : 0);
	snprintf(line, sizeof line, "%s / %s%s", a, b, player_paused() ? "   PAUSADO" : "");
	ui_text_center(w / 2, y + dh + 74, 1, 0xFF9A9AA0, line);
	const float bw = 360, bx = (w - bw) / 2, by = y + dh + 104;
	ui_rect(bx, by, bw, 6, 0xFF3A3A40);
	if (frames && fps) {
		float t = (float)player_position() / (float)XSDK_AUDIO_RATE_HZ / ((float)frames / (float)fps);
		t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
		ui_rect(bx, by, bw * t, 6, 0xFFE0B040);
	}
	ui_text(60, h - 50, 1, 0xFF9A9AA0, "A pausar    B parar    Y linhas da TV    LT/RT volume");
}

static void draw_error(float w, float h)
{
	ui_gradient(0, 0, w, h, 0xFF1A1A1E, 0xFF08080A);
	ui_text_center(w / 2, 240, 2, 0xFFE8584E, "SEM SINAL");
	ui_text_center(w / 2, 300, 1, 0xFFF2F2F2, title);
	ui_text_center(w / 2, 340, 1, 0xFFC0C0C8, error_text);
	ui_text_center(w / 2, 420, 1, 0xFF9A9AA0, "A ou B voltar");
}

// Programação da TV no quarto (sem a abertura): cores de ligar por 2 s -> chamada -> episódio -> no meio do episódio outra
// chamada -> resto do episódio -> (outro episódio sorteado) chamada -> ... Só roda com tv_room_start/tv_room_update.
typedef enum { RS_BARS, RS_CALL, RS_EP_A, RS_MID, RS_EP_B } RoomStage;
enum {
	BARS_FRAMES = 120, // 2 s de cores
	GAP_FRAMES = 20, // tela apagada entre um vídeo e outro
	MP3_FRAME_SAMPLES = 1152,
	MIN_SPLIT_S = 60, // episódio mais curto que isso não é interrompido
	MAX_ROOM_ERRORS = 3,
};

static RoomStage rstage;
static uint32_t rframes, rwait, rerrors, rtick, rng = 2463534242u;
static int32_t r_ep = -1, r_last_ep = -1, r_last_call = -1;
static uint32_t split_frame_bytes; // bytes de um quadro MP3 do episódio atual (0 = não dá para cortar)
static uint32_t resume_bytes, resume_base; // onde o episódio recomeça depois da chamada do meio

static uint32_t rnd(void)
{
	rng ^= rng << 13;
	rng ^= rng >> 17;
	rng ^= rng << 5;
	return rng;
}

static uint32_t count_kind(uint8_t kind)
{
	uint32_t n = 0;
	for (uint32_t i = 0; i < item_count; i++)
		if (items[i].kind == kind)
			n++;
	return n;
}

// Sorteia um item do tipo, evitando repetir `avoid` (índice em items) quando há outro. -1 se não há.
static int32_t pick(uint8_t kind, int32_t avoid)
{
	const uint32_t n = count_kind(kind);
	if (!n)
		return -1;
	int32_t skip = -1; // posição de `avoid` entre os do tipo
	uint32_t c = 0;
	for (uint32_t i = 0; i < item_count; i++) {
		if (items[i].kind != kind)
			continue;
		if ((int32_t)i == avoid)
			skip = (int32_t)c;
		c++;
	}
	uint32_t k = (n > 1 && skip >= 0) ? rnd() % (n - 1) : rnd() % n;
	if (n > 1 && skip >= 0 && k >= (uint32_t)skip)
		k++;
	c = 0;
	for (uint32_t i = 0; i < item_count; i++) {
		if (items[i].kind != kind)
			continue;
		if (c == k)
			return (int32_t)i;
		c++;
	}
	return -1;
}

// MP3 MPEG-1 camada 3, 48 kHz, taxa fixa, sem tag (o que o conversor gera): bytes de um quadro MP3. 0 se for outro formato.
static uint32_t mp3_frame_bytes(const char *xtv_path)
{
	char path[PATH_LEN];
	snprintf(path, sizeof path, "%s", xtv_path);
	memcpy(path + strlen(path) - 4, ".mp3", 5);
	FILE *const f = fopen(path, "rb");
	uint8_t h[4] = { 0, 0, 0, 0 };
	const bool ok = f && fread(h, 1, sizeof h, f) == sizeof h;
	if (f)
		fclose(f);
	static const uint16_t kbps[16] = { 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0 };
	if (!ok || h[0] != 0xFF || (h[1] & 0xFE) != 0xFA || ((h[2] >> 2) & 3) != 1 || (h[2] & 2) || !kbps[h[2] >> 4])
		return 0;
	return (uint32_t)kbps[h[2] >> 4] * 3; // 144 * taxa / 48000
}

static void room_start_ep_a(void)
{
	rstage = RS_EP_A;
	split_frame_bytes = count_kind(1) ? mp3_frame_bytes(items[r_ep].path) : 0;
	play(&items[r_ep]);
}

static void room_start_ep_b(void)
{
	rstage = RS_EP_B;
	play_at(&items[r_ep], resume_bytes, resume_base);
}

// Novo ciclo: sorteia o episódio, abre com uma chamada (se houver) e depois o episódio.
static void room_next_cycle(void)
{
	r_ep = pick(2, r_last_ep);
	if (r_ep < 0) {
		fail("Nenhum episodio em tv/videos");
		return;
	}
	r_last_ep = r_ep;
	const int32_t c = pick(1, r_last_call);
	if (c >= 0) {
		r_last_call = c;
		rstage = RS_CALL;
		play(&items[c]);
	} else {
		room_start_ep_a();
	}
}

bool tv_room_start(void)
{
	if (!tv_open())
		return false;
	if (!count_kind(2)) {
		tv_close();
		return false;
	}
	player_stop(); // silêncio enquanto as cores aparecem
	rng ^= rtick * 2654435761u;
	if (!rng)
		rng = 1;
	rstage = RS_BARS;
	rframes = rwait = rerrors = 0;
	r_ep = r_last_ep = r_last_call = -1;
	mode = M_LIST;
	return true;
}

// true durante os 2 s de cores logo ao ligar.
bool tv_room_bars(void) { return open_ok && rstage == RS_BARS; }

bool tv_room_update(void)
{
	const TvPad none = { 0 };
	if (!open_ok)
		return false;
	rtick++;
	tv_update(&none);
	if (rstage == RS_BARS) {
		if (++rframes >= BARS_FRAMES)
			room_next_cycle();
		return mode != M_ERROR;
	}
	if (mode == M_ERROR) { // vídeo com problema: pula para o próximo passo; 3 seguidos desligam a TV
		if (++rerrors >= MAX_ROOM_ERRORS)
			return false;
		mode = M_LIST;
		rwait = GAP_FRAMES;
	}
	if (mode == M_PLAY) {
		if (has_image)
			rerrors = 0;
		// No meio do episódio entra a outra chamada; o episódio recomeça de onde parou.
		if (rstage == RS_EP_A && split_frame_bytes && play_frames > 30 && LOAD(v_state) == 1) {
			const uint32_t frames = LOAD(v_frames), fps = LOAD(v_fps);
			const uint64_t half = fps ? (uint64_t)frames * XSDK_AUDIO_RATE_HZ / fps / 2 : 0;
			if (frames / fps >= MIN_SPLIT_S && player_position() >= half) {
				const int32_t c = pick(1, r_last_call);
				if (c >= 0) {
					const uint32_t whole = player_position() / MP3_FRAME_SAMPLES;
					resume_bytes = whole * split_frame_bytes;
					resume_base = whole * MP3_FRAME_SAMPLES;
					r_last_call = c;
					rstage = RS_MID;
					play(&items[c]);
				}
			}
		}
		rwait = 0;
		return true;
	}
	if (mode == M_LIST && ++rwait > GAP_FRAMES) { // um vídeo acabou: segue a programação
		rwait = 0;
		if (rstage == RS_CALL)
			room_start_ep_a();
		else if (rstage == RS_MID)
			room_start_ep_b();
		else
			room_next_cycle();
	}
	return mode != M_ERROR || rerrors < MAX_ROOM_ERRORS;
}

const XsdkTexture *tv_frame(void) { return open_ok && has_image ? &texture[has_image - 1] : NULL; }

void tv_draw(float width, float height)
{
	if (!open_ok)
		return;
	if (mode == M_PLAY)
		draw_play(width, height);
	else if (mode == M_ERROR)
		draw_error(width, height);
	else
		draw_list(width, height);
}
