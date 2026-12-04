#include "game.h"

#include "board.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "player.h"
#include "ui.h"
#include "xsdk/audio.h"

enum { COUNT_FRAMES = 300, TRAVEL = XSDK_AUDIO_RATE_HZ * 8 / 5, NOTES = 256, HOP = 1024, SPAN = 256 };

static const uint32_t colors[5] = { 0xFF3DD14B, 0xFFF0383F, 0xFFFFD92E, 0xFF2F8BFF, 0xFFFF8C1A };
static const uint32_t levels[4] = { 0xFFF4F5F7, 0xFFFFD92E, 0xFF3DD14B, 0xFFC25CFF };

// Dificuldade: quais trastes entram, quantas notas, tolerância de tempo e quanto o medidor sobe/desce.
typedef struct {
	const char *name, *info;
	uint8_t nlanes, lane[5];
	float on_thr, off_thr; // limiares de ataque na batida e fora dela (maior = menos notas)
	uint8_t chord_mod; // acorde a cada N marcações de 8 (0 = sem acordes)
	int ms; // tolerância de cada lado
	float pen, gain;
} Diff;

static const Diff diffs[GAME_DIFFS] = {
	{ "Fácil", "3 trastes (LB RB RT), poucas notas, tolerância grande", 3, { 1, 2, 3, 0, 0 }, 1.5f, 99.0f, 0, 140, 0.03f, 0.03f },
	{ "Médio", "4 trastes (LT LB RB RT), notas na batida", 4, { 0, 1, 2, 3, 0 }, 1.25f, 2.6f, 0, 120, 0.05f, 0.028f },
	{ "Difícil", "5 trastes, notas fora da batida e acordes", 5, { 0, 1, 2, 3, 4 }, 1.1f, 1.8f, 8, 100, 0.06f, 0.025f },
	{ "Expert", "5 trastes, muitas notas, acordes e tolerância mínima", 5, { 0, 1, 2, 3, 4 }, 1.0f, 1.3f, 4, 80, 0.07f, 0.022f },
};

typedef struct {
	int32_t time;
	int32_t len; // > 0: nota longa, segura até time + len
	uint8_t lane;
	uint8_t taken; // bit p: o jogador p acertou
	bool star;
} Note;

typedef struct {
	bool on, star;
	int32_t end;
} Hold;

typedef struct {
	uint32_t tail; // notas já passadas para este jogador
	uint32_t score, streak, best, hits, total, flash[5], spark[5], judge_frames, hold_tick;
	float meter, power;
	Hold hold[5];
	bool active, out;
	const char *judge;
} Player;

static struct {
	Note notes[NOTES];
	Player p[2];
	uint32_t head; // criadas
	double slot; // próximo ponto da grade (meia batida), em amostras
	float bpm, candidate, mean;
	uint32_t countdown, wait, slots, prev, eligible;
	bool has_prev, done, paused;
	int diff, players;
	int32_t win;
} g;

static int32_t offset_samples;
static int cfg_diff = 1, cfg_players = 1;

void game_set_offset(int ms) { offset_samples = ms * (XSDK_AUDIO_RATE_HZ / 1000); }
uint32_t game_score(void) { return g.p[0].score; }
const char *game_diff_name(int diff) { return diffs[diff % GAME_DIFFS].name; }
const char *game_diff_info(int diff) { return diffs[diff % GAME_DIFFS].info; }

void game_config(int diff, int players)
{
	cfg_diff = diff < 0 ? 0 : (diff >= GAME_DIFFS ? GAME_DIFFS - 1 : diff);
	cfg_players = players == 2 ? 2 : 1;
}

void game_start(void)
{
	memset(&g, 0, sizeof g);
	g.diff = cfg_diff;
	g.players = cfg_players;
	g.win = diffs[g.diff].ms * (XSDK_AUDIO_RATE_HZ / 1000);
	g.countdown = COUNT_FRAMES;
	for (int p = 0; p < 2; p++)
		g.p[p].meter = 0.5f;
}

static float flux_at(uint32_t i)
{
	float f;
	int lane;
	player_hop(i, &f, &lane);
	return f;
}

