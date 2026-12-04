#include "sfx.h"

#include <math.h>
#include <stdlib.h>

enum { RATE = 48000, VOICES = 4, QUEUE = 8 };

#define LOAD(x) __atomic_load_n(&(x), __ATOMIC_ACQUIRE)
#define STORE(x, v) __atomic_store_n(&(x), (v), __ATOMIC_RELEASE)

typedef struct {
	const float *data;
	uint32_t len, pos;
} Voice;

static float *wave[SFX_COUNT];
static uint32_t wave_len[SFX_COUNT];
static uint32_t queue[QUEUE], q_write, q_read; // fila da thread principal para o alimentador
static Voice voice[VOICES]; // só o alimentador mexe

static const float TWO_PI = 6.2831853f;
static uint32_t rain_on, thunder_new;

void sfx_rain(bool on) { STORE(rain_on, on ? 1u : 0u); }
void sfx_thunder(void) { STORE(thunder_new, 1u); }

static float noise(uint32_t *seed)
{
	*seed = *seed * 1664525u + 1013904223u;
	return (float)(int32_t)*seed / 2147483648.0f;
}

// Todos os sons ficam baixos (pico perto de 0,4): são detalhes, não efeitos.
static float make(Sfx sound, float t, float *phase, float *lp, uint32_t *seed)
{
	const float n = noise(seed);
	*lp += 0.25f * (n - *lp);
	const float hiss = n - *lp; // ruído agudo
	switch (sound) {
	case SFX_PICK: // clique suave
		return (0.30f * hiss + 0.22f * sinf(TWO_PI * 1100.0f * t)) * expf(-t * 60.0f);
	case SFX_DROP: { // batida grave e curta
		*phase += TWO_PI * (55.0f + 60.0f * expf(-t * 40.0f)) / (float)RATE;
		return (0.45f * sinf(*phase) + 0.10f * hiss) * expf(-t * 35.0f);
	}
	case SFX_TV_ON: { // "pof" grave e um chiado que some
		const float attack = t < 0.02f ? t / 0.02f : 1.0f;
		*phase += TWO_PI * 60.0f / (float)RATE;
		return 0.35f * sinf(*phase) * expf(-t * 30.0f) + 0.20f * (*lp) * 3.0f * attack * expf(-t * 8.0f);
	}
	case SFX_TV_OFF: { // o tubo apagando: tom que desce
		*phase += TWO_PI * (40.0f + 1500.0f * expf(-t * 18.0f)) / (float)RATE;
		return 0.28f * sinf(*phase) * expf(-t * 14.0f) + 0.08f * hiss * expf(-t * 40.0f);
	}
	case SFX_NEEDLE: { // pouso da agulha e estalinhos de vinil
		*phase += TWO_PI * 70.0f / (float)RATE;
		const float pop = (*seed >> 8) % 1100u == 0 ? 0.5f * noise(seed) : 0.0f;
		return 0.35f * sinf(*phase) * expf(-t * 25.0f) + pop * expf(-t * 4.0f) + 0.03f * n * expf(-t * 6.0f);
	}
	case SFX_PHONE: { // bip bip
		const float u = t < 0.13f ? t : t - 0.13f;
		const float env = u < 0.07f ? 0.5f - 0.5f * cosf(TWO_PI * u / 0.07f) : 0.0f;
		return 0.22f * sinf(TWO_PI * 1250.0f * t) * env;
	}
	case SFX_BEEP: // contagem 3-2-1
		return 0.30f * sinf(TWO_PI * 660.0f * t) * expf(-t * 7.0f);
	case SFX_GO: // largada
		return 0.28f * (sinf(TWO_PI * 1320.0f * t) + 0.4f * sinf(TWO_PI * 1980.0f * t)) * expf(-t * 5.0f);
	case SFX_ITEM: { // caixa de item: arpejo subindo
		static const float mul[5] = { 1.0f, 1.25f, 1.5f, 2.0f, 2.0f };
		const int k = (int)(t / 0.06f) > 4 ? 4 : (int)(t / 0.06f);
		const float u = t - (float)k * 0.06f;
		return 0.24f * sinf(TWO_PI * 660.0f * mul[k] * t) * expf(-u * 12.0f);
	}
	case SFX_BOOST: { // turbo: sopro que sobe
		*phase += TWO_PI * (180.0f + 900.0f * t) / (float)RATE;
		const float env = t < 0.5f ? sinf(3.14159f * t / 0.5f) : 0.0f;
		return 0.30f * env * (0.5f * hiss + 0.5f * sinf(*phase));
	}
	case SFX_FRUIT: // moedinha
		return 0.22f * sinf(TWO_PI * (t < 0.05f ? 1400.0f : 2000.0f) * t) * expf(-t * 18.0f);
	case SFX_FINISH: { // fanfarra de chegada
		static const float fr[4] = { 523.0f, 659.0f, 784.0f, 1047.0f };
		const int k = (int)(t / 0.12f) > 3 ? 3 : (int)(t / 0.12f);
		const float u = t - (float)k * 0.12f;
		return 0.20f * (sinf(TWO_PI * fr[k] * t) + 0.3f * sinf(2.0f * TWO_PI * fr[k] * t)) * expf(-u * (k < 3 ? 14.0f : 3.0f));
	}
	default:
		return 0.0f;
	}
}


