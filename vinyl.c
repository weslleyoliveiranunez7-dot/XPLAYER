#include "vinyl.h"

#include <math.h>
#include <stddef.h>

#include "ui.h"

#define PI 3.14159265f
#define CX 430.0f
#define CY 350.0f
#define PIVOT_X 730.0f
#define PIVOT_Y 160.0f
#define ARM_LENGTH 340.0f
#define RADIUS 250.0f
#define LABEL 92.0f
#define FULL_SPEED 0.0582f // 33 1/3 rpm em radianos por quadro a 60 Hz
#define TOTAL 270.0f // quadros da animação caixa -> prato (4,5 s)
#define STAGE_X 830.0f // onde a capa aparece grande
#define STAGE_Y 330.0f
#define SLEEVE_BIG 300.0f
#define SLEEVE_SMALL 200.0f
#define CRATE_X 640.0f
#define CRATE_Y 360.0f

enum { SEGMENTS = 72 };

static struct {
	float angle; // -pi..pi
	float speed; // 0 a 1
	float arm; // 0 descanso, 1 no disco
	float t; // 0 caixa .. TOTAL prato
	float cpos; // posição suave da caixa (índice de álbum)
	int dir; // -1 voltando, 0 parado, 1 indo
	bool playing;
	bool started;
	bool placed;
	bool cinit;
} v;

static float ss(float x, float lo, float hi)
{
	float t = (x - lo) / (hi - lo);
	t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
	return t * t * (3.0f - 2.0f * t);
}

static float lerp(float a, float b, float t) { return a + (b - a) * t; }

void vinyl_update(bool playing)
{
	if (v.dir > 0) {
		v.t += 1.0f;
		if (v.t >= TOTAL) {
			v.t = TOTAL;
			v.dir = 0;
			v.placed = true;
		}
	} else if (v.dir < 0 && v.arm <= 0.0f && v.speed < 0.02f) {
		v.t -= 1.0f;
		if (v.t <= 0.0f) {
			v.t = 0.0f;
			v.dir = 0;
		}
	}
	playing = playing && v.t >= TOTAL;
	v.playing = playing;
	v.started = v.started || playing;
	const float target = playing ? 1.0f : 0.0f;
	// O braço anda em ~0,7 s; o disco só acelera depois que ele chega.
	const float step = 1.0f / 42.0f;
	if (v.arm < target)
		v.arm = v.arm + step > 1.0f ? 1.0f : v.arm + step;
	else if (v.arm > target)
		v.arm = v.arm - step < 0.0f ? 0.0f : v.arm - step;
	if (playing && v.arm >= 1.0f)
		v.speed += (1.0f - v.speed) * 0.06f;
	else if (!playing)
		v.speed *= 0.95f;
	if (v.speed < 0.005f && !playing)
		v.speed = 0.0f;
	v.angle += v.speed * FULL_SPEED;
	if (v.angle > PI)
		v.angle -= 2.0f * PI;
}

const char *vinyl_state(void)
{
	if (v.playing)
		return v.speed > 0.9f ? "TOCANDO" : "INICIANDO";
	if (v.speed > 0.0f || v.arm > 0.0f)
		return "PAUSANDO";
	return v.started ? "PAUSADO" : "PRONTO";
}

float vinyl_phase(void) { return v.t / TOTAL; }
bool vinyl_busy(void) { return v.dir != 0; }

void vinyl_start(void)
{
	if (v.t <= 0.0f)
		v.dir = 1;
}

void vinyl_lift(void)
{
	if (v.t >= TOTAL)
		v.dir = -1;
}

void vinyl_enter(bool has_track)
{
	if (v.dir != 0)
		return;
	if (has_track && v.t < TOTAL)
		v.t = TOTAL;
	else if (!has_track && v.t >= TOTAL)
		v.t = 0.0f;
}

bool vinyl_take_placed(void)
{
	const bool p = v.placed;
	v.placed = false;
	return p;
}

// Um anel de inner a outer; as cores vão da borda de dentro para a de fora.
static void ring(float cx, float cy, float inner, float outer, uint32_t in_color, uint32_t out_color)
{
	float c0 = 1.0f;
	float s0 = 0.0f;
	for (int i = 1; i <= SEGMENTS; i++) {
		const float t = (float)i / SEGMENTS * 2.0f * PI;
		const float c1 = cosf(t);
		const float s1 = sinf(t);
		const float xy[8] = { cx + c0 * inner, cy + s0 * inner, cx + c0 * outer, cy + s0 * outer,
			cx + c1 * outer, cy + s1 * outer, cx + c1 * inner, cy + s1 * inner };
		const uint32_t colors[4] = { in_color, out_color, out_color, in_color };
		ui_quad4(NULL, xy, NULL, colors);
		c0 = c1;
		s0 = s1;
	}
}