// BPM por autocorrelação dos ataques nos últimos 5 s, entre 70 e 180.
static void estimate(void)
{
	const uint32_t count = player_hop_count();
	if (count < 128)
		return;
	const uint32_t n = count < SPAN ? count : SPAN;
	static float x[SPAN];
	float mean = 0;
	for (uint32_t i = 0; i < n; i++)
		mean += x[i] = flux_at(count - n + i);
	mean /= (float)n;
	g.mean = mean;
	for (uint32_t i = 0; i < n; i++)
		x[i] -= mean;
	float best = 0, found = 0;
	for (int bpm = 70; bpm <= 180; bpm++) {
		const float lag = 60.0f * XSDK_AUDIO_RATE_HZ / HOP / (float)bpm;
		float sum = 0;
		for (int m = 1; m <= 2; m++) {
			const uint32_t whole = (uint32_t)(lag * (float)m);
			const float part = lag * (float)m - (float)whole;
			float c = 0;
			for (uint32_t i = whole + 1; i < n; i++)
				c += x[i] * (x[i - whole] * (1 - part) + x[i - whole - 1] * part);
			sum += c / (float)(n - whole) / (float)m;
		}
		sum *= 1.0f - 0.2f * fabsf(log2f((float)bpm / 120.0f)); // evita o dobro e a metade
		if (sum > best) {
			best = sum;
			found = (float)bpm;
		}
	}
	if (found <= 0)
		return;
	if (g.bpm <= 0)
		g.bpm = found;
	else if (fabsf(found - g.bpm) < 6)
		g.bpm += 0.3f * (found - g.bpm);
	else if (fabsf(found - g.candidate) < 4)
		g.bpm = found; // duas leituras iguais: a música mudou
	g.candidate = found;
}

// O primeiro ponto ainda em uso por algum jogador.
static uint32_t base_tail(void)
{
	uint32_t t = g.p[0].tail;
	if (g.players == 2 && g.p[1].tail < t)
		t = g.p[1].tail;
	return t;
}

// Uma nota seguida de um vão de pelo menos uma batida pode virar nota longa (uma em cada três).
static void add(int32_t time, int lane)
{
	if (g.head - base_tail() >= NOTES)
		return;
	if (g.has_prev && g.prev >= base_tail() && g.bpm > 0) {
		Note *const p = &g.notes[g.prev % NOTES];
		const int32_t beat = (int32_t)(60.0f * XSDK_AUDIO_RATE_HZ / g.bpm);
		const int32_t gap = time - p->time;
		if (gap >= beat && p->len == 0 && ++g.eligible % 3 == 0) {
			int32_t len = gap - beat / 3;
			if (len > beat * 2)
				len = beat * 2;
			if (len >= beat / 2)
				p->len = len;
		}
	}
	g.prev = g.head;
	g.has_prev = true;
	g.notes[g.head++ % NOTES] = (Note){ .time = time, .lane = (uint8_t)lane, .star = g.slots / 32 % 3 == 2 };
}

static int map_lane(int raw)
{
	const Diff *const d = &diffs[g.diff];
	return d->lane[raw * d->nlanes / 5];
}

// Notas só na grade das batidas; a grade se ajusta aos ataques que encontra.
static void chart(void)
{
	if (g.bpm <= 0)
		return;
	const Diff *const d = &diffs[g.diff];
	const double step = 30.0 * XSDK_AUDIO_RATE_HZ / g.bpm;
	const uint32_t count = player_hop_count();
	while (g.head - base_tail() < NOTES - 2) {
		const uint32_t at = (uint32_t)(g.slot / HOP);
		if (at + 4 >= count)
			break;
		float peak = 0;
		int lane = 0, offset = 0;
		for (int k = -3; k <= 3; k++) {
			if ((int)at + k < 0)
				continue;
			float f;
			int band;
			player_hop(at + (uint32_t)k, &f, &band);
			if (f > peak) {
				peak = f;
				lane = band == 0 ? (int)(g.slots / 4 % 2) : (band == 1 ? 2 : 3 + (int)(g.slots / 2 % 2));
				offset = k;
			}
		}
		const bool on_beat = g.slots % 2 == 0;
		if (peak > g.mean * (on_beat ? d->on_thr : d->off_thr) + 1e-4f) {
			add((int32_t)g.slot, map_lane(lane));
			if (d->chord_mod && on_beat && g.slots % (uint32_t)(2 * d->chord_mod) == 0 && peak > g.mean * 4) {
				const int other = map_lane(lane < 4 ? lane + 1 : 3);
				if (other != map_lane(lane))
					add((int32_t)g.slot, other);
			}
			g.slot += (double)offset * HOP * 0.25;
		}
		g.slot += step;
		g.slots++;
	}
}