// ---- música de chip do Kart: lead (pulso), baixo (triângulo) e bateria, 7 músicas curtas em repetição ----
#define REST 99
typedef struct {
	int bpm, root, style;
	float duty;
	int8_t mel[32]; // 4 compassos de 8 colcheias: semitons acima da tônica
	int8_t chord[4]; // tônica do baixo em cada compasso
} Song;
static const Song songs[7] = {
	{ 148, 60, 0, 0.50f, { 0, 4, 7, 12, 7, 4, 7, 9, 5, 9, 12, 17, 12, 9, 12, 14, 7, 11, 14, 19, 14, 11, 14, 12, 12, 9, 7, 4, 7, 4, 2, 0 }, { 0, 5, 7, 0 } },
	{ 128, 57, 1, 0.25f, { 0, REST, 4, 5, 4, 1, 0, REST, 0, 1, 4, 7, 8, 7, 4, 1, 5, 4, 1, 0, 1, 4, 5, REST, 7, 8, 11, 12, 11, 8, 7, 4 }, { 0, 0, 5, 7 } },
	{ 112, 64, 2, 0.50f, { 0, REST, 7, REST, 12, REST, 7, REST, 5, REST, 9, REST, 12, REST, 9, REST, 4, REST, 7, REST, 11, REST, 7, REST, 12, 11, 7, 4, 2, REST, 0, REST }, { 0, 5, 7, 0 } },
	{ 124, 62, 3, 0.25f, { 4, 7, 9, 7, 4, 7, 9, 12, 5, 9, 12, 9, 5, 9, 12, 14, 7, 11, 14, 11, 7, 11, 14, 16, 12, 9, 7, 4, 2, 4, 0, REST }, { 0, 5, 7, 0 } },
	{ 138, 57, 4, 0.50f, { 0, 7, 12, 7, 0, 7, 12, 7, 8, 12, 15, 12, 8, 12, 15, 12, 3, 7, 10, 15, 10, 7, 10, 7, 10, 14, 17, 14, 10, 14, 17, 14 }, { 0, -4, 3, -2 } },
	{ 160, 52, 5, 0.125f, { 0, 0, 3, 0, 5, 0, 3, 0, 0, 0, 7, 0, 8, 7, 5, 3, 0, 0, 3, 0, 5, 6, 5, 3, 7, 6, 5, 3, 0, 3, 0, REST }, { 0, 0, -4, -2 } },
	{ 120, 60, 0, 0.50f, { 0, 4, 7, 4, 9, 7, 4, 7, 5, 9, 12, 9, 7, 5, 4, 2, 4, 7, 11, 7, 9, 7, 4, 2, 0, 4, 7, 12, 11, 9, 7, REST }, { 0, 5, 7, 0 } },
};
static uint32_t music_song;
void sfx_music(int song) { STORE(music_song, song < 0 || song > 6 ? 0u : (uint32_t)song + 1u); }

