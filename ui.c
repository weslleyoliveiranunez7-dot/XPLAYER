#include "ui.h"

#include <stdlib.h>
#include <string.h>

#include "xplayer_shaders.h"
#include "xsdk/gpu.h"
#include "xsdk/log.h"
#include "xsdk/shader.h"
#include "xsdk/text.h"

enum {
	// Posição (3), cor (4), uv (2) floats.
	VERTEX_FLOATS = 9,
	STRIDE_BYTES = VERTEX_FLOATS * 4,
	COLOR_OFFSET_BYTES = 12,
	UV_OFFSET_BYTES = 28,
	// Cada quadro usa uma região própria: o GPU pode ainda estar lendo a dos quadros anteriores.
	REGIONS = 3,
	REGION_BYTES = 12 * 65536,
	MAX_VERTICES = REGION_BYTES / STRIDE_BYTES,
	MAX_COMMANDS = 1024,
	TEXT_POOL_BYTES = 24 * 1024,
	WHITE_SIZE = 32,
};

static const XsdkVertexElement layout[] = {
	{ .usage = XSDK_USAGE_POSITION, .format = XSDK_VERTEX_FLOAT3, .offset_bytes = 0 },
	{ .usage = XSDK_USAGE_COLOR, .format = XSDK_VERTEX_FLOAT4, .offset_bytes = COLOR_OFFSET_BYTES },
	{ .usage = XSDK_USAGE_TEXCOORD, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = UV_OFFSET_BYTES },
};

typedef struct {
	const XsdkTexture *texture; // NULL: comando de texto
	uint32_t first; // primeiro vértice
	uint32_t count;
	int32_t x;
	int32_t y;
	uint32_t scale;
	uint32_t color;
	uint32_t text_offset;
} Command;

static struct {
	uint32_t width;
	uint32_t height;
	XsdkShader vertex;
	XsdkShader pixel;
	XsdkTexture white;
	XsdkSamplerState sampler;
	XsdkDepthStencilState depth;
	XsdkBlendState blend;
	volatile uint32_t *memory;
	uint32_t region;
	float *cpu; // MAX_VERTICES * VERTEX_FLOATS
	uint32_t vertex_count;
	Command *commands;
	uint32_t command_count;
	char *text_pool;
	uint32_t text_used;
	bool overflow;
} u;

uint32_t ui_alpha(uint32_t color, uint32_t alpha)
{
	return (color & 0x00FFFFFFu) | alpha << 24;
}

uint32_t ui_mix(uint32_t a, uint32_t b, float t)
{
	uint32_t out = 0;
	for (uint32_t shift = 0; shift < 32; shift += 8) {
		const float ca = (float)(a >> shift & 0xFF);
		const float cb = (float)(b >> shift & 0xFF);
		out |= (uint32_t)(ca + (cb - ca) * t) << shift;
	}
	return out;
}

bool ui_open(uint32_t width, uint32_t height)
{
	u.width = width;
	u.height = height;
	NTSTATUS status = xsdk_shader_load(&u.vertex, quad_vert.container, quad_vert.container_bytes);
	if (NT_SUCCESS(status))
		status = xsdk_shader_load(&u.pixel, quad_frag.container, quad_frag.container_bytes);
	if (NT_SUCCESS(status))
		status = xsdk_shader_set_vertex_layout(
			&u.vertex, layout, sizeof layout / sizeof layout[0], (const uint32_t[]){ STRIDE_BYTES });
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("xplayer: shaders falharam: 0x%08X", (unsigned)status);
		return false;
	}
	status = xsdk_texture_create(&u.white, XSDK_FORMAT_A8R8G8B8, WHITE_SIZE, WHITE_SIZE, 1, true);
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("xplayer: textura branca falhou: 0x%08X", (unsigned)status);
		return false;
	}
	static uint32_t texels[WHITE_SIZE * WHITE_SIZE];
	for (uint32_t i = 0; i < WHITE_SIZE * WHITE_SIZE; i++)
		texels[i] = 0xFFFFFFFF;
	xsdk_texture_upload(&u.white, 0, texels, WHITE_SIZE * 4);
	xsdk_gpu_invalidate(u.white.address, u.white.size_bytes);

	const XsdkSampler sampler = { .mag_filter = XSDK_FILTER_LINEAR,
		.min_filter = XSDK_FILTER_LINEAR,
		.mip_filter = XSDK_FILTER_POINT,
		.address_u = XSDK_ADDRESS_CLAMP,
		.address_v = XSDK_ADDRESS_CLAMP };
	xsdk_texture_sampler_state(&u.sampler, &sampler);
	const XsdkDepthStencil depth = { .depth_test = false, .depth_write = false };
	xsdk_gpu_depth_stencil_state(&u.depth, &depth);
	const XsdkBlend blend = { .color_source = XSDK_BLEND_SRC_ALPHA,
		.color_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA,
		.color_op = XSDK_BLEND_OP_ADD,
		.alpha_source = XSDK_BLEND_ONE,
		.alpha_dest = XSDK_BLEND_ZERO,
		.alpha_op = XSDK_BLEND_OP_ADD,
		.write_mask = XSDK_WRITE_ALL };
	xsdk_gpu_blend_state(&u.blend, &blend);

	u.memory = xsdk_gpu_alloc(REGIONS * REGION_BYTES);
	u.cpu = malloc((size_t)MAX_VERTICES * STRIDE_BYTES);
	u.commands = malloc(MAX_COMMANDS * sizeof *u.commands);
	u.text_pool = malloc(TEXT_POOL_BYTES);
	if (!u.memory || !u.cpu || !u.commands || !u.text_pool) {
		xsdk_log_write("xplayer: sem memória para a interface");
		return false;
	}
	return true;
}