static uint32_t multiplier(const Player *q)
{
	return (q->streak >= 30 ? 4 : 1 + q->streak / 10) * (q->active ? 2 : 1);
}

static void miss(Player *q, const char *text)
{
	q->streak = 0;
	q->meter -= diffs[g.diff].pen;
	q->judge = text;
	q->judge_frames = 30;
}

static void player_step(int pi, const GameInput *in, int32_t now)
{
	Player *const q = &g.p[pi];
	const Diff *const d = &diffs[g.diff];
	const int32_t win = g.win;
	for (int l = 0; l < 5; l++) {
		q->flash[l] = in->frets >> l & 1 ? 10 : (q->flash[l] ? q->flash[l] - 1 : 0);
		if (q->spark[l])
			q->spark[l]--;
	}
	if (q->judge_frames)
		q->judge_frames--;
	if (q->out) {
		while (q->tail < g.head && g.notes[q->tail % NOTES].time < now)
			q->tail++;
		return;
	}
	if (in->star && q->power >= 0.5f)
		q->active = true;
	if (q->active) {
		q->power -= 1.0f / 600;
		if (q->power <= 0) {
			q->power = 0;
			q->active = false;
		}
	}
	// Notas longas: segurar o traste rende pontos; soltar antes do fim perde o resto.
	for (int l = 0; l < 5; l++) {
		Hold *const h = &q->hold[l];
		if (!h->on)
			continue;
		if (now >= h->end - win / 2) {
			h->on = false;
			q->score += 25 * multiplier(q);
		} else if (!(in->held >> l & 1)) {
			h->on = false;
		} else {
			q->flash[l] = 10;
			if (++q->hold_tick % 6 == 0)
				q->score += 4 * multiplier(q);
			if (h->star)
				q->power = q->power > 0.999f ? 1.0f : q->power + 0.0008f;
		}
	}
	while (q->tail < g.head) {
		const Note *const n = &g.notes[q->tail % NOTES];
		if (!(n->taken >> pi & 1) && now - n->time <= win)
			break;
		if (!(n->taken >> pi & 1)) {
			q->total++;
			miss(q, "ERROU");
		}
		q->tail++;
	}
	for (int l = 0; l < 5; l++) {
		if (!(in->frets >> l & 1))
			continue;
		bool hit = false;
		for (uint32_t i = q->tail; i < g.head && !hit; i++) {
			Note *const n = &g.notes[i % NOTES];
			const int32_t off = n->time - now;
			if (off > win)
				break;
			if (n->lane != l || (n->taken >> pi & 1))
				continue;
			hit = true;
			n->taken |= (uint8_t)(1u << pi);
			q->total++;
			q->hits++;
			q->streak++;
			q->best = q->streak > q->best ? q->streak : q->best;
			q->score += 50 * multiplier(q);
			q->meter += d->gain;
			q->spark[l] = 14;
			if (n->len > 0)
				q->hold[l] = (Hold){ .on = true, .star = n->star, .end = n->time + n->len };
			if (n->star)
				q->power = q->power > 0.93f ? 1 : q->power + 0.07f;
			q->judge = off < win / 2 && off > -win / 2 ? "PERFEITO" : "BOM";
			q->judge_frames = 30;
		}
		if (!hit)
			miss(q, "FORA");
	}
	q->meter = q->meter > 1 ? 1 : q->meter;
	if (q->meter <= 0) {
		q->meter = 0;
		q->out = true;
		q->active = false;
		q->judge = "FORA DA BANDA";
		q->judge_frames = 90;
	}
}

bool game_update(const GameInput in[2])
{
	if (g.done)
		return false;
	if (in[0].pause && !g.countdown) {
		g.paused = !g.paused;
		player_toggle_pause();
	}
	if (g.paused)
		return true;
	if (g.wait++ % 120 == 0 || g.bpm <= 0)
		estimate();
	chart();
	if (g.countdown) {
		if (--g.countdown == 0 && player_paused())
			player_toggle_pause();
		return true;
	}
	if (player_finished(0)) {
		g.done = true;
		return false;
	}
	const int32_t now = (int32_t)player_position() - offset_samples;
	bool any = false;
	for (int pi = 0; pi < g.players; pi++) {
		player_step(pi, &in[pi], now);
		any = any || !g.p[pi].out;
	}
	if (!any) {
		g.done = true;
		if (!player_paused())
			player_toggle_pause();
	}
	return !g.done;
}