// Disco cheio com a borda suavizada.
static void disc(float cx, float cy, float r, uint32_t color)
{
	ring(cx, cy, 0.0f, r - 1.0f, color, color);
	ring(cx, cy, r - 1.0f, r + 0.5f, color, ui_alpha(color, 0));
}

// Mancha de luz redonda: cor no centro, transparente na borda.
static void glow(float cx, float cy, float radius, uint32_t color, uint32_t center_alpha)
{
	enum { SEG = 12 };
	const uint32_t c = ui_alpha(color, center_alpha);
	const uint32_t e = ui_alpha(color, 0);
	const uint32_t colors[4] = { c, e, e, e };
	for (int i = 0; i < SEG; i += 2) {
		float xy[8] = { cx, cy, 0, 0, 0, 0, 0, 0 };
		for (int j = 0; j < 3; j++) {
			const float t = (float)(i + j) * (2.0f * PI / SEG);
			xy[2 + 2 * j] = cx + radius * cosf(t);
			xy[3 + 2 * j] = cy + radius * sinf(t);
		}
		ui_quad4(NULL, xy, NULL, colors);
	}
}

// Um setor claro que some nas pontas: reflexo (parado) e marcas que giram.
static void sector(float x, float y, float k, float middle, float half, float inner, float outer, uint32_t color)
{
	const uint32_t clear = ui_alpha(color, 0);
	inner *= k;
	outer *= k;
	for (int i = 0; i < 16; i++) {
		const float a0 = middle - half + half * (float)i / 8.0f;
		const float a1 = a0 + half / 8.0f;
		const uint32_t k0 = i < 8 ? ui_mix(clear, color, (float)i / 8.0f) : ui_mix(color, clear, (float)(i - 8) / 8.0f);
		const uint32_t k1 = i < 8 ? ui_mix(clear, color, (float)(i + 1) / 8.0f)
					  : ui_mix(color, clear, (float)(i - 7) / 8.0f);
		const float xy[8] = { x + cosf(a0) * inner, y + sinf(a0) * inner, x + cosf(a0) * outer,
			y + sinf(a0) * outer, x + cosf(a1) * outer, y + sinf(a1) * outer, x + cosf(a1) * inner,
			y + sinf(a1) * inner };
		const uint32_t colors[4] = { k0, k0, k1, k1 };
		ui_quad4(NULL, xy, NULL, colors);
	}
}

// A etiqueta: a capa recortada em círculo; os uv ficam presos aos pontos, que giram.
static void label(float x, float y, float k, float angle, const VinylSleeve *d)
{
	const uint32_t color = d->cover ? 0xFFFFFFFF : d->fallback;
	const uint32_t colors[4] = { color, color, color, color };
	for (int i = 0; i < SEGMENTS; i++) {
		float xy[8] = { x, y, 0, 0, 0, 0, x, y };
		float uv[8] = { 0.5f, 0.5f, 0, 0, 0, 0, 0.5f, 0.5f };
		for (int j = 0; j < 2; j++) {
			const float t = (float)(i + j) / SEGMENTS * 2.0f * PI;
			xy[2 + 2 * j] = x + cosf(t + angle) * LABEL * k;
			xy[3 + 2 * j] = y + sinf(t + angle) * LABEL * k;
			uv[2 + 2 * j] = 0.5f + 0.5f * cosf(t);
			uv[3 + 2 * j] = 0.5f + 0.5f * sinf(t);
		}
		ui_quad4(d->cover, xy, uv, colors);
	}
	if (!d->cover)
		disc(x + cosf(angle) * 60.0f * k, y + sinf(angle) * 60.0f * k, 9.0f * k, 0xB0FFFFFF);
}