static void music_mix(volatile float *left, volatile float *right, uint32_t n, float gain)
{
	static uint32_t cur, spos, seed = 4242u;
	static int step;
	static float level, lph, bph, kph, lf, bf, kf, lenv, benv, kamp, samp, hamp, lp;
	const uint32_t want = LOAD(music_song);
	const float target = want ? 1.0f : 0.0f;
	if (want && want != cur) { // música nova: recomeça do zero, entrando com suavidade
		cur = want, step = 0, spos = 0, level = 0.0f;
		lf = bf = lenv = benv = kamp = samp = hamp = lph = bph = 0.0f;
	}
	for (uint32_t i = 0; i < n && cur && (level > 0.0005f || target > 0.0f); i++) {
		const Song *const sg = &songs[cur - 1];
		const uint32_t slen = (uint32_t)(RATE * 30 / sg->bpm);
		level += (target - level) * 0.00004f;
		if (spos == 0) { // começa uma colcheia
			const int m = sg->mel[step], bq = step & 3, bn = sg->root + sg->chord[step / 8] - 12 + (bq == 2 ? 7 : (bq == 3 ? 12 : 0));
			lf = m == REST ? 0.0f : 440.0f * exp2f((float)(sg->root + m - 69) / 12.0f);
			bf = 440.0f * exp2f((float)(bn - 69) / 12.0f);
			lenv = benv = 1.0f;
			const int s = step;
			bool kick, snare, hh;
			switch (sg->style) {
			case 0: kick = !(s & 3), snare = (s & 3) == 2, hh = true; break;
			case 1: kick = (s & 7) == 0 || (s & 7) == 3, snare = (s & 7) == 4, hh = s & 1; break;
			case 2: kick = (s & 7) == 0, snare = false, hh = (s & 3) == 2; break;
			case 3: kick = (s & 7) == 0, snare = (s & 7) == 4, hh = s & 1; break;
			case 4: kick = !(s & 1), snare = (s & 3) == 2, hh = s & 1; break;
			default: kick = !(s & 3) || (s & 7) == 7, snare = (s & 3) == 2, hh = true; break;
			}
			if (kick)
				kamp = 1.0f, kf = 130.0f;
			if (snare)
				samp = 1.0f;
			if (hh)
				hamp = 1.0f;
		}
		const float w = noise(&seed);
		lp += 0.25f * (w - lp);
		lph += lf / (float)RATE, bph += bf / (float)RATE;
		lph -= floorf(lph), bph -= floorf(bph);
		const float att = spos < 120 ? (float)spos / 120.0f : 1.0f;
		float x = 0.0f;
		if (lf > 0.0f)
			x += 0.11f * (lph < sg->duty ? 1.0f : -1.0f) * lenv * att;
		x += 0.16f * (4.0f * fabsf(bph - 0.5f) - 1.0f) * benv;
		if (kamp > 0.002f) {
			kf = 48.0f + (kf - 48.0f) * 0.9992f;
			kph += TWO_PI * kf / (float)RATE;
			if (kph > TWO_PI)
				kph -= TWO_PI;
			x += 0.22f * sinf(kph) * kamp;
		}
		x += 0.09f * w * samp + 0.05f * (w - lp) * hamp;
		lenv *= 0.99988f, benv *= 0.99985f, kamp *= 0.9993f, samp *= 0.9996f, hamp *= 0.998f;
		x *= level * gain * 0.8f;
		for (int c = 0; c < 2; c++) {
			volatile float *const out = c ? right : left;
			const float m = out[i] + x;
			out[i] = m > 1.0f ? 1.0f : (m < -1.0f ? -1.0f : m);
		}
		if (++spos >= slen)
			spos = 0, step = (step + 1) & 31;
	}
	if (!want && level <= 0.0005f)
		cur = 0;
}