// ---- Desenho ----

static float hx = 640.0f, hs = 1.0f; // centro e escala da pista que está sendo desenhada

// d de 0 (linha de acerto) a 1 (fundo); lane em larguras de traste, 0 a 5.
static float depth_y(float d) { return 590.0f - 470.0f * d * (1.6f - 0.6f * d); }
static float lane_x(float lane, float y) { return hx + (lane - 2.5f) * (50.0f + (y - 120.0f) * 0.14f) * hs; }

static void oval(float x, float y, float rx, float ry, uint32_t color)
{
	for (int i = 0; i < 14; i++) {
		const float a = (float)i * 0.4488f, b = a + 0.4488f;
		const float xy[8] = { x, y, x + cosf(a) * rx, y + sinf(a) * ry, x + cosf(b) * rx, y + sinf(b) * ry, x, y };
		const uint32_t k[4] = { color, color, color, color };
		ui_quad4(NULL, xy, NULL, k);
	}
}

// Faixa do braço entre as posições a e b, do topo (120) até embaixo (640).
static void strip(float a, float b, uint32_t top, uint32_t bottom)
{
	const float xy[8] = { lane_x(a, 120), 120, lane_x(b, 120), 120, lane_x(b, 640), 640, lane_x(a, 640), 640 };
	const uint32_t k[4] = { top, top, bottom, bottom };
	ui_quad4(NULL, xy, NULL, k);
}

// Cauda de uma nota longa, de d0 a d1 (0 = linha de acerto, 1 = fundo).
static void tail(int lane, float d0, float d1, uint32_t color)
{
	if (d0 < 0)
		d0 = 0;
	if (d1 > 1)
		d1 = 1;
	if (d1 <= d0)
		return;
	const float y0 = depth_y(d0), y1 = depth_y(d1), w = 0.08f;
	const float xy[8] = { lane_x((float)lane + 0.5f - w, y0), y0, lane_x((float)lane + 0.5f + w, y0), y0,
		lane_x((float)lane + 0.5f + w, y1), y1, lane_x((float)lane + 0.5f - w, y1), y1 };
	const uint32_t k[4] = { color, color, color, color };
	ui_quad4(NULL, xy, NULL, k);
}

static void gem(float x, float y, float r, uint32_t color, bool star)
{
	oval(x, y + r * 0.12f, r, r * 0.5f, 0xFF101014);
	oval(x, y, r * 0.88f, r * 0.42f, star ? 0xFFDBDBDB : 0xFFD8DCE4);
	oval(x, y - r * 0.08f, r * 0.7f, r * 0.32f, color);
	oval(x, y - r * 0.16f, r * 0.3f, r * 0.13f, 0xFFFFFFFF);
}

// Painel de vidro azul, como o resto do aplicativo.
static void panel(float x, float y, float w, float h)
{
	ui_rect(x + 4, y + 6, w, h, 0x50000000);
	ui_gradient(x - 1, y - 1, w + 2, h + 2, 0xFFE0E0E0, 0xFF3A7BC8);
	ui_gradient(x, y, w, h, 0xE6444444, 0xE61B1B1B);
	ui_gradient(x, y, w, h * 0.45f, 0x44FFFFFF, 0x08FFFFFF);
}

static void stext(float x, float y, uint32_t scale, uint32_t color, const char *text)
{
	ui_text(x + 2, y + 2, scale, 0xA00F0F0F, text);
	ui_text(x, y, scale, color, text);
}

static void stext_center(float x, float y, uint32_t scale, uint32_t color, const char *text)
{
	ui_text_center(x + 2, y + 2, scale, 0xA00F0F0F, text);
	ui_text_center(x, y, scale, color, text);
}