// O disco de vinil: sulcos, reflexos, etiqueta com a capa e furo.
static void record(float x, float y, float k, float angle, const VinylSleeve *d)
{
	disc(x, y, RADIUS * k, 0xFF0B0B0E);
	if (k > 0.45f)
		for (float r = LABEL + 16; r < RADIUS - 8; r += 14)
			ring(x, y, r * k, (r + 1.5f) * k, 0x20FFFFFF, 0x08FFFFFF);
	// Marcas fracas presas ao disco, e o reflexo da luz, que quase não se mexe.
	sector(x, y, k, angle, 0.22f, LABEL + 6, RADIUS - 4, 0x12FFFFFF);
	sector(x, y, k, angle + 2.4f, 0.12f, LABEL + 6, RADIUS - 4, 0x0CFFFFFF);
	const float wobble = 0.025f * sinf(angle);
	sector(x, y, k, -2.3f + wobble, 0.45f, LABEL + 4, RADIUS - 2, 0x26FFFFFF);
	sector(x, y, k, 0.85f + wobble, 0.45f, LABEL + 4, RADIUS - 2, ui_alpha(d->accent, 0x30));
	disc(x, y, (LABEL + 4) * k, 0xFF15161B);
	label(x, y, k, angle, d);
	disc(x, y, 7.0f * k, 0xFFC9CDD5);
	disc(x, y, 2.5f * k, 0xFF30333B);
}

static void bar(float x0, float y0, float x1, float y1, float width, uint32_t color)
{
	const float dx = x1 - x0;
	const float dy = y1 - y0;
	const float length = sqrtf(dx * dx + dy * dy);
	if (length <= 0.0f)
		return;
	const float nx = -dy / length * width / 2.0f;
	const float ny = dx / length * width / 2.0f;
	const float xy[8] = { x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny };
	const uint32_t colors[4] = { color, color, color, color };
	ui_quad4(NULL, xy, NULL, colors);
}

static void arm(float ox, float progress)
{
	// Ângulos na tela (y para baixo): descanso 88 graus; no disco, de 107,6 (borda) a 127 (perto da etiqueta).
	const float t = v.arm * v.arm * (3.0f - 2.0f * v.arm);
	const float p = progress < 0.0f ? 0.0f : (progress > 1.0f ? 1.0f : progress);
	const float degrees = 88.0f + (107.6f + 19.4f * p - 88.0f) * t;
	const float c = cosf(degrees * PI / 180.0f);
	const float s = sinf(degrees * PI / 180.0f);
	const float px = PIVOT_X + ox;
	const float hx = px + c * ARM_LENGTH;
	const float hy = PIVOT_Y + s * ARM_LENGTH;
	// Levantado enquanto viaja: a sombra se afasta; apoiado, encosta.
	const float lift = v.arm >= 1.0f ? 4.0f : 18.0f;
	disc(px, PIVOT_Y, 38.0f, 0xFF2F2F2F);
	bar(px + lift, PIVOT_Y + lift, hx + lift, hy + lift, 10.0f, 0x55000000);
	bar(px - c * 55.0f, PIVOT_Y - s * 55.0f, hx, hy, 9.0f, 0xFFBDBDBD);
	bar(px, PIVOT_Y - 2.0f, hx, hy - 2.0f, 2.0f, 0xFFF4F5F7);
	bar(px - c * 62.0f, PIVOT_Y - s * 62.0f, px - c * 32.0f, PIVOT_Y - s * 32.0f, 26.0f, 0xFF7B7B7B);
	bar(hx - c * 8.0f, hy - s * 8.0f, hx + c * 30.0f, hy + s * 30.0f, 20.0f, 0xFFD5D9E0);
	disc(px, PIVOT_Y, 17.0f, 0xFF9F9F9F);
}

// Base do toca-discos (vidro azul escuro) e o prato.
static void turntable(float ox, uint32_t accent)
{
	const float x = 110.0f + ox;
	ui_rect(x + 6, 78, 700, 562, 0x60000000);
	ui_gradient(x, 70, 700, 560, 0xFF434343, 0xFF181818);
	ui_gradient(x, 70, 700, 200, 0x30FFFFFF, 0x00FFFFFF);
	ui_rect(x, 70, 700, 2, 0x90E4E4E4);
	ui_rect(x, 70, 2, 560, 0x40E4E4E4);
	ui_rect(x, 628, 700, 2, 0x50000000);
	disc(x + 24, 94, 7.0f, 0xFFD0D0D0); // parafusos
	disc(x + 676, 94, 7.0f, 0xFFD0D0D0);
	disc(x + 24, 606, 7.0f, 0xFFD0D0D0);
	disc(x + 676, 606, 7.0f, 0xFFD0D0D0);
	ring(CX + ox + 6, CY + 12, RADIUS - 6, RADIUS + 22, 0xA0000000, 0x00000000); // sombra
	disc(CX + ox, CY, RADIUS + 8, ui_mix(0xFF6A6A6A, accent, 0.3f)); // prato
	ring(CX + ox, CY, RADIUS - 2, RADIUS + 8, 0x30FFFFFF, 0x00FFFFFF);
	disc(CX + ox, CY, RADIUS, ui_mix(0xFF212121, accent, 0.18f)); // feltro
}