bool sfx_init(void)
{
	static const float seconds[SFX_COUNT] = { 0.07f, 0.12f, 0.40f, 0.22f, 0.45f, 0.20f, 0.20f, 0.45f, 0.30f, 0.50f, 0.18f, 0.90f };
	bool ok = true;
	uint32_t seed = 12345u;
	for (int s = 0; s < SFX_COUNT; s++) {
		const uint32_t len = (uint32_t)(seconds[s] * (float)RATE);
		wave[s] = calloc(len, sizeof(float));
		if (!wave[s]) {
			ok = false;
			continue;
		}
		wave_len[s] = len;
		float phase = 0.0f, lp = 0.0f;
		for (uint32_t i = 0; i < len; i++) {
			float y = make((Sfx)s, (float)i / (float)RATE, &phase, &lp, &seed);
			if (i + 240 > len) // 5 ms finais descem a zero (sem estalo no corte)
				y *= (float)(len - i) / 240.0f;
			wave[s][i] = y;
		}
	}
	return ok;
}

void sfx_free(void)
{
	for (int s = 0; s < SFX_COUNT; s++) {
		free(wave[s]);
		wave[s] = NULL;
		wave_len[s] = 0;
	}
}

void sfx_play(Sfx sound)
{
	if ((unsigned)sound >= SFX_COUNT || !wave[sound])
		return;
	const uint32_t w = LOAD(q_write);
	if (w - LOAD(q_read) >= QUEUE)
		return; // fila cheia: perde este som
	queue[w % QUEUE] = (uint32_t)sound;
	STORE(q_write, w + 1);
}

void sfx_mix(volatile float *left, volatile float *right, uint32_t n, float gain)
{
	uint32_t r = LOAD(q_read);
	while (r != LOAD(q_write)) {
		const uint32_t s = queue[r % QUEUE];
		r++;
		int slot = 0; // vaga livre, ou a primeira (corta o som mais antigo)
		for (int v = 0; v < VOICES; v++) {
			if (!voice[v].data) {
				slot = v;
				break;
			}
		}
		voice[slot] = (Voice){ wave[s], wave_len[s], 0 };
	}
	STORE(q_read, r);
	music_mix(left, right, n, gain);
	{ // chuva: ruído suave nos dois lados, gotas ao acaso e trovão grave
		static uint32_t seed[2] = { 77u, 991u };
		static float level, lp[2], lp2[2], drop[2], rumble, boom;
		const float target = LOAD(rain_on) ? 1.0f : 0.0f;
		if (__atomic_exchange_n(&thunder_new, 0u, __ATOMIC_ACQ_REL))
			boom = 1.0f;
		for (uint32_t i = 0; i < n && (level > 0.0005f || target > 0.0f); i++) {
			level += (target - level) * 0.000008f; // v56: cerca de 3 s para entrar e sair (antes 1 s: o chiado "aparecia" de repente)
			rumble += 0.004f * (noise(&seed[0]) - rumble);
			boom *= 0.99998f;
			for (int c = 0; c < 2; c++) {
				const float w = noise(&seed[c]);
				lp[c] += 0.22f * (w - lp[c]);
				lp2[c] += 0.02f * (w - lp2[c]);
				if (seed[c] % 2600u == 0u)
					drop[c] = 0.12f;
				drop[c] *= 0.992f;
				const float x = (0.06f * (lp[c] - lp2[c]) + 0.16f * lp2[c] + 0.6f * drop[c] * (w - lp[c]) + 1.6f * rumble * boom) * level * gain * 0.8f; // v56: chuva mais grave e baixa (menos chiado agudo)
				volatile float *const out = c ? right : left;
				const float m = out[i] + x;
				out[i] = m > 1.0f ? 1.0f : (m < -1.0f ? -1.0f : m);
			}
		}
	}
	for (int v = 0; v < VOICES; v++) {
		Voice *const p = &voice[v];
		if (!p->data)
			continue;
		for (uint32_t i = 0; i < n && p->pos < p->len; i++, p->pos++) {
			const float x = p->data[p->pos] * gain;
			float a = left[i] + x, b = right[i] + x;
			a = a > 1.0f ? 1.0f : (a < -1.0f ? -1.0f : a);
			b = b > 1.0f ? 1.0f : (b < -1.0f ? -1.0f : b);
			left[i] = a;
			right[i] = b;
		}
		if (p->pos >= p->len)
			p->data = NULL;
	}
}