// Placar, multiplicador, sequência, medidor e poder de um jogador, num painel acima da pista.
static void hud(int pi, float x, float w)
{
	const Player *const q = &g.p[pi];
	char line[48];
	const float y = 24;
	panel(x, y, w, 92);
	stext(x + 14, y + 8, 1, 0xFFD1D1D1, g.players == 2 ? (pi == 0 ? "JOGADOR 1" : "JOGADOR 2") : "PONTOS");
	snprintf(line, sizeof line, "%u", (unsigned)q->score);
	stext(x + 14, y + 28, 3, 0xFFF4F5F7, line);
	const uint32_t level = q->streak >= 30 ? 3 : q->streak / 10;
	snprintf(line, sizeof line, "x%u", (unsigned)multiplier(q));
	stext(x + w - 150, y + 4, 2, q->active ? 0xFF7FE8FF : levels[level], line);
	for (uint32_t i = 0; i < 10; i++)
		oval(x + 20 + (float)i * 16, y + 78, 5, 5, i < (level == 3 ? 10 : q->streak % 10) ? levels[level] : 0xFF3E3E3E);
	// Medidor de rock: vermelho, amarelo, verde com o ponteiro.
	const float mx = x + w - 150;
	for (int i = 0; i < 3; i++)
		ui_gradient(mx + (float)i * 46, y + 52, 44, 14, ui_mix(colors[i == 0 ? 1 : (i == 1 ? 2 : 0)], 0xFFFFFFFF, 0.3f),
			colors[i == 0 ? 1 : (i == 1 ? 2 : 0)]);
	ui_rect(mx - 2 + 138 * q->meter, y + 46, 4, 30, 0xFFFFFFFF);
	ui_rect(mx, y + 77, 138, 8, 0xFF282828);
	ui_rect(mx, y + 77, 138 * q->power, 8, q->power >= 0.5f ? 0xFF7FE8FF : 0xFF7F7F7F);
}

// A figura da prancha em perspectiva, rolando junto com as notas. Fatias finas para não entortar.
static void board(int32_t now)
{
	float u0, u1;
	const XsdkTexture *const t = board_texture(&u0, &u1);
	if (!t)
		return;
	const float length = (float)TRAVEL;
	float d = -0.065f;
	while (d < 1.0f) {
		// posição na figura: cresce para o fundo; v anda ao contrário e dá a volta em 1
		const float pos = fmodf((float)now + d * (float)TRAVEL, length) / length;
		const float p = pos < 0 ? pos + 1 : pos;
		float step = 1.0f - p; // até a emenda
		if (step > 0.03f)
			step = 0.03f;
		if (step < 0.0005f)
			step = 0.0005f;
		const float e = d + step > 1 ? 1 : d + step;
		const float v0 = 1 - p, v1 = v0 - (e - d) < 0 ? 0 : v0 - (e - d);
		const float y0 = depth_y(d), y1 = depth_y(e);
		const uint32_t c0 = ui_alpha(0xFFFFFFFF, (uint32_t)(255 - 150 * (d < 0 ? 0 : d)));
		const uint32_t c1 = ui_alpha(0xFFFFFFFF, (uint32_t)(255 - 150 * (e < 0 ? 0 : e)));
		for (int l = 0; l < 5; l++) {
			const float a = u0 + (u1 - u0) * (float)l / 5, b = u0 + (u1 - u0) * (float)(l + 1) / 5;
			ui_quad4(t, (const float[]){ lane_x((float)l, y1), y1, lane_x((float)l + 1, y1), y1,
					 lane_x((float)l + 1, y0), y0, lane_x((float)l, y0), y0 },
				(const float[]){ a, v1, b, v1, b, v0, a, v0 }, (const uint32_t[]){ c1, c1, c0, c0 });
		}
		d = e;
	}
}

// Labaredas que saem do traste acertado.
static void fire(float x, float life)
{
	for (int i = -2; i <= 2; i++) {
		const float h = (90.0f - 18.0f * (float)(i * i)) * life * hs, bx = x + (float)i * 14 * hs;
		const float xy[8] = { bx - 13 * hs, 590, bx + (float)i * 6, 590 - h, bx + (float)i * 6, 590 - h, bx + 13 * hs, 590 };
		const uint32_t k[4] = { 0xF0FFE060, 0x00FF3000, 0x00FF3000, 0xF0FF7010 };
		ui_quad4(NULL, xy, NULL, k);
	}
}