void ui_close(void)
{
	xsdk_texture_free(&u.white);
	if (u.memory)
		xsdk_gpu_free(u.memory);
	xsdk_shader_free(&u.pixel);
	xsdk_shader_free(&u.vertex);
	free(u.cpu);
	free(u.commands);
	free(u.text_pool);
	memset(&u, 0, sizeof u);
}

void ui_begin(void)
{
	u.vertex_count = 0;
	u.command_count = 0;
	u.text_used = 0;
}

static void channels(uint32_t argb, float out[4])
{
	out[0] = (float)(argb >> 16 & 0xFF) / 255.0f;
	out[1] = (float)(argb >> 8 & 0xFF) / 255.0f;
	out[2] = (float)(argb & 0xFF) / 255.0f;
	out[3] = (float)(argb >> 24) / 255.0f;
}

static void put_vertex(float *v, float x, float y, const float c[4], float tu, float tv)
{
	v[0] = x / (float)u.width * 2.0f - 1.0f;
	v[1] = 1.0f - y / (float)u.height * 2.0f;
	v[2] = 0.0f;
	v[3] = c[0];
	v[4] = c[1];
	v[5] = c[2];
	v[6] = c[3];
	v[7] = tu;
	v[8] = tv;
}

bool ui_overflowed(void) { return u.overflow; }

void ui_quad4(const XsdkTexture *texture, const float xy[8], const float uv[8], const uint32_t colors[4])
{
	if (!texture)
		texture = &u.white;
	if (u.vertex_count + 6 > MAX_VERTICES) {
		u.overflow = true;
		return;
	}
	Command *last = u.command_count ? &u.commands[u.command_count - 1] : NULL;
	if (!last || last->texture != texture) {
		if (u.command_count >= MAX_COMMANDS) {
			u.overflow = true;
			return;
		}
		last = &u.commands[u.command_count++];
		memset(last, 0, sizeof *last);
		last->texture = texture;
		last->first = u.vertex_count;
	}
	static const uint32_t order[6] = { 0, 1, 2, 0, 2, 3 };
	float *v = u.cpu + (size_t)u.vertex_count * VERTEX_FLOATS;
	for (uint32_t i = 0; i < 6; i++, v += VERTEX_FLOATS) {
		const uint32_t k = order[i];
		float c[4];
		channels(colors[k], c);
		put_vertex(v, xy[2 * k], xy[2 * k + 1], c, uv ? uv[2 * k] : 0.5f, uv ? uv[2 * k + 1] : 0.5f);
	}
	u.vertex_count += 6;
	last->count += 6;
}

void ui_fan(const float *xy, const float *rgba, int n)
{
	const uint32_t count = (uint32_t)(n - 2) * 3u;
	if (n < 3)
		return;
	if (u.vertex_count + count > MAX_VERTICES) {
		u.overflow = true;
		return;
	}
	Command *last = u.command_count ? &u.commands[u.command_count - 1] : NULL;
	if (!last || last->texture != &u.white) {
		if (u.command_count >= MAX_COMMANDS) {
			u.overflow = true;
			return;
		}
		last = &u.commands[u.command_count++];
		memset(last, 0, sizeof *last);
		last->texture = &u.white;
		last->first = u.vertex_count;
	}
	float *v = u.cpu + (size_t)u.vertex_count * VERTEX_FLOATS;
	for (int i = 1; i + 1 < n; i++) {
		const int k[3] = { 0, i, i + 1 };
		for (int j = 0; j < 3; j++, v += VERTEX_FLOATS)
			put_vertex(v, xy[2 * k[j]], xy[2 * k[j] + 1], &rgba[4 * k[j]], 0.5f, 0.5f);
	}
	u.vertex_count += count;
	last->count += count;
}