// A capa de um disco: sombra, imagem e brilho.
static void face(const VinylSleeve *s, float x, float y, float w, float h, uint32_t tint)
{
	if (s->cover) {
		ui_image(s->cover, x, y, w, h, tint);
	} else {
		ui_gradient(x, y, w, h, ui_mix(s->fallback, 0xFFFFFFFF, 0.12f), s->fallback);
		ui_text_center(x + w / 2, y + h / 2 - 40, 4, 0x50FFFFFF, "\xE2\x99\xAA");
	}
	ui_gradient(x, y, w, h * 0.5f, 0x30FFFFFF, 0x04FFFFFF);
	ui_rect(x, y, w, 1, 0x70FFFFFF);
	ui_rect(x, y, 1, h, 0x50FFFFFF);
}

// Posição de um disco na caixa, d = distância (em discos) do escolhido.
static void crate_slot(float d, float *x, float *y)
{
	const float m = fabsf(d);
	const float sign = d < 0.0f ? -1.0f : 1.0f;
	const float near = m < 1.0f ? m : 1.0f;
	*x = CRATE_X + sign * (near * 132.0f + (m > 1.0f ? (m - 1.0f) * 52.0f : 0.0f));
	*y = CRATE_Y + 50.0f * near;
}

// A caixa de acrílico azul com os discos de pé. dy empurra tudo para baixo (saída).
static void crate(const VinylSleeve *w, int32_t sel, float dy, bool skip_sel)
{
	glow(CRATE_X, 560 + dy, 560, 0xFF3AA0FF, 0x48);
	ui_gradient(96, 300 + dy, 1088, 190, 0x30E0E0E0, 0x60444444);
	ui_rect(96, 300 + dy, 1088, 2, 0x60FFFFFF);
	const int32_t base = sel - VINYL_HALF;
	const int32_t ic = (int32_t)floorf(v.cpos + 0.5f);
	for (int k = VINYL_HALF; k >= 0; k--) {
		for (int side = -1; side <= 1; side += 2) {
			if (k == 0 && side > 0)
				continue;
			const int32_t i = ic + side * k;
			const int32_t slot = i - base;
			if (slot < 0 || slot >= VINYL_WINDOW || !w[slot].valid || (skip_sel && i == sel))
				continue;
			float x;
			float y;
			crate_slot((float)i - v.cpos, &x, &y);
			if (x < -120.0f || x > 1400.0f)
				continue;
			const float dark = fminf(fabsf((float)i - v.cpos), 3.0f) / 3.0f;
			const uint32_t shade = ui_mix(0xFFFFFFFF, 0xFF828282, dark);
			ui_rect(x - 106, y - 96 + dy, 8, 200, 0x38000000);
			face(&w[slot], x - 100, y - 100 + dy, SLEEVE_SMALL, SLEEVE_SMALL, shade);
		}
	}
	// Frente de vidro, com o brilho e as quinas.
	ui_gradient(80, 470 + dy, 1120, 180, 0xD0449CE8, 0xF0343434);
	ui_gradient(80, 470 + dy, 1120, 80, 0x50FFFFFF, 0x08FFFFFF);
	ui_rect(80, 470 + dy, 1120, 3, 0xFFECECEC);
	ui_rect(80, 648 + dy, 1120, 3, 0x60000000);
	ui_gradient(64, 280 + dy, 20, 372, 0xE0D9D9D9, 0xE02A78C8);
	ui_gradient(1196, 280 + dy, 20, 372, 0xE0D9D9D9, 0xE02A78C8);
}