static void highway(int pi, float cx, float scale, const char *keys[5])
{
	const Player *const q = &g.p[pi];
	const Diff *const d = &diffs[g.diff];
	bool used[5] = { false };
	for (int i = 0; i < d->nlanes; i++)
		used[d->lane[i]] = true;
	hx = cx;
	hs = scale;
	const int32_t now = (int32_t)player_position() - offset_samples;
	strip(0, 5, 0xF0101012, 0xFF101012);
	board(now);
	strip(-0.16f, 0, 0xFF55555C, 0xFFE8E8F0); // trilhos cromados
	strip(-0.09f, -0.05f, 0xFF202024, 0xFF303036);
	strip(5, 5.16f, 0xFF55555C, 0xFFE8E8F0);
	strip(5.05f, 5.09f, 0xFF202024, 0xFF303036);
	for (int l = 0; l < 5; l++)
		if (used[l])
			strip((float)l + 0.495f, (float)l + 0.505f, 0x30FFFFFF, q->active ? 0xFF7FE8FF : 0xB0C8C8D0);
	// Trastes que descem no tempo da música; o braço pulsa na batida.
	if (g.bpm > 0) {
		const float beat = 60.0f * XSDK_AUDIO_RATE_HZ / g.bpm;
		const float pulse = 1.0f - fmodf((float)now < 0 ? 0.0f : (float)now, beat) / beat;
		strip(0, 5, 0x00000000, ui_alpha(q->active ? 0xFF00E5FF : 0xFF7FC8FF, (uint32_t)(4.0f + 34.0f * pulse * pulse)));
		for (float t = beat - fmodf((float)now, beat); t < TRAVEL; t += beat) {
			const float y = depth_y(t / TRAVEL);
			ui_rect(lane_x(0, y), y, lane_x(5, y) - lane_x(0, y), 4, 0xD0B8B8C0); // traste de metal
			ui_rect(lane_x(0, y), y + 4, lane_x(5, y) - lane_x(0, y), 2, 0x90000000);
		}
	}
	for (int l = 0; l < 5; l++) {
		const float x = lane_x((float)l + 0.5f, 590);
		const float a = used[l] ? 1.0f : 0.35f;
		oval(x, 592, 50 * hs, 26 * hs, ui_alpha(colors[l], (uint32_t)(255 * a)));
		oval(x, q->flash[l] ? 594 : 588, 38 * hs, 18 * hs, q->flash[l] ? ui_mix(colors[l], 0xFFFFFFFF, 0.6f) : 0xFF202020);
		oval(x, 582, 24 * hs, 5 * hs, 0x40FFFFFF); // brilho
		if (used[l])
			ui_text_center(x, 624, 1, colors[l], keys[l]);
	}
	// Caudas das notas longas: as que seguram agora saem da linha de acerto.
	for (int l = 0; l < 5 && !g.done; l++)
		if (q->hold[l].on)
			tail(l, 0, (float)(q->hold[l].end - now) / TRAVEL, ui_mix(colors[l], 0xFFFFFFFF, 0.5f));
	for (uint32_t i = g.head; i-- > q->tail && !g.done;) {
		const Note *const n = &g.notes[i % NOTES];
		if (n->len > 0 && !(n->taken >> pi & 1))
			tail(n->lane, (float)(n->time - now) / TRAVEL, (float)(n->time + n->len - now) / TRAVEL, ui_alpha(colors[n->lane], 0xB8));
	}
	for (int l = 0; l < 5 && !g.done; l++) {
		if (!q->spark[l])
			continue;
		fire(lane_x((float)l + 0.5f, 590), (float)q->spark[l] / 14.0f);
		const float r = (34.0f + (float)(14 - q->spark[l]) * 4.0f) * hs;
		oval(lane_x((float)l + 0.5f, 590), 592, r, r * 0.5f, ui_alpha(ui_mix(colors[l], 0xFFFFFFFF, 0.5f), q->spark[l] * 14));
	}
	for (uint32_t i = g.head; i-- > q->tail && !g.done;) {
		const Note *const n = &g.notes[i % NOTES];
		const float dd = (float)(n->time - now) / TRAVEL;
		if ((n->taken >> pi & 1) || dd > 1 || dd < -0.1f)
			continue;
		const float y = depth_y(dd);
		gem(lane_x((float)n->lane + 0.5f, y), y, (22 + 26 * (1 - dd)) * hs, colors[n->lane], n->star);
	}
	if (q->judge_frames)
		stext_center(cx, 450, 2, q->out ? 0xFFFF6A6A : 0xFFFFFFFF, q->judge);
}

static void stars(float cx, float y, uint32_t accuracy)
{
	const uint32_t lit = accuracy >= 95 ? 5 : (accuracy >= 85 ? 4 : (accuracy >= 70 ? 3 : (accuracy >= 50 ? 2 : 1)));
	for (uint32_t i = 0; i < 5; i++) {
		const float x = cx + ((float)i - 2.0f) * 44;
		oval(x, y, 16, 16, i < lit ? 0xFFFFD92E : 0xFF484848);
		oval(x - 4, y - 5, 6, 5, i < lit ? 0xFFFFFFFF : 0x00000000);
	}
}

