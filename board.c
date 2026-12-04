#include "board.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "boards.h"
#include "stb_image.h"
#include "xsdk/gpu.h"
#include "xsdk/log.h"

enum { BUILTIN = 4, MAX_FILE = 4 * 1024 * 1024 };

static XsdkTexture atlas, custom;
static bool tried, has_atlas, has_custom;
static int chosen;

static bool make(XsdkTexture *t, const unsigned char *data, int length)
{
	int w = 0, h = 0, n = 0;
	if (!stbi_info_from_memory(data, length, &w, &h, &n) || w > 1024 || h > 2048)
		return false;
	unsigned char *const rgba = stbi_load_from_memory(data, length, &w, &h, &n, 4);
	uint32_t *const argb = rgba ? malloc((size_t)w * (size_t)h * 4) : NULL;
	const bool ok = argb && NT_SUCCESS(xsdk_texture_create(t, XSDK_FORMAT_A8R8G8B8, (uint32_t)w, (uint32_t)h, 1, true));
	if (ok) {
		for (int i = 0; i < w * h; i++) {
			const unsigned char *const p = rgba + i * 4;
			argb[i] = (uint32_t)p[3] << 24 | (uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2];
		}
		xsdk_texture_upload(t, 0, argb, (uint32_t)w * 4);
		xsdk_gpu_invalidate(t->address, t->size_bytes);
	}
	free(argb);
	stbi_image_free(rgba);
	return ok;
}

static void load(void)
{
	if (tried)
		return;
	tried = true;
	has_atlas = make(&atlas, boards_png, (int)sizeof boards_png);
	FILE *const f = fopen("game:/prancha.png", "rb");
	if (f) {
		unsigned char *const data = malloc(MAX_FILE);
		const size_t length = data ? fread(data, 1, MAX_FILE, f) : 0;
		has_custom = length > 0 && make(&custom, data, (int)length);
		free(data);
		fclose(f);
	}
	chosen = has_custom ? BUILTIN : 0;
	xsdk_log_write("xplayer: %s: pranchas (minha prancha: %s)", has_atlas ? "PASS" : "FAIL", has_custom ? "sim" : "nao");
}

void board_step(int delta)
{
	load();
	const int count = BUILTIN + (has_custom ? 1 : 0);
	chosen = (chosen + delta + count) % count;
}

const char *board_name(void)
{
	static const char *const names[BUILTIN + 1] = { "Caveira em Chamas", "Asas de Aço", "Espinhos", "Palco", "Minha prancha" };
	load();
	return names[chosen];
}

const XsdkTexture *board_texture(float *u0, float *u1)
{
	load();
	if (chosen == BUILTIN) {
		*u0 = 0;
		*u1 = 1;
		return &custom;
	}
	*u0 = (float)chosen / BUILTIN + 0.001f;
	*u1 = (float)(chosen + 1) / BUILTIN - 0.001f;
	return has_atlas ? &atlas : NULL;
}