void vinyl_draw(const VinylSleeve window[VINYL_WINDOW], int32_t sel, const VinylSleeve *d, float progress)
{
	if (!v.cinit) {
		v.cpos = (float)sel;
		v.cinit = true;
	}
	v.cpos += ((float)sel - v.cpos) * 0.2f;
	if (fabsf((float)sel - v.cpos) < 0.01f)
		v.cpos = (float)sel;
	const float u = v.t / TOTAL;
	const VinylSleeve *const pick = &window[VINYL_HALF];

	// Toca-discos: entra pela esquerda enquanto a caixa desce.
	const float reveal = ss(u, 0.12f, 0.40f);
	const float ox = -(1.0f - reveal) * 720.0f;
	if (reveal > 0.0f) {
		turntable(ox, d->accent);
		if (u < 1.0f)
			arm(ox, progress); // atrás da capa e do disco que passam por cima
	}
	if (u < 0.42f)
		crate(window, sel, ss(u, 0.08f, 0.36f) * 340.0f, u > 0.0f);

	if (u >= 1.0f) {
		record(CX, CY, 1.0f, v.angle, d);
		arm(0.0f, progress);
		return;
	}
	if (u <= 0.0f)
		return;

	// A capa escolhida sobe da caixa, vai ao centro, abre e solta o disco.
	const float rise = ss(u, 0.0f, 0.18f);
	const float away = ss(u, 0.66f, 0.95f);
	const float s = lerp(SLEEVE_SMALL, SLEEVE_BIG, rise);
	const float cx = lerp(CRATE_X, STAGE_X, rise) + away * 520.0f;
	const float cy = lerp(CRATE_Y, STAGE_Y, rise) - 40.0f * sinf(PI * rise) + away * 120.0f;
	const float x0 = cx - s / 2.0f;
	const float y0 = cy - s / 2.0f;
	ui_rect(x0 + 8, y0 + 10, s, s, 0x58000000);
	ui_gradient(x0, y0, s, s, 0xFFEDEAE0, 0xFFC9C5B8); // papel de dentro

	// O disco: sai do envelope, voa em arco até o prato e assenta com um pequeno tranco.
	const float out = ss(u, 0.46f, 0.62f);
	const float fly = ss(u, 0.62f, 0.92f);
	const float k0 = (0.47f * SLEEVE_BIG) / RADIUS;
	float rx = lerp(cx, CX, fly);
	float ry = lerp(cy - out * s * 0.55f, CY, fly);
	float rk = lerp(k0, 1.0f, fly);
	float lift = 0.0f;
	if (fly > 0.0f && fly < 1.0f) {
		lift = sinf(PI * fly) * 90.0f;
		ry -= lift;
		rk *= 1.0f + lift * 0.0009f;
		ring(rx + 8 + lift * 0.2f, ry + 12 + lift, rk * RADIUS - 4, rk * RADIUS + 18, 0x70000000, 0x00000000);
	}
	rk *= 1.0f + 0.02f * sinf(PI * ss(u, 0.92f, 1.0f)) * (u > 0.92f ? 1.0f : 0.0f);
	if (u >= 0.28f)
		record(rx, ry, rk, v.angle + 4.0f * PI * fly, d);
	// O bolso do envelope cobre a parte de baixo do disco.
	ui_gradient(x0, y0 + s * 0.46f, s, s * 0.54f, 0xFFE9E6DB, 0xFFD2CEC0);
	ui_rect(x0, y0 + s * 0.46f, s, 2, 0x50000000);
	// A capa abre como uma porta, com a dobradiça na direita (o lado de fora da capa vai para o lado, longe do prato).
	const float theta = ss(u, 0.30f, 0.48f) * 2.7f;
	const float cs = cosf(theta);
	const float grow = 1.0f + 0.12f * sinf(theta);
	const float x1 = x0 + s;
	if (cs >= 0.999f) {
		face(pick, x0, y0, s, s, 0xFFFFFFFF);
	} else if (cs >= 0.0f) {
		const float xl = x1 - s * cs;
		const float xy[8] = { xl, cy - s * grow / 2, x1, y0, x1, y0 + s, xl, cy + s * grow / 2 };
		const float uv[8] = { 0, 0, 1, 0, 1, 1, 0, 1 };
		const uint32_t shade = ui_mix(0xFFFFFFFF, 0xFF8D8D8D, 1.0f - cs);
		const uint32_t colors[4] = { shade, 0xFFFFFFFF, 0xFFFFFFFF, shade };
		if (pick->cover) {
			ui_quad4(pick->cover, xy, uv, colors);
		} else {
			const uint32_t dim = ui_mix(pick->fallback, 0xFF000000, 0.5f * (1.0f - cs));
			const uint32_t c2[4] = { dim, ui_mix(pick->fallback, 0xFFFFFFFF, 0.12f), pick->fallback, dim };
			ui_quad4(NULL, xy, NULL, c2);
		}
	} else {
		// Já virou: aparece o lado de dentro da capa, à direita da dobradiça.
		const float xr = x1 - s * cs;
		const float xy[8] = { x1, y0, xr, cy - s * grow / 2, xr, cy + s * grow / 2, x1, y0 + s };
		const uint32_t colors[4] = { 0xFF383838, 0xFF242424, 0xFF1A1A1A, 0xFF2F2F2F };
		ui_quad4(NULL, xy, NULL, colors);
	}
}