static void result_column(int pi, float cx, bool winner)
{
	const Player *const q = &g.p[pi];
	char line[64];
	const uint32_t acc = q->total ? q->hits * 100 / q->total : 0;
	if (g.players == 2)
		stext_center(cx, 262, 1, winner ? 0xFFFFD92E : 0xFFD1D1D1, pi == 0 ? "JOGADOR 1" : "JOGADOR 2");
	snprintf(line, sizeof line, "%u", (unsigned)q->score);
	stext_center(cx, 292, 3, 0xFFF4F5F7, line);
	stars(cx, 360, acc);
	snprintf(line, sizeof line, "Acertos %u%%", (unsigned)acc);
	ui_text_center(cx, 396, 1, 0xFFD0D0D0, line);
	snprintf(line, sizeof line, "Maior sequência %u", (unsigned)q->best);
	ui_text_center(cx, 420, 1, 0xFFD0D0D0, line);
	if (q->out)
		ui_text_center(cx, 444, 1, 0xFFFF8A8A, "Saiu da banda");
}

static bool veil_light;
void game_set_veil(bool light) { veil_light = light; }

void game_draw(const char *title)
{
	static const char *keys[5] = { "LT", "LB", "RB", "RT", "A" };
	char line[96];
	if (veil_light)
		ui_gradient(0, 0, 1280, 720, 0x10000000, 0x60000000); // o quarto aparece por baixo
	else
		ui_gradient(0, 0, 1280, 720, 0x40000000, 0xB0000000); // o fundo animado aparece por baixo
	if (g.players == 2) {
		highway(0, 330, 0.62f, keys);
		highway(1, 950, 0.62f, keys);
		hud(0, 140, 380);
		hud(1, 760, 380);
		stext_center(640, 40, 1, 0xFFF4F5F7, title);
		snprintf(line, sizeof line, "%s   %u BPM", diffs[g.diff].name, (unsigned)(g.bpm + 0.5f));
		ui_text_center(640, 66, 1, 0xFFD1D1D1, line);
	} else {
		highway(0, 640, 1.0f, keys);
		hud(0, 430, 420);
		stext(40, 30, 1, 0xFFF4F5F7, title);
		snprintf(line, sizeof line, "%s   %u BPM", diffs[g.diff].name, (unsigned)(g.bpm + 0.5f));
		ui_text(40, 58, 1, 0xFFD1D1D1, line);
	}
	if (g.countdown) {
		snprintf(line, sizeof line, "%u", (unsigned)(g.countdown + 59) / 60);
		stext_center(640, 300, 5, 0xE0FFFFFF, line);
		stext_center(640, 250, 1, 0xFFD1D1D1, "PREPARE-SE");
	}
	if (g.paused) {
		panel(440, 260, 400, 140);
		stext_center(640, 290, 3, 0xFFF4F5F7, "PAUSADO");
		ui_text_center(640, 350, 1, 0xFFD0D0D0, "Start continua   Back sai");
	}
	if (g.done) {
		const bool two = g.players == 2;
		panel(two ? 240 : 340, 190, two ? 800 : 600, 340);
		const bool failed = !two && g.p[0].out;
		stext_center(640, 214, 2, 0xFFE8D5A8, failed ? "A plateia desistiu" : "Música concluída");
		if (two) {
			const bool tie = g.p[0].score == g.p[1].score;
			const int win = g.p[0].score >= g.p[1].score ? 0 : 1;
			result_column(0, 440, !tie && win == 0);
			result_column(1, 840, !tie && win == 1);
			stext_center(640, 470, 2, 0xFFFFD92E, tie ? "EMPATE" : (win == 0 ? "JOGADOR 1 VENCEU" : "JOGADOR 2 VENCEU"));
		} else {
			result_column(0, 640, true);
		}
		ui_text_center(640, 502, 1, 0xFFD1D1D1, "A jogar de novo   Y mudar dificuldade   Back sair");
	} else if (!g.paused) {
		ui_text_center(640, 686, 1, 0xFFADADAD, "Segure as notas longas   Y poder   Start pausa   Esquerda/Direita fundo   Back sai");
	}
}