static void quad(const XsdkTexture *texture, float x, float y, float w, float h, uint32_t top, uint32_t bottom,
	float u0, float v0, float u1, float v1)
{
	if (u.vertex_count + 6 > MAX_VERTICES)
		return;
	Command *last = u.command_count ? &u.commands[u.command_count - 1] : NULL;
	if (!last || last->texture != texture) {
		if (u.command_count >= MAX_COMMANDS)
			return;
		last = &u.commands[u.command_count++];
		memset(last, 0, sizeof *last);
		last->texture = texture;
		last->first = u.vertex_count;
	}
	float ct[4];
	float cb[4];
	channels(top, ct);
	channels(bottom, cb);
	float *const v = u.cpu + (size_t)u.vertex_count * VERTEX_FLOATS;
	put_vertex(v, x, y, ct, u0, v0);
	put_vertex(v + 9, x + w, y, ct, u1, v0);
	put_vertex(v + 18, x, y + h, cb, u0, v1);
	put_vertex(v + 27, x + w, y, ct, u1, v0);
	put_vertex(v + 36, x + w, y + h, cb, u1, v1);
	put_vertex(v + 45, x, y + h, cb, u0, v1);
	u.vertex_count += 6;
	last->count += 6;
}

void ui_rect(float x, float y, float w, float h, uint32_t color)
{
	quad(&u.white, x, y, w, h, color, color, 0.5f, 0.5f, 0.5f, 0.5f);
}

void ui_gradient(float x, float y, float w, float h, uint32_t top, uint32_t bottom)
{
	quad(&u.white, x, y, w, h, top, bottom, 0.5f, 0.5f, 0.5f, 0.5f);
}

void ui_image(const XsdkTexture *texture, float x, float y, float w, float h, uint32_t tint)
{
	quad(texture, x, y, w, h, tint, tint, 0.0f, 0.0f, 1.0f, 1.0f);
}

void ui_text(float x, float y, uint32_t scale, uint32_t color, const char *utf8)
{
	const size_t length = strlen(utf8) + 1;
	if (u.command_count >= MAX_COMMANDS || u.text_used + length > TEXT_POOL_BYTES)
		return;
	Command *const c = &u.commands[u.command_count++];
	memset(c, 0, sizeof *c);
	c->x = (int32_t)x;
	c->y = (int32_t)y;
	c->scale = scale;
	c->color = color;
	c->text_offset = u.text_used;
	memcpy(u.text_pool + u.text_used, utf8, length);
	u.text_used += (uint32_t)length;
}

float ui_text_width(uint32_t scale, const char *utf8)
{
	uint32_t w = 0;
	uint32_t h = 0;
	xsdk_text_measure(utf8, scale, &w, &h);
	return (float)w;
}

void ui_text_center(float cx, float y, uint32_t scale, uint32_t color, const char *utf8)
{
	uint32_t w = 0;
	uint32_t h = 0;
	xsdk_text_measure(utf8, scale, &w, &h);
	ui_text(cx - (float)w / 2.0f, y, scale, color, utf8);
}

// Tudo o que um resolve ou o texto desfez, posto de novo.
static void bind(const XsdkTexture *texture, bool everything)
{
	if (everything) {
		xsdk_gpu_set_depth_stencil(&u.depth);
		xsdk_gpu_set_blend(&u.blend);
		xsdk_gpu_set_shaders(&u.vertex, &u.pixel);
		xsdk_built_shader_set_literals(&quad_vert);
		xsdk_built_shader_set_literals(&quad_frag);
	}
	xsdk_gpu_set_texture(QUAD_FRAG_SAMPLER_0_0, texture, &u.sampler);
}

void ui_end(uint32_t frame_address, uint32_t clear_argb)
{
	xsdk_gpu_set_target(u.width, u.height);
	volatile uint32_t *const region = u.memory + (u.region * REGION_BYTES) / 4;
	const uint32_t words = u.vertex_count * VERTEX_FLOATS;
	for (uint32_t i = 0; i < words; i++) {
		uint32_t word;
		memcpy(&word, &u.cpu[i], 4);
		region[i] = word;
	}
	if (words)
		xsdk_gpu_invalidate(xsdk_gpu_address(region), words * 4);
	const uint32_t base = xsdk_gpu_address(region);
	u.region = (u.region + 1) % REGIONS;

	bool dirty = true; // o texto muda o estado, e o primeiro desenho também parte de um estado limpo
	for (uint32_t i = 0; i < u.command_count; i++) {
		const Command *const c = &u.commands[i];
		if (!c->texture) {
			xsdk_text_draw(c->x, c->y, c->scale, c->color, u.text_pool + c->text_offset);
			dirty = true;
			continue;
		}
		bind(c->texture, dirty);
		dirty = false;
		xsdk_gpu_set_vertices(0, base + c->first * STRIDE_BYTES, c->count * STRIDE_BYTES);
		xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, c->count);
	}
	xsdk_gpu_resolve(frame_address, u.width, u.height, clear_argb);
}
