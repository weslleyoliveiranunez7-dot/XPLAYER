#include "app.h"

#include "board.h"

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "covers.h"
#include "game.h"
#include "library.h"
#include "room.h"
#include "sfx.h"
#include "lyrics.h"
#include "player.h"
#include "radio.h"
#include "store.h"
#include "tv.h"
#include "ui.h"
#include "vinyl.h"
#include "wall.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/text.h"
#include "xsdk/thread.h"

enum {
	BEGIN_TIMEOUT_MS = 5000,
	REPEAT_DELAY_FRAMES = 20,
	REPEAT_EVERY_FRAMES = 4,
	EXIT_HOLD_FRAMES = 90, // segurar Back por 1,5 s sai
	VOLUME_STEP = 5,
	TRIGGER_THRESHOLD = 128,

	MARGIN_X = 64,
	MARGIN_Y = 36,
	CONTENT_TOP = 112,
	CONTENT_BOTTOM = 580,
	MINI_Y = 588,
	MINI_H = 64,
	GRID_COLS = 6,
	COVER_CELL = 150,
	GRID_GAP = 34,
	GRID_STRIDE = 218,
	GRID_VIEW_BOTTOM = 528, // onde o degradê do mini player começa: abaixo disso a grade fica escondida
	GRID_PAD = 12,         // folga para a capa selecionada crescer sem cortar
	ROW_H = 56,
	DETAIL_ROW_H = 52,
	POPUP_ROW_H = 48,
	QUEUE_MAX = MAX_TRACKS,
	INTRO_FRAMES = 330,
	RADIO_MAX = 96,
	RADIO_GENRES = 32,
};

static const uint32_t COLOR_BG_TOP = 0xFF2A86E0;
static const uint32_t COLOR_BG = 0xFF161616;
static const uint32_t COLOR_GRAY = 0xFF424242;
static const uint32_t COLOR_WHITE = 0xFFF4F8FF;
static const uint32_t COLOR_SECOND = 0xFFD0D0D0;
static const uint32_t COLOR_BLUE = 0xFF2FA8F0;
static const uint32_t COLOR_LBLUE = 0xFFD1D1D1;
static const uint32_t COLOR_CLEAR = 0xFF161616;

typedef enum { T_ALBUMS, T_ARTISTS, T_SONGS, T_QUEUE, TAB_COUNT } Tab;
typedef enum { S_HOME, S_LIB, S_ALBUM, S_NOW, S_FLOW, S_LISTS, S_TRACKLIST, S_SETTINGS, S_GAME, S_RADIO, S_GAMESETUP, S_TV, S_ROOM, S_MODE, S_ADMIN } Screen;
typedef enum { P_NONE, P_ALBUM, P_TRACK, P_QUEUE } PopupKind;

typedef struct {
	int32_t sel;
	float scroll;
	float target;
} View;

static const char *const tab_names[TAB_COUNT] = { "ÁLBUNS", "ARTISTAS", "MÚSICAS", "FILA" };
static const char *const tab_titles[TAB_COUNT] = { "Álbuns", "Artistas", "Músicas", "Fila de reprodução" };

enum { HOME_COUNT = 14 };
static const char *const home_names[HOME_COUNT] = { "Álbuns", "Artistas", "Músicas", "Fila", "Rádios", "Cover Flow",
	"Tocando agora", "Modo Cinema", "Modo Vinil", "Favoritas", "Playlists", "Xplayer Games", "Configurações", "MY ROOM 2000s" };

static struct {
	float w;
	float h;
	uint32_t frame;
	Screen screen;
	Screen back; // para onde B leva a partir de Reproduzindo agora
	Screen set_back; // para onde B leva a partir das Configurações
	int adm_stage, adm_pos, adm_sel, adm_dig[4]; // v46: painel ADM (0 = senha, 1 = menu)
	char adm_status[160];
	int mode_sel; // menu inicial: 0 normal, 1 modo 2000, 2 configurações
	Tab tab;
	View view[TAB_COUNT];
	View detail;
	uint32_t detail_album;
	int32_t filter; // artista cujos álbuns a aba Álbuns mostra, ou -1
	uint32_t *shown; // álbuns da aba Álbuns
	uint32_t shown_count;
	float pop; // 0 a 1: o realce da seleção cresce
	int32_t last_sel;
	PopupKind popup;
	uint32_t popup_arg;
	int32_t popup_sel;
	char toast[96];
	uint32_t toast_frames;
	// A fila de reprodução.
	uint32_t queue[QUEUE_MAX];
	uint32_t queue_len;
	int32_t queue_pos; // -1: nada tocando
	bool shuffle;
	int mode; // Reproduzindo agora: 0 normal, 1 vinil, 2 cinema
	int home;
	int fade;
	int sleep; // 0 desligado; 1 a 4: 15, 30, 60, 90 min
	uint32_t sleep_frames;
	int sync_ms;
	int32_t record;
	int eq[3];
	bool fading; // a troca em curso é com crossfade
	int repeat; // 0 não, 1 fila, 2 faixa
	int dim;
	bool show_wall;
	bool animate;
	bool vinyl_from_room; // o Modo Vinil foi aberto do quarto (B volta ao quarto)
	bool game_room; // o jogo de ritmo foi aberto pela guitarra do quarto (Back/Y guarda a guitarra)
	bool room_tv; // TV de tubo ligada dentro do quarto
	uint32_t frame_juke; // sorteio da Jukebox
	int setting;
	int list;
	View lists;
	View list_view;
	Screen list_from;
	int32_t saved[SET_COUNT];
	uint32_t save_in; // quadros até salvar; 0: nada pendente
	uint32_t flow;
	int32_t vsel; // disco escolhido na caixa do Modo Vinil
	float flow_pos;
	View flow_view;
	Screen detail_from; // para onde B leva do detalhe do álbum
	uint32_t idle; // quadros sem apertar nada
	uint32_t intro; // quadros da abertura
	View radio;
	int radio_cat; // 0 = todos os gêneros; k = radio_genres[k - 1]
	uint32_t radio_list[RADIO_MAX];
	uint32_t radio_n;
	const char *radio_genres[RADIO_GENRES];
	uint32_t radio_genre_n;
	char radio_search[24]; // texto da pesquisa (vazio: sem filtro)
	bool radio_kb; // teclado da pesquisa aberto
	int radio_kb_sel;
	bool radio_mode; // Modo Rádio (o aparelho de FM); falso: lista normal
	float radio_needle; // agulha do dial, 0 a 1
	float radio_chip_scroll;
	uint32_t radio_tune_wait; // quadros até conectar depois de sintonizar
} a;

// Copia até max_chars caracteres UTF-8 de text; se cortou, termina com "…".
static void read_settings(int32_t s[SET_COUNT])
{
	s[SET_SHUFFLE] = a.shuffle;
	s[SET_REPEAT] = a.repeat;
	s[SET_VOLUME] = (int32_t)player_volume();
	s[SET_WALL] = (int32_t)wall_number() - 1;
	s[SET_SHOW] = a.show_wall;
	s[SET_ANIMATE] = a.animate;
	s[SET_DIM] = a.dim;
	s[SET_MODE] = a.mode;
	s[SET_FADE] = a.fade;
	s[SET_SLEEP] = a.sleep;
	s[SET_SYNC] = a.sync_ms;
	s[SET_RECORD] = a.record;
	for (int b = 0; b < 3; b++)
		s[SET_BASS + b] = a.eq[b];
}

static int32_t limit(int32_t v, int32_t high)
{
	return v < 0 ? 0 : (v > high ? high : v);
}

// Os valores vêm também do arquivo: tudo é limitado aqui.
static void apply_settings(const int32_t s[SET_COUNT])
{
	a.shuffle = s[SET_SHUFFLE] != 0;
	a.repeat = limit(s[SET_REPEAT], 2);
	player_set_volume((uint32_t)limit(s[SET_VOLUME], 100));
	if (s[SET_WALL] >= 0 && wall_count())
		wall_step(limit(s[SET_WALL], (int32_t)wall_count() - 1) - ((int32_t)wall_number() - 1));
	a.show_wall = s[SET_SHOW] != 0;
	a.animate = s[SET_ANIMATE] != 0;
	a.dim = limit(s[SET_DIM], 2);
	a.mode = limit(s[SET_MODE], 2);
	a.fade = limit(s[SET_FADE], 4);
	if (a.sleep != limit(s[SET_SLEEP], 4)) {
		static const uint32_t minutes[5] = { 0, 15, 30, 60, 90 };
		a.sleep = limit(s[SET_SLEEP], 4);
		a.sleep_frames = minutes[a.sleep] * 60 * 60; // 60 quadros por segundo
	}
	a.sync_ms = s[SET_SYNC] < -200 ? -200 : (s[SET_SYNC] > 200 ? 200 : s[SET_SYNC]);
	game_set_offset(a.sync_ms);
	a.record = s[SET_RECORD] < 0 ? 0 : s[SET_RECORD];
	player_set_fade((uint32_t)a.fade);
	for (int b = 0; b < 3; b++) {
		a.eq[b] = s[SET_BASS + b] < -4 ? -4 : (s[SET_BASS + b] > 4 ? 4 : s[SET_BASS + b]);
		player_set_eq((uint32_t)b, a.eq[b]);
	}
}

static uint32_t popup_count(void)
{
	if (a.popup == P_ALBUM)
		return 4;
	if (a.popup == P_QUEUE)
		return 2;
	return a.screen == S_NOW ? 9 : 8; // no player há também "Ver fila"
}

static const char *popup_label(uint32_t i, char *out, size_t capacity)
{
	static const char *const album[] = { "Reproduzir álbum", "Reproduzir aleatoriamente", "Tocar a seguir",
		"Adicionar à fila" };
	static const char *const track[] = { "Tocar", "Tocar a seguir", "Adicionar à fila" };
	static const char *const queue[] = { "Remover da fila", "Limpar fila" };
	if (a.popup == P_ALBUM)
		return album[i];
	if (a.popup == P_QUEUE)
		return queue[i];
	if (i < 3)
		return track[i];
	if (i == 8)
		return "Ver fila";
	const bool in = store_mask[a.popup_arg] >> (i - 3) & 1;
	if (i == 3)
		return in ? "Tirar das favoritas" : "Favoritar";
	snprintf(out, capacity, "%s Playlist %u", in ? "Tirar da" : "Adicionar à", (unsigned)(i - 3));
	return out;
}

static void fit(char *out, size_t capacity, const char *text, uint32_t max_chars)
{
	uint32_t total = 0;
	for (const char *p = text; *p; p++)
		total += ((unsigned char)*p & 0xC0) != 0x80;
	const uint32_t keep = total > max_chars ? (max_chars > 0 ? max_chars - 1 : 0) : total;
	size_t o = 0;
	uint32_t chars = 0;
	for (const char *p = text; *p && chars < keep;) {
		size_t length = 1;
		while (((unsigned char)p[length] & 0xC0) == 0x80)
			length++;
		if (o + length + 4 > capacity)
			break;
		memcpy(out + o, p, length);
		o += length;
		p += length;
		chars++;
	}
	if (total > max_chars && o + 4 <= capacity) {
		memcpy(out + o, "\xE2\x80\xA6", 3);
		o += 3;
	}
	out[o] = '\0';
}

static void say(const char *text)
{
	snprintf(a.toast, sizeof a.toast, "%s", text);
	a.toast_frames = 120;
}

static void format_time(char *out, size_t capacity, uint32_t seconds)
{
	snprintf(out, capacity, "%u:%02u", (unsigned)(seconds / 60), (unsigned)(seconds % 60));
}

static float clampf(float v, float lo, float hi)
{
	return v < lo ? lo : (v > hi ? hi : v);
}

// Texto com espaço extra entre as letras (acabamento de marca). center: x é o centro.
static float spaced_width(const char *text, uint32_t scale, float gap)
{
	float n = 0;
	for (const char *p = text; *p; p++)
		n += ((unsigned char)*p & 0xC0) != 0x80;
	return n * (10.0f * (float)scale + gap) - gap;
}

static void spaced(float x, float y, uint32_t scale, uint32_t color, const char *text, float gap, bool center)
{
	if (center)
		x -= spaced_width(text, scale, gap) / 2;
	for (const char *p = text; *p;) {
		size_t length = 1;
		while (((unsigned char)p[length] & 0xC0) == 0x80)
			length++;
		char one[8];
		if (length > 7)
			length = 7;
		memcpy(one, p, length);
		one[length] = 0;
		if (*p != ' ')
			ui_text(x, y, scale, color, one);
		x += 10.0f * (float)scale + gap;
		p += length;
	}
}

// ---------------------------------------------------------------------------------------------------------------
// A fila

static int32_t current_track(void)
{
	return a.queue_pos >= 0 && (uint32_t)a.queue_pos < a.queue_len ? (int32_t)a.queue[a.queue_pos] : -1;
}

static void play_at(int32_t pos)
{
	a.queue_pos = pos;
	(a.fading ? player_start_fade : player_start)(a.queue[pos]);
}

static void play_list(const uint32_t *list, uint32_t count, uint32_t start)
{
	if (count == 0)
		return;
	if (count > QUEUE_MAX)
		count = QUEUE_MAX;
	memcpy(a.queue, list, count * sizeof *list);
	a.queue_len = count;
	play_at((int32_t)(start < count ? start : 0));
}

static void play_album(uint32_t album, bool shuffled)
{
	uint32_t list[QUEUE_MAX];
	const Album *const al = &albums[album];
	for (uint32_t i = 0; i < al->count && i < QUEUE_MAX; i++)
		list[i] = al->first + i;
	a.shuffle = shuffled;
	play_list(list, al->count, shuffled ? (uint32_t)rand() % al->count : 0);
}

static void queue_add(uint32_t track, bool next)
{
	if (a.queue_len >= QUEUE_MAX)
		return;
	uint32_t at = a.queue_len;
	if (next && a.queue_pos >= 0)
		at = (uint32_t)a.queue_pos + 1;
	memmove(&a.queue[at + 1], &a.queue[at], (a.queue_len - at) * sizeof a.queue[0]);
	a.queue[at] = track;
	a.queue_len++;
}

static void queue_remove(uint32_t pos)
{
	if (pos >= a.queue_len)
		return;
	memmove(&a.queue[pos], &a.queue[pos + 1], (a.queue_len - pos - 1) * sizeof a.queue[0]);
	a.queue_len--;
	if (a.queue_pos >= 0 && pos < (uint32_t)a.queue_pos)
		a.queue_pos--;
	else if ((int32_t)pos == a.queue_pos) {
		player_stop(); // tirou a que tocava
		a.queue_pos = -1;
	}
}

static void go_next(void)
{
	if (a.queue_pos < 0)
		return;
	if (a.shuffle && a.queue_len > 1) {
		uint32_t pick;
		do
			pick = (uint32_t)rand() % a.queue_len;
		while ((int32_t)pick == a.queue_pos);
		play_at((int32_t)pick);
	} else if ((uint32_t)a.queue_pos + 1 < a.queue_len) {
		play_at(a.queue_pos + 1);
	} else {
		player_stop();
		a.queue_pos = -1;
	}
}

static void go_prev(void)
{
	if (a.queue_pos < 0)
		return;
	// Passados 3 s, volta ao começo da mesma faixa; antes disso, à anterior.
	play_at(player_elapsed_s() < 3 && a.queue_pos > 0 ? a.queue_pos - 1 : a.queue_pos);
}

// ---------------------------------------------------------------------------------------------------------------
// Peças de desenho

// ---------------------------------------------------------------------------------------------------------------
// Estilo anos 2000: azul aqua, vidro com brilho, bolhas e reflexos. Só retângulos e quadriláteros (sem shader novo).

// Quanto a borda de um canto arredondado recua, d pixels abaixo do topo (raio r).
static float corner_inset(float r, float d)
{
	const float k = r - d;
	const float q = r * r - k * k;
	return r - sqrtf(q > 0.0f ? q : 0.0f);
}

// Retângulo de cantos arredondados com degradê vertical, feito de fatias de 2 px nos cantos.
static void round_rect(float x, float y, float w, float h, float r, uint32_t top, uint32_t bottom)
{
	if (r > h / 2)
		r = h / 2;
	if (r > w / 2)
		r = w / 2;
	const int n = (int)(r / 2);
	for (int i = 0; i < n; i++) {
		const float d = 2.0f * (float)i + 1.0f;
		const float inset = corner_inset(r, d);
		const float t = d / h;
		ui_rect(x + inset, y + 2.0f * (float)i, w - 2 * inset, 2, ui_mix(top, bottom, t));
		ui_rect(x + inset, y + h - 2.0f * (float)(i + 1), w - 2 * inset, 2, ui_mix(top, bottom, 1.0f - t));
	}
	const float edge = 2.0f * (float)n;
	if (h - 2 * edge > 0)
		ui_gradient(x, y + edge, w, h - 2 * edge, ui_mix(top, bottom, edge / h), ui_mix(top, bottom, 1.0f - edge / h));
}

// O brilho de vidro: uma faixa branca translúcida na metade de cima.
static void gloss(float x, float y, float w, float h, float r, float alpha_top, float alpha_bottom)
{
	const float gh = h * 0.5f;
	if (r > h / 2)
		r = h / 2;
	const int n = (int)(r / 2);
	int used = 0;
	for (int i = 0; i < n && 2.0f * (float)(i + 1) <= gh; i++, used++) {
		const float d = 2.0f * (float)i + 1.0f;
		const float inset = corner_inset(r, d) + 1.0f;
		const float al = alpha_top + (alpha_bottom - alpha_top) * (d / gh);
		ui_rect(x + inset, y + 1.0f + 2.0f * (float)i, w - 2 * inset, 2, ui_alpha(0xFFFFFFFF, (uint32_t)al));
	}
	const float edge = 2.0f * (float)used;
	if (gh - edge > 1.0f)
		ui_gradient(x + 1, y + 1.0f + edge, w - 2, gh - edge - 1.0f,
			ui_alpha(0xFFFFFFFF, (uint32_t)(alpha_top + (alpha_bottom - alpha_top) * (edge / gh))),
			ui_alpha(0xFFFFFFFF, (uint32_t)alpha_bottom));
}

// Botão/painel de vidro: borda clara, corpo em degradê e brilho em cima.
static void glass(float x, float y, float w, float h, float r, uint32_t top, uint32_t bottom, uint32_t rim)
{
	round_rect(x - 1, y - 1, w + 2, h + 2, r + 1, rim, ui_mix(rim, 0xFF000000, 0.55f));
	round_rect(x, y, w, h, r, top, bottom);
	gloss(x, y, w, h, r, 112.0f, 20.0f);
}

// Mancha de luz redonda (12 lados): a cor no centro com center_alpha, e na borda com edge_alpha.
static void orb(float cx, float cy, float radius, uint32_t color, uint32_t center_alpha, uint32_t edge_alpha)
{
	enum { SEG = 12 };
	float px[SEG + 1];
	float py[SEG + 1];
	for (int i = 0; i <= SEG; i++) {
		const float angle = (float)i * (6.2831853f / (float)SEG) - 3.14159265f;
		px[i] = cx + radius * cosf(angle);
		py[i] = cy + radius * sinf(angle);
	}
	const uint32_t c = ui_alpha(color, center_alpha);
	const uint32_t e = ui_alpha(color, edge_alpha);
	const uint32_t colors[4] = { c, e, e, e };
	for (int k = 0; k < SEG / 2; k++) {
		const float xy[8] = { cx, cy, px[2 * k], py[2 * k], px[2 * k + 1], py[2 * k + 1], px[2 * k + 2], py[2 * k + 2] };
		ui_quad4(NULL, xy, NULL, colors);
	}
}

// Texto com sombra suave.
static void shadow_text(float x, float y, uint32_t scale, uint32_t color, const char *text)
{
	ui_text(x + 2, y + 2, scale, 0xA00F0F0F, text);
	ui_text(x, y, scale, color, text);
}

// Botão redondo e brilhante (ícone dos menus): esfera de vidro com um reflexo no alto.
static void bead(float cx, float cy, float r, uint32_t color)
{
	glass(cx - r, cy - r, 2 * r, 2 * r, r, ui_mix(color, 0xFFFFFFFF, 0.45f), ui_mix(color, 0xFF000000, 0.35f), ui_mix(color, 0xFFFFFFFF, 0.7f));
	orb(cx - r * 0.25f, cy - r * 0.45f, r * 0.55f, 0xFFFFFFFF, 0x90, 0x00);
}

// Luzes e bolhas que flutuam devagar no fundo.
static void draw_decor(void)
{
	// Estilo iPod: só um brilho discreto no alto.
	ui_gradient(0, 0, a.w, a.h * 0.20f, 0x20FFFFFF, 0x00FFFFFF);
}

static void draw_background(uint32_t top)
{
	const XsdkTexture *const wall = a.show_wall ? wall_texture() : NULL;
	if (!wall) {
		const uint32_t mid = ui_mix(top, COLOR_BG, 0.55f);
		ui_gradient(0, 0, a.w, a.h * 0.55f, top, mid);
		ui_gradient(0, a.h * 0.55f, a.w, a.h * 0.45f + 1, mid, COLOR_BG);
		draw_decor();
		return;
	}
	ui_image(wall, 0, 0, a.w, a.h, 0xFFFFFFFF);
	ui_gradient(0, 0, a.w, a.h, ui_alpha(top, 0x58u + 0x30u * (uint32_t)a.dim), ui_alpha(COLOR_BG, 0xC8u + 0x18u * (uint32_t)a.dim));
	ui_gradient(0, 0, a.w, a.h * 0.18f, 0x28FFFFFF, 0x00FFFFFF);
}

static void draw_shadow(float x, float y, float w, float h)
{
	ui_rect(x - 6, y + 2, w + 12, h + 14, 0x20000000);
	ui_rect(x - 2, y + 4, w + 4, h + 8, 0x30000000);
	ui_rect(x + 3, y + 8, w - 2, h, 0x55000000);
}

static uint32_t placeholder_color(uint32_t album)
{
	static const uint32_t palette[] = { 0xFF383838, 0xFF373737, 0xFF484848, 0xFF55402F, 0xFF552F3F, 0xFF434343 };
	uint32_t h = 5381;
	for (const char *p = albums[album].name; *p; p++)
		h = h * 33 + (unsigned char)*p;
	return palette[h % (sizeof palette / sizeof palette[0])];
}

static void draw_cover(uint32_t album, float x, float y, float size)
{
	draw_shadow(x, y, size, size);
	const XsdkTexture *const texture = covers_get(album, a.frame);
	ui_rect(x - 1, y - 1, size + 2, size + 2, 0x30FFFFFF);
	if (texture) {
		ui_image(texture, x, y, size, size, 0xFFFFFFFF);
		gloss(x, y, size, size, 0, 54.0f, 4.0f); // brilho de caixa de CD
		return;
	}
	const uint32_t base = placeholder_color(album);
	ui_gradient(x, y, size, size, ui_mix(base, 0xFFFFFFFF, 0.12f), base);
	gloss(x, y, size, size, 0, 54.0f, 4.0f);
	const uint32_t scale = size >= 280 ? 8 : (size >= 120 ? 4 : 2);
	ui_text_center(x + size / 2, y + size / 2 - (float)(10 * scale), scale, 0x50FFFFFF, "\xE2\x99\xAA");
}

// O reflexo da capa no "vidro" embaixo dela (a capa espelhada que some).
static void draw_reflection(uint32_t album, float x, float y, float size, float height)
{
	const XsdkTexture *const texture = covers_get(album, a.frame);
	const float top = y + size + 4;
	const float k = height / size;
	if (texture) {
		const float xy[8] = { x, top, x + size, top, x + size, top + height, x, top + height };
		const float uv[8] = { 0, 1, 1, 1, 1, 1 - k, 0, 1 - k };
		const uint32_t colors[4] = { 0x58FFFFFF, 0x58FFFFFF, 0x00FFFFFF, 0x00FFFFFF };
		ui_quad4(texture, xy, uv, colors);
		return;
	}
	const uint32_t base = placeholder_color(album);
	ui_gradient(x, top, size, height, ui_alpha(base, 0x50), ui_alpha(base, 0x00));
}

static void draw_progress(float x, float y, float w, float fraction, uint32_t color)
{
	y -= 2;
	round_rect(x, y, w, 8, 4, 0x800F0F0F, 0x500F0F0F);
	const float fw = w * clampf(fraction, 0.0f, 1.0f);
	if (fw >= 8) {
		round_rect(x, y, fw, 8, 4, ui_mix(color, 0xFFFFFFFF, 0.6f), color);
		ui_rect(x + 4, y + 1, fw - 8, 2, 0x70FFFFFF);
	} else if (fw > 1) {
		ui_rect(x, y + 2, fw, 4, color);
	}
}

static float play_fraction(void)
{
	const uint32_t total = player_duration_s();
	return total > 0 ? (float)player_elapsed_s() / (float)total : 0.0f;
}

// O fundo do jogo: o wallpaper animado quase sem escurecer (o jogo põe um véu por cima do braço).
static void draw_game_background(void)
{
	const XsdkTexture *const wall = a.show_wall ? wall_texture() : NULL;
	if (wall)
		ui_image(wall, 0, 0, a.w, a.h, 0xFFFFFFFF);
	else
		ui_gradient(0, 0, a.w, a.h, COLOR_BG_TOP, COLOR_BG);
}

// Barra de título de vidro (sem abas): usada nas telas que não têm abas.
static void header_bar(const char *title)
{
	ui_gradient(0, 0, a.w, 48, 0xFFFAFAFA, 0xFFDCDCDE);
	ui_gradient(0, 48, a.w, 48, 0xFFC9C9CC, 0xFFA9A9AE);
	ui_rect(0, 96, a.w, 2, 0xFF55555A);
	ui_gradient(0, 98, a.w, 20, 0x60000000, 0x00000000);
	bead(MARGIN_X + 14, MARGIN_Y + 18, 14, COLOR_BLUE);
	ui_text(MARGIN_X + 40, MARGIN_Y + 5, 2, 0xA0FFFFFF, title);
	ui_text(MARGIN_X + 40, MARGIN_Y + 4, 2, 0xFF1C1C20, title);
}

static void draw_header(const char *title)
{
	header_bar(title);
	float x = a.w - MARGIN_X;
	for (int t = TAB_COUNT - 1; t >= 0; t--) {
		uint32_t w = 0;
		uint32_t h = 0;
		xsdk_text_measure(tab_names[t], 1, &w, &h);
		const float pill = (float)w + 36;
		x -= pill;
		if ((int)a.tab == t && a.screen == S_LIB) {
			glass(x, 30, pill, 36, 18, 0xFF3AAEF4, 0xFF0F62BE, 0xFFE4E4E4);
			shadow_text(x + 18, 38, 1, COLOR_WHITE, tab_names[t]);
		} else {
			round_rect(x, 30, pill, 36, 18, 0x30000000, 0x18000000);
			ui_text(x + 18, 38, 1, 0xFF28282C, tab_names[t]);
		}
		x -= 8;
	}
}

static void draw_hints(const char *text)
{
	ui_gradient(0, a.h - 64, a.w, 64, 0x000F0F0F, 0xC80F0F0F);
	ui_text_center(a.w / 2 + 1, a.h - MARGIN_Y - 19, 1, 0xC00F0F0F, text);
	ui_text_center(a.w / 2, a.h - MARGIN_Y - 20, 1, 0xFFD1D1D1, text);
}

static void draw_mini_radio(float x, float w)
{
	const Station *const s = radio_get((uint32_t)player_radio());
	const uint32_t st = player_radio_state();
	char line[96];
	ui_rect(x + 8, MINI_Y + 8, 48, 48, COLOR_GRAY);
	ui_text_center(x + 32, MINI_Y + 16, 2, COLOR_BLUE, "\xE2\x99\xAA");
	fit(line, sizeof line, s ? s->name : "Rádio", 44);
	ui_text(x + 72, MINI_Y + 10, 1, COLOR_WHITE, line);
	snprintf(line, sizeof line, "%s%s%s", s ? s->genre : "", s && s->city[0] ? "  ·  " : "", s ? s->city : "");
	ui_text(x + 72, MINI_Y + 32, 1, COLOR_SECOND, line);
	const char *const label = st == 2 ? (player_paused() ? "PAUSADA" : "AO VIVO") : (st == 1 ? "CONECTANDO" : "SEM SINAL");
	spaced(x + w - 24 - spaced_width(label, 1, 4), MINI_Y + 22, 1, st == 2 ? COLOR_BLUE : COLOR_SECOND, label, 4, false);
}

static void draw_mini_player(void)
{
	const float x = MARGIN_X;
	const float w = a.w - 2 * MARGIN_X;
	ui_gradient(0, MINI_Y - 60, a.w, 60, ui_alpha(COLOR_BG, 0), COLOR_BG);
	ui_gradient(0, MINI_Y - 2, a.w, a.h - MINI_Y + 2, 0xE0161616, 0xF8161616);
	glass(x, MINI_Y, w, MINI_H, 14, 0xFF1F66B8, 0xFF262626, 0xFF7CC8FF);
	const int32_t cur = current_track();
	if (player_radio() >= 0) {
		draw_mini_radio(x, w);
		return;
	}
	if (cur < 0) {
		ui_text(x + 20, MINI_Y + 22, 1, COLOR_SECOND, "Nada tocando. Escolha um álbum ou uma música e aperte A.");
		return;
	}
	const Track *const t = &tracks[cur];
	char line[160];
	ui_rect(x + 8, MINI_Y + 8, 48, 48, COLOR_GRAY);
	const XsdkTexture *const texture = covers_get(t->album_index, a.frame);
	if (texture)
		ui_image(texture, x + 8, MINI_Y + 8, 48, 48, 0xFFFFFFFF);
	else
		ui_text_center(x + 32, MINI_Y + 16, 2, 0x60FFFFFF, "\xE2\x99\xAA");
	fit(line, sizeof line, t->title, 44);
	ui_text(x + 72, MINI_Y + 10, 1, COLOR_WHITE, line);
	fit(line, sizeof line, t->artist, 44);
	ui_text(x + 72, MINI_Y + 32, 1, COLOR_SECOND, line);
	char elapsed[16];
	char total[16];
	format_time(elapsed, sizeof elapsed, player_elapsed_s());
	format_time(total, sizeof total, player_duration_s());
	snprintf(line, sizeof line, "%s / ~%s", elapsed, total);
	ui_text(x + w - 150, MINI_Y + 22, 1, COLOR_SECOND, line);
	ui_text(x + w - 250, MINI_Y + 22, 1, player_paused() ? COLOR_SECOND : COLOR_LBLUE,
		player_paused() ? "\xE2\x80\x96" : "\xE2\x96\xB6");
	draw_progress(x + 90, MINI_Y + MINI_H - 9, w - 180, play_fraction(), COLOR_BLUE);
}

static void draw_toast(void)
{
	if (a.toast_frames == 0)
		return;
	a.toast_frames--;
	uint32_t w = 0;
	uint32_t h = 0;
	xsdk_text_measure(a.toast, 1, &w, &h);
	const float fade = a.toast_frames < 20 ? (float)a.toast_frames / 20.0f : 1.0f;
	const uint32_t alpha = (uint32_t)(fade * 255.0f);
	const float x = (a.w - (float)w) / 2 - 20;
	if (fade >= 1.0f)
		glass(x, 534, (float)w + 40, 36, 18, 0xFF2F96E8, 0xFF424242, 0xFFE4E4E4);
	else
		round_rect(x, 534, (float)w + 40, 36, 18, ui_alpha(0xFF0F62BE, alpha), ui_alpha(0xFF343434, alpha));
	ui_text(x + 20, 542, 1, ui_alpha(COLOR_WHITE, alpha), a.toast);
}

// ---------------------------------------------------------------------------------------------------------------
// Telas

// Lista com a seleção sempre no meio da janela: o que desce é a lista, não a seleção.
static void follow_center(View *v, float row_h, float view_h, uint32_t count)
{
	const float max = (float)count * row_h - view_h;
	v->target = clampf((float)v->sel * row_h + row_h / 2 - view_h / 2, 0, max > 0 ? max : 0);
	v->scroll += (v->target - v->scroll) * 0.25f;
}

// A grade rola o mínimo para a linha selecionada ficar INTEIRA dentro da janela visível (capa + nome + artista),
// que termina onde o mini player começa a escurecer. Antes a janela ia até 580 e a linha selecionada ficava
// por baixo do mini player: parecia que a câmera descia e o álbum sumia.
static void follow_grid(View *v, uint32_t count)
{
	const float view_h = (float)(GRID_VIEW_BOTTOM - CONTENT_TOP);
	const uint32_t rows = (count + GRID_COLS - 1) / GRID_COLS;
	float max = (float)rows * GRID_STRIDE + GRID_PAD - view_h;
	if (max < 0)
		max = 0;
	const float row = (float)((uint32_t)v->sel / GRID_COLS);
	const float top = row * GRID_STRIDE;
	const float bottom = top + GRID_STRIDE + GRID_PAD;
	if (top - GRID_PAD < v->target)
		v->target = top - GRID_PAD;
	else if (bottom > v->target + view_h)
		v->target = bottom - view_h;
	v->target = clampf(v->target, 0, max);
	const float diff = v->target - v->scroll;
	v->scroll = (diff > -0.5f && diff < 0.5f) ? v->target : v->scroll + diff * 0.3f;
}

static void draw_scrollbar(float top, float bottom, float scroll, float content_h)
{
	const float view_h = bottom - top;
	if (content_h <= view_h + 1)
		return;
	const float x = (float)a.w - 24;
	ui_rect(x, top, 3, view_h, 0x18FFFFFF);
	float h = view_h * view_h / content_h;
	if (h < 24)
		h = 24;
	const float room = view_h - h;
	const float max = content_h - view_h;
	const float y = top + (max > 0 ? clampf(scroll / max, 0, 1) * room : 0);
	ui_rect(x, y, 3, h, ui_alpha(COLOR_BLUE, 0xC0));
}

static void draw_grid(View *v)
{
	follow_grid(v, a.shown_count);
	const float start_x = (a.w - (GRID_COLS * COVER_CELL + (GRID_COLS - 1) * GRID_GAP)) / 2;
	for (int pass = 0; pass < 2; pass++) {
		for (uint32_t i = 0; i < a.shown_count; i++) {
			const bool selected = (int32_t)i == v->sel;
			if (selected != (pass == 1))
				continue;
			const uint32_t col = i % GRID_COLS;
			const uint32_t row = i / GRID_COLS;
			const float cx = start_x + (float)col * (COVER_CELL + GRID_GAP);
			const float cy = CONTENT_TOP + GRID_PAD + (float)row * GRID_STRIDE - v->scroll;
			if (cy > GRID_VIEW_BOTTOM || cy + GRID_STRIDE < CONTENT_TOP)
				continue;
			const Album *const al = &albums[a.shown[i]];
			float size = COVER_CELL;
			float x = cx;
			float y = cy;
			if (selected) {
				const float grow = 16.0f * a.pop;
				size += grow;
				x -= grow / 2;
				y -= grow / 2;
				orb(x + size / 2, y + size / 2, size * 0.95f, COLOR_LBLUE, 0x48, 0x00);
				glass(x - 6, y - 6, size + 12, size + 12, 10, 0xFFE9E9E9, COLOR_BLUE, 0xFFFFFFFF);
			}
			draw_cover(a.shown[i], x, y, size);
			char line[96];
			fit(line, sizeof line, al->name, COVER_CELL / 10);
			ui_text(cx, cy + COVER_CELL + 14, 1, selected ? COLOR_WHITE : COLOR_SECOND, line);
			fit(line, sizeof line, al->artist, COVER_CELL / 10);
			ui_text(cx, cy + COVER_CELL + 36, 1, 0xFFADADAD, line);
		}
	}
	draw_scrollbar(CONTENT_TOP, GRID_VIEW_BOTTOM, v->scroll,
		(float)((a.shown_count + GRID_COLS - 1) / GRID_COLS) * GRID_STRIDE + GRID_PAD);
}

// Uma linha de lista: discreta; a selecionada vira uma cápsula de vidro aqua.
static void draw_row_bg(float x, float y, float w, float h, bool selected)
{
	if (selected)
		glass(x + 2, y, w - 4, h, 12, 0xF03AAEF4, 0xF00F62BE, 0xFFE4E4E4);
	else
		ui_rect(x + 60, y + h - 1, w - 60, 1, 0x28FFFFFF);
}

// Miniatura da capa de uma faixa (sem sombra: são muitas por tela).
static void draw_thumb(uint32_t album, float x, float y, float size)
{
	const XsdkTexture *const texture = covers_get(album, a.frame);
	if (texture) {
		ui_image(texture, x, y, size, size, 0xFFFFFFFF);
		return;
	}
	const uint32_t base = placeholder_color(album);
	ui_gradient(x, y, size, size, ui_mix(base, 0xFFFFFFFF, 0.1f), base);
	ui_text_center(x + size / 2, y + size / 2 - 10, 1, 0x60FFFFFF, "\xE2\x99\xAA");
}

static void draw_artists(View *v)
{
	follow_center(v, ROW_H, CONTENT_BOTTOM - CONTENT_TOP - 8, artist_count);
	for (uint32_t i = 0; i < artist_count; i++) {
		const float y = CONTENT_TOP + 8 + (float)i * ROW_H - v->scroll;
		if (y > CONTENT_BOTTOM || y + ROW_H < CONTENT_TOP)
			continue;
		const bool selected = (int32_t)i == v->sel;
		draw_row_bg(MARGIN_X, y, a.w - 2 * MARGIN_X, ROW_H - 4, selected);
		char line[96];
		fit(line, sizeof line, artists[i].name, 40);
		ui_text(MARGIN_X + 24, y + 15, 1, selected ? COLOR_WHITE : COLOR_SECOND, line);
		snprintf(line, sizeof line, "%u %s · %u %s", (unsigned)artists[i].album_count,
			artists[i].album_count == 1 ? "álbum" : "álbuns", (unsigned)artists[i].track_count,
			artists[i].track_count == 1 ? "música" : "músicas");
		ui_text(a.w - MARGIN_X - 300, y + 15, 1, selected ? COLOR_SECOND : 0xFFADADAD, line);
	}
}

// Linhas de faixas: list[i] são índices de tracks[]; marca a que toca.
static void draw_track_rows(View *v, const uint32_t *list, uint32_t count, float x, float y0, float w, float row_h,
	float view_h, bool numbers, bool show_album)
{
	follow_center(v, row_h, view_h, count);
	const int32_t playing = current_track();
	const float thumb = row_h - 12;
	const float text_x = x + (numbers ? 56 : 24 + thumb);
	const uint32_t chars = (uint32_t)((w - (text_x - x) - 90) / 10);
	for (uint32_t i = 0; i < count; i++) {
		const float y = y0 + (float)i * row_h - v->scroll;
		if (y > y0 + view_h || y + row_h < y0)
			continue;
		const Track *const t = &tracks[list ? list[i] : i];
		const bool selected = (int32_t)i == v->sel;
		const bool is_playing = playing >= 0 && (int32_t)(list ? list[i] : i) == playing;
		draw_row_bg(x, y, w, row_h - 4, selected);
		const uint32_t ink = selected ? COLOR_WHITE : (is_playing ? COLOR_LBLUE : 0xFFCCCCCC);
		char line[160];
		char shown[160];
		if (numbers) {
			snprintf(line, sizeof line, "%02u", (unsigned)t->number);
			ui_text(x + 18, y + (row_h - 4) / 2 - 10, 1, is_playing ? COLOR_LBLUE : 0xFFADADAD, t->number ? line : "");
		} else {
			draw_thumb(t->album_index, x + 14, y + 4, thumb - 4);
		}
		fit(line, sizeof line, t->title, chars);
		ui_text(text_x, y + 6, 1, ink, line);
		if (show_album)
			snprintf(shown, sizeof shown, "%s  ·  %s", t->artist, t->album);
		else
			snprintf(shown, sizeof shown, "%s", t->artist);
		fit(line, sizeof line, shown, chars);
		ui_text(text_x, y + 28, 1, selected ? COLOR_SECOND : 0xFFADADAD, line);
		if (is_playing)
			ui_text(x + w - 40, y + (row_h - 4) / 2 - 10, 1, COLOR_BLUE, "\xE2\x96\xB6");
		// Esmaece nas pontas da janela, para a lista não cortar seca.
		const float edge = fminf(y - y0 + row_h, y0 + view_h - y) / row_h;
		if (edge < 1.0f)
			ui_rect(x, y, w, row_h - 4, ui_alpha(COLOR_BG, (uint32_t)((1.0f - clampf(edge, 0.0f, 1.0f)) * 150.0f)));
	}
}

static uint32_t *album_tracks(uint32_t album)
{
	static uint32_t list[QUEUE_MAX];
	for (uint32_t i = 0; i < albums[album].count && i < QUEUE_MAX; i++)
		list[i] = albums[album].first + i;
	return list;
}

static void draw_queue(View *v)
{
	if (a.queue_len == 0) {
		ui_text_center(a.w / 2, 280, 2, COLOR_SECOND, "A fila está vazia");
		ui_text_center(a.w / 2, 330, 1, 0xFFADADAD, "Use Start em um álbum ou música para adicionar.");
		return;
	}
	draw_track_rows(v, a.queue, a.queue_len, MARGIN_X, CONTENT_TOP + 8, a.w - 2 * MARGIN_X, ROW_H,
		CONTENT_BOTTOM - CONTENT_TOP - 8, false, true);
}

static void draw_library(void)
{
	draw_background(COLOR_BG_TOP);
	View *const v = &a.view[a.tab];
	if (track_count == 0) {
		ui_text_center(a.w / 2, 260, 3, COLOR_WHITE, "Sua biblioteca está vazia");
		ui_text_center(a.w / 2, 340, 1, COLOR_SECOND,
			"Copie MP3 por FTP para Hdd1/Music, ou para uma pasta Music em um pen drive.");
	} else if (a.tab == T_ALBUMS) {
		draw_grid(v);
	} else if (a.tab == T_ARTISTS) {
		draw_artists(v);
	} else if (a.tab == T_SONGS) {
		draw_track_rows(v, song_order, track_count, MARGIN_X, CONTENT_TOP + 8, a.w - 2 * MARGIN_X, ROW_H,
			CONTENT_BOTTOM - CONTENT_TOP - 8, false, true);
	} else {
		draw_queue(v);
	}
	draw_header(a.filter >= 0 ? artists[a.filter].name : tab_titles[a.tab]);
	draw_mini_player();
	draw_hints(a.tab == T_ALBUMS ? "A abrir   Start opções   Y trocar aba   Back player   LB/RB faixa   LT/RT volume"
					: "A tocar   Start opções   Y trocar aba   B voltar   Back player   LB/RB faixa   LT/RT volume");
}

static void draw_album_detail(void)
{
	const Album *const al = &albums[a.detail_album];
	draw_background(ui_mix(COLOR_BG_TOP, al->accent, 0.25f));
	draw_cover(a.detail_album, 100, 140, 300);
	char line[160];
	fit(line, sizeof line, al->name, 36);
	ui_text(470, 48, 2, COLOR_WHITE, line);
	fit(line, sizeof line, al->artist, 60);
	ui_text(470, 98, 1, COLOR_LBLUE, line);
	if (al->year)
		snprintf(line, sizeof line, "%u · %u %s", (unsigned)al->year, (unsigned)al->count, al->count == 1 ? "faixa" : "faixas");
	else
		snprintf(line, sizeof line, "%u %s", (unsigned)al->count, al->count == 1 ? "faixa" : "faixas");
	ui_text(470, 124, 1, COLOR_SECOND, line);
	draw_track_rows(&a.detail, album_tracks(a.detail_album), al->count, 470, 170, a.w - MARGIN_X - 470, DETAIL_ROW_H,
		CONTENT_BOTTOM - 170, true, false);
	draw_mini_player();
	draw_hints("A tocar   Start opções   B voltar   Back player   LB/RB faixa   LT/RT volume");
}

static void draw_now_playing(void)
{
	const int32_t cur = current_track();
	if (cur < 0) {
		draw_background(COLOR_BG_TOP);
		ui_text_center(a.w / 2, 300, 3, COLOR_SECOND, "Nada tocando");
		draw_hints("B voltar");
		return;
	}
	const Track *const t = &tracks[cur];
	const Album *const al = &albums[t->album_index];
	draw_background(ui_mix(COLOR_BG, al->accent, 0.42f));
	ui_gradient(0, a.h * 0.55f, a.w, a.h * 0.45f, ui_alpha(COLOR_BG, 0), COLOR_BG);
	draw_cover(t->album_index, 130, 130, 340);
	draw_reflection(t->album_index, 130, 130, 340, 90);
	const float x = 540;
	const float w = a.w - MARGIN_X - x;
	char line[160];
	ui_text(x, 140, 1, COLOR_LBLUE, "REPRODUZINDO AGORA");
	const uint32_t scale = strlen(t->title) <= 22 ? 3 : 2;
	fit(line, sizeof line, t->title, (uint32_t)w / (10 * scale));
	shadow_text(x, 176, scale, COLOR_WHITE, line);
	const float below = 176 + (float)(20 * scale) + 16;
	fit(line, sizeof line, t->artist, (uint32_t)w / 20);
	ui_text(x, below, 2, ui_mix(COLOR_WHITE, COLOR_SECOND, 0.4f), line);
	if (t->year)
		snprintf(line, sizeof line, "%s · %u", t->album, (unsigned)t->year);
	else
		snprintf(line, sizeof line, "%s", t->album);
	char shown[160];
	fit(shown, sizeof shown, line, (uint32_t)w / 10);
	ui_text(x, below + 50, 1, COLOR_SECOND, shown);

	draw_progress(x, 400, w, play_fraction(), COLOR_LBLUE);
	char elapsed[16];
	char total[16];
	format_time(elapsed, sizeof elapsed, player_elapsed_s());
	snprintf(total, sizeof total, "~");
	format_time(total + 1, sizeof total - 1, player_duration_s());
	ui_text(x, 414, 1, COLOR_SECOND, elapsed);
	ui_text(x + w - (float)(strlen(total) * 10), 414, 1, COLOR_SECOND, total);

	lyrics_load(t->path);
	if (lyrics_count()) {
		const int now = lyrics_at((double)player_position() / 48000.0);
		for (int d = -1; d <= 2; d++) {
			const bool main = d == 0;
			const char *const text = lyrics_line(now + d);
			const uint32_t size = main && strlen(text) <= (size_t)w / 20 ? 2 : 1;
			fit(line, sizeof line, text, (uint32_t)w / (10 * size));
			ui_text(x, main ? 486.0f : (d < 0 ? 454.0f : 504.0f + (float)d * 30.0f), size, main ? COLOR_WHITE : COLOR_SECOND, line);
		}
	} else {
		const float mid = x + w / 2;
		glass(mid - 48, 462, 96, 64, 32, ui_mix(al->accent, 0xFFFFFFFF, 0.45f), ui_mix(al->accent, 0xFF000000, 0.35f), 0xFFEEEEEE);
		ui_text_center(mid, 472, 3, COLOR_WHITE, player_paused() ? "\xE2\x96\xB6" : "\xE2\x80\x96");
		ui_text_center(mid - 140, 472, 3, COLOR_SECOND, "\xE2\x97\x80\xE2\x97\x80");
		ui_text_center(mid + 140, 472, 3, COLOR_SECOND, "\xE2\x96\xB6\xE2\x96\xB6");

		const uint32_t volume = player_volume();
		snprintf(line, sizeof line, "Volume %u%%     Aleatório: %s     Fila: %u/%u", (unsigned)volume, a.shuffle ? "sim" : "não",
			(unsigned)(a.queue_pos + 1), (unsigned)a.queue_len);
		ui_text(x, 556, 1, COLOR_SECOND, line);
	}
	draw_hints("A tocar/pausar   LB/RB faixa   Y modo   Start opções   LT/RT vol.   B voltar");
}

static void sleeve_of(VinylSleeve *out, int32_t album)
{
	out->valid = album >= 0 && album < (int32_t)album_count;
	out->cover = out->valid ? covers_get((uint32_t)album, a.frame) : NULL;
	out->fallback = out->valid ? placeholder_color((uint32_t)album) : 0xFF383838;
	out->accent = out->valid ? albums[album].accent : 0xFF383838;
}

// Dados de um álbum para a estante do quarto.
static void room_album(uint32_t index, RoomAlbum *out)
{
	if (index >= album_count)
		return;
	out->cover = covers_get(index, a.frame);
	out->name = albums[index].name;
	out->artist = albums[index].artist;
	out->color = out->cover ? albums[index].accent : placeholder_color(index);
}

static void draw_vinyl(void)
{
	const int32_t cur = current_track();
	const float ph = vinyl_phase();
	if (a.vsel >= (int32_t)album_count)
		a.vsel = (int32_t)album_count - 1;
	if (a.vsel < 0)
		a.vsel = 0;
	VinylSleeve win[VINYL_WINDOW];
	for (int k = 0; k < VINYL_WINDOW; k++)
		sleeve_of(&win[k], a.vsel - VINYL_HALF + k);
	VinylSleeve disc;
	const bool on_platter = ph >= 1.0f && cur >= 0;
	sleeve_of(&disc, on_platter ? (int32_t)tracks[cur].album_index : a.vsel);
	draw_background(ui_mix(COLOR_BG, disc.accent, 0.28f));
	vinyl_draw(win, a.vsel, &disc, play_fraction());
	char line[160];
	if (ph <= 0.0f) {
		// Caixa de discos: nome do álbum escolhido na frente de vidro.
		header_bar("Modo Vinil");
		const Album *const al = &albums[a.vsel];
		fit(line, sizeof line, al->name, 44);
		shadow_text(a.w / 2 - (float)strlen(line) * 10, 498, 2, COLOR_WHITE, line);
		fit(line, sizeof line, al->artist, 70);
		ui_text_center(a.w / 2, 548, 1, COLOR_SECOND, line);
		snprintf(line, sizeof line, "%d / %u", (int)a.vsel + 1, (unsigned)album_count);
		ui_text_center(a.w / 2, 580, 1, COLOR_LBLUE, line);
		draw_hints("Esquerda/Direita escolher   A pegar o disco   Y modo   B voltar");
		return;
	}
	if (!on_platter) {
		ui_text_center(a.w / 2, a.h - 70, 1, COLOR_LBLUE, ph < 1.0f ? "Colocando o disco..." : "");
		return;
	}
	const Track *const t = &tracks[cur];
	const Album *const al = &albums[t->album_index];
	const float x = 856;
	glass(836, 100, 380, 400, 22, 0xB0444444, 0xB01B1B1B, 0xFFE0E0E0);
	spaced(x, 126, 1, COLOR_LBLUE, "MODO VINIL", 8, false);
	fit(line, sizeof line, t->title, 16);
	shadow_text(x, 170, 2, COLOR_WHITE, line);
	fit(line, sizeof line, t->artist, 32);
	ui_text(x, 224, 1, COLOR_WHITE, line);
	fit(line, sizeof line, al->name, 32);
	ui_text(x, 254, 1, COLOR_SECOND, line);
	if (t->year) {
		snprintf(line, sizeof line, "%u", (unsigned)t->year);
		ui_text(x, 284, 1, COLOR_SECOND, line);
	}
	ui_text(x, 346, 2, COLOR_LBLUE, vinyl_state());
	draw_progress(x, 420, 330, play_fraction(), COLOR_WHITE);
	char elapsed[16];
	char total[16];
	format_time(elapsed, sizeof elapsed, player_elapsed_s());
	format_time(total, sizeof total, player_duration_s());
	snprintf(line, sizeof line, "%s / ~%s", elapsed, total);
	ui_text(x, 440, 1, COLOR_SECOND, line);
	draw_hints("A tocar/pausar   Cima trocar de disco   LB/RB faixa   Start opções   Y cinema   B normal");
}

static void draw_home(void)
{
	draw_background(COLOR_BG_TOP);
	draw_mini_player();
	// A marca: uma pílula de vidro.
	glass(MARGIN_X, 20, 214, 52, 26, 0xFF3AAEF4, 0xFF0F62BE, 0xFFE4E4E4);
	spaced(MARGIN_X + 107, 33, 1, 0xA00F0F0F, "XPLAYER", 10, true);
	spaced(MARGIN_X + 107, 32, 1, COLOR_WHITE, "XPLAYER", 10, true);
	// O menu: um painel de vidro escuro com a opção atual em cápsula aqua.
	round_rect(MARGIN_X - 1, 89, 332, 504, 21, 0x90E0E0E0, 0x30E0E0E0);
	round_rect(MARGIN_X, 90, 330, 502, 20, 0xCC444444, 0xCC1B1B1B);
	gloss(MARGIN_X, 90, 330, 502, 20, 44.0f, 6.0f);
	static const uint32_t icon_color[] = { 0xFF3AAEF4, 0xFFB46CF0, 0xFF4CD08A, 0xFFF0A83A, 0xFFE8584E, 0xFF3AD0D8, 0xFF7C9CF8,
		0xFFF06CB4, 0xFF9AD83A, 0xFFF0D23A, 0xFF58A0F0, 0xFFE8803A, 0xFFB7B7B7 };
	for (int i = 0; i < HOME_COUNT; i++) {
		const float y = 104 + (float)i * 32;
		const bool selected = i == a.home;
		if (selected) {
			glass(MARGIN_X + 12, y, 306, 30, 15, 0xFF3AAEF4, 0xFF0F62BE, 0xFFE4E4E4);
			shadow_text(MARGIN_X + 48, y + 5, 1, COLOR_WHITE, home_names[i]);
		} else {
			ui_text(MARGIN_X + 48, y + 5, 1, 0xFFC0C0C0, home_names[i]);
		}
		bead(MARGIN_X + 28, y + 15, selected ? 8.0f : 7.0f, icon_color[i % (int)(sizeof icon_color / sizeof icon_color[0])]);
	}
	// Direita: o que toca agora, ou a coleção.
	const int32_t cur = current_track();
	char line[96];
	if (player_radio() >= 0) {
		const Station *const s = radio_get((uint32_t)player_radio());
		spaced(900, 250, 1, COLOR_BLUE, player_radio_state() == 2 ? "AO VIVO" : "RÁDIO", 8, true);
		fit(line, sizeof line, s ? s->name : "", 28);
		ui_text_center(900, 290, 2, COLOR_WHITE, line);
		ui_text_center(900, 346, 1, COLOR_SECOND, s ? s->genre : "");
	} else if (cur >= 0) {
		glass(758, 108, 284, 284, 14, 0x60FFFFFF, 0x20E0E0E0, 0xFFE0E0E0);
		draw_cover(tracks[cur].album_index, 770, 120, 260);
		draw_reflection(tracks[cur].album_index, 770, 120, 260, 64);
		spaced(900, 410, 1, COLOR_LBLUE, "TOCANDO AGORA", 8, true);
		fit(line, sizeof line, tracks[cur].title, 26);
		shadow_text(900 - (float)strlen(line) * 10, 440, 2, COLOR_WHITE, line);
		fit(line, sizeof line, tracks[cur].artist, 40);
		ui_text_center(900, 492, 1, COLOR_SECOND, line);
	} else {
		snprintf(line, sizeof line, "%u músicas  ·  %u álbuns", (unsigned)track_count, (unsigned)album_count);
		spaced(900, 270, 1, COLOR_BLUE, track_count ? "SUA COLEÇÃO" : "BIBLIOTECA VAZIA", 8, true);
		ui_text_center(900, 310, 1, COLOR_SECOND, line);
	}
	snprintf(line, sizeof line, "Wallpaper %u/%u", (unsigned)wall_number(), (unsigned)wall_count());
	ui_text(a.w - MARGIN_X - 160, MARGIN_Y + 6, 1, 0xFFADADAD, line);
	draw_hints("A abrir   Esquerda/Direita wallpaper   Back player (segurar sai)");
}

// Uma capa inclinada, em tiras com perspectiva; hl e hr são as alturas das bordas. Com o reflexo embaixo.
static void flow_cover(uint32_t album, float x, float w, float hl, float hr, float base)
{
	const XsdkTexture *const tex = covers_get(album, a.frame);
	const uint32_t c = tex ? 0xFFFFFFFF : placeholder_color(album);
	for (int pass = 0; pass < 2; pass++) {
		for (int i = 0; i < 8; i++) {
			const float s0 = (float)i / 8, s1 = (float)(i + 1) / 8;
			const float u0 = s0 * hr / ((1 - s0) * hl + s0 * hr), u1 = s1 * hr / ((1 - s1) * hl + s1 * hr);
			const float h0 = hl + (hr - hl) * s0, h1 = hl + (hr - hl) * s1;
			const float mid = base - 140;
			const float t0 = mid - h0 / 2, t1 = mid - h1 / 2, b0 = mid + h0 / 2, b1 = mid + h1 / 2;
			const float x0 = x + w * s0, x1 = x + w * s1;
			if (!pass) {
				const float xy[8] = { x0, t0, x1, t1, x1, b1, x0, b0 };
				const float uv[8] = { u0, 0, u1, 0, u1, 1, u0, 1 };
				const uint32_t k[4] = { c, c, c, c };
				ui_quad4(tex, xy, uv, k);
			} else {
				const float xy[8] = { x0, b0 + 3, x1, b1 + 3, x1, b1 + 3 + h1 * 0.3f, x0, b0 + 3 + h0 * 0.3f };
				const float uv[8] = { u0, 1, u1, 1, u1, 0.7f, u0, 0.7f };
				const uint32_t k[4] = { ui_alpha(c, 0x60), ui_alpha(c, 0x60), ui_alpha(c, 0), ui_alpha(c, 0) };
				ui_quad4(tex, xy, uv, k);
			}
		}
	}
}

static void draw_flow(void)
{
	draw_background(album_count ? ui_mix(COLOR_BG, albums[a.flow].accent, 0.35f) : COLOR_BG_TOP);
	draw_mini_player();
	header_bar("Cover Flow");
	if (!album_count) {
		ui_text_center(a.w / 2, 300, 2, COLOR_SECOND, "Biblioteca vazia");
		draw_hints("B voltar");
		return;
	}
	a.flow_pos += ((float)a.flow - a.flow_pos) * 0.18f;
	// De fora para o centro, para a capa central ficar por cima.
	for (int ring = 5; ring >= 0; ring--) {
		for (int side = -1; side <= 1; side += 2) {
			const int32_t i = (int32_t)(a.flow_pos + 0.5f) + side * ring;
			if ((ring == 0 && side > 0) || i < 0 || i >= (int32_t)album_count)
				continue;
			const float d = (float)i - a.flow_pos;
			const float t = clampf(d < 0 ? -d : d, 0, 1);
			const float sign = d < 0 ? -1.0f : 1.0f;
			const float far_part = clampf((d < 0 ? -d : d) - 1, 0, 5);
			const float h = 300 - 90 * t, w = h * (1 - 0.4f * t);
			const float cx = a.w / 2 + sign * (t * 230 + far_part * 92);
			// A borda voltada ao centro fica mais longe, portanto menor.
			flow_cover((uint32_t)i, cx - w / 2, w, d > 0 ? h * (1 - 0.22f * t) : h, d < 0 ? h * (1 - 0.22f * t) : h, 440);
		}
	}
	glass(a.w / 2 - 400, 502, 800, 78, 22, 0xB0444444, 0xB01B1B1B, 0xFFE0E0E0);
	char line[128];
	fit(line, sizeof line, albums[a.flow].name, 50);
	shadow_text(a.w / 2 - (float)strlen(line) * 10, 512, 2, COLOR_WHITE, line);
	fit(line, sizeof line, albums[a.flow].artist, 80);
	ui_text_center(a.w / 2, 552, 1, COLOR_SECOND, line);
	draw_hints("Esquerda/Direita navegar   A abrir   Start opções   B voltar");
}

// Modo Cinema: 0 completo (capa + texto + barras), 1 só uma pílula pequena, 2 limpo (só o wallpaper).
static int cine_level;
static float cine_full = 1.0f;
static float cine_mini;
static uint32_t cine_wall_seen, cine_wall_toast, cine_track_seen = UINT32_MAX, cine_peek;

static void draw_cinema(void)
{
	const int32_t cur = current_track();
	const Track *const t = &tracks[cur];
	const XsdkTexture *const wall = a.show_wall ? wall_texture() : NULL;
	if (wall)
		ui_image(wall, 0, 0, a.w, a.h, 0xFFFFFFFF);
	else
		draw_background(ui_mix(COLOR_BG, albums[t->album_index].accent, 0.5f));

	// Mudou de faixa ou de wallpaper: mostra um aviso rápido, mesmo no modo limpo.
	if ((uint32_t)cur != cine_track_seen) {
		cine_track_seen = (uint32_t)cur;
		cine_peek = 240;
	}
	if (wall_number() != cine_wall_seen) {
		cine_wall_seen = wall_number();
		cine_wall_toast = 100;
	}
	if (cine_peek)
		cine_peek--;
	const float want_full = cine_level == 0 ? 1.0f : 0.0f;
	const float want_mini = (cine_level == 1 || (cine_level == 2 && (a.idle < 150 || cine_peek))) ? 1.0f : 0.0f;
	cine_full += (want_full - cine_full) * 0.14f;
	cine_mini += (want_mini - cine_mini) * 0.14f;

	char line[160];
	char elapsed[16], total[16];
	format_time(elapsed, sizeof elapsed, player_elapsed_s());
	format_time(total, sizeof total, player_duration_s());

	if (cine_full > 0.01f) {
		const float off = (1.0f - cine_full) * 260.0f;
		ui_gradient(0, 300, a.w, a.h - 300, 0x00000000, ui_alpha(0x000000, (uint32_t)(0xD0 * cine_full)));
		// Barras: a força das últimas 48 batidas analisadas até o ponto que está tocando.
		const uint32_t at = player_position() / 1024;
		for (uint32_t i = 0; i < 48 && i < at && at <= player_hop_count() && !player_paused(); i++) {
			float flux;
			int band;
			player_hop(at - 1 - i, &flux, &band);
			const float h = 3 + clampf(flux * 400, 0, 70);
			const uint32_t c = band == 0 ? 0xC036A9E8 : (band == 1 ? 0xC075CCF5 : 0xC0F4F5F7);
			ui_gradient(1204 - (float)(i + 1) * 19, 420 + off - h, 12, h, c, ui_alpha(c, 0x30));
		}
		glass(56, 436 + off, 1168, 196, 26, 0xB4444444, 0xC81B1B1B, 0xFFE0E0E0);
		draw_cover(t->album_index, 84, 458 + off, 152);
		fit(line, sizeof line, t->title, 40);
		shadow_text(266, 462 + off, 2, COLOR_WHITE, line);
		fit(line, sizeof line, t->artist, 80);
		ui_text(266, 514 + off, 1, COLOR_WHITE, line);
		fit(line, sizeof line, t->album, 80);
		ui_text(266, 540 + off, 1, COLOR_SECOND, line);
		draw_progress(266, 582 + off, a.w - 266 - 84, play_fraction(), COLOR_LBLUE);
		snprintf(line, sizeof line, "%s %s / ~%s", player_paused() ? "\xE2\x80\x96" : "\xE2\x96\xB6", elapsed, total);
		ui_text(266, 600 + off, 1, COLOR_SECOND, line);
	}
	if (cine_mini > 0.01f) {
		// Pílula pequena no canto: título, artista e uma linha de progresso.
		const float off = (1.0f - cine_mini) * 120.0f;
		glass(56, 548 + off, 560, 64, 32, 0xC0444444, 0xD01B1B1B, 0xFFE0E0E0);
		ui_text(86, 556 + off, 1, player_paused() ? COLOR_SECOND : COLOR_LBLUE, player_paused() ? "\xE2\x80\x96" : "\xE2\x96\xB6");
		fit(line, sizeof line, t->title, 40);
		shadow_text(116, 556 + off, 1, COLOR_WHITE, line);
		fit(line, sizeof line, t->artist, 40);
		ui_text(116, 580 + off, 1, COLOR_SECOND, line);
		ui_rect(86, 606 + off, 500, 2, 0x40FFFFFF);
		ui_rect(86, 606 + off, 500.0f * play_fraction(), 2, COLOR_LBLUE);
	}
	if (cine_wall_toast) {
		cine_wall_toast--;
		const float slide = cine_wall_toast > 80 ? (float)(cine_wall_toast - 80) * 4.0f : (cine_wall_toast < 20 ? (float)(20 - cine_wall_toast) * 4.0f : 0.0f);
		snprintf(line, sizeof line, "Wallpaper %u/%u", (unsigned)wall_number(), (unsigned)wall_count());
		glass(a.w - 56 - 240, 36 - slide, 240, 40, 20, 0xC0444444, 0xD01B1B1B, 0xFFE0E0E0);
		ui_text_center(a.w - 56 - 120, 46 - slide, 1, COLOR_WHITE, line);
	}
	if (a.idle < 300 && cine_level < 2)
		draw_hints("A tocar/pausar   Esq/Dir wallpaper   Cima/Baixo textos   LB/RB faixa   Y modo   B voltar");
	else if (a.idle < 300)
		draw_hints("Cima mostra os textos");
}

static void draw_popup(void)
{
	if (a.popup == P_NONE)
		return;
	const uint32_t count = popup_count();
	const float w = 460;
	const float h = 24 + (float)count * POPUP_ROW_H;
	const float x = (a.w - w) / 2;
	const float y = (a.h - h) / 2 - 20;
	ui_rect(0, 0, a.w, a.h, 0xA80F0F0F);
	draw_shadow(x, y, w, h);
	glass(x, y, w, h, 20, 0xF2226CC0, 0xF2262626, 0xFFD6D6D6);
	for (uint32_t i = 0; i < count; i++) {
		const bool selected = (int32_t)i == a.popup_sel;
		const float ry = y + 12 + (float)i * POPUP_ROW_H;
		if (selected)
			glass(x + 12, ry, w - 24, POPUP_ROW_H - 4, 14, 0xFF3AAEF4, 0xFF0F62BE, 0xFFE4E4E4);
		char label[48];
		ui_text(x + 32, ry + 10, 1, selected ? COLOR_WHITE : COLOR_SECOND, popup_label(i, label, sizeof label));
	}
}

static void radio_rebuild(void);

static void draw_loading(void)
{
	draw_background(COLOR_BG_TOP);
	char line[64];
	snprintf(line, sizeof line, "%u faixas lidas", (unsigned)library_progress());
	spaced(a.w / 2, 300, 1, COLOR_BLUE, "LENDO A BIBLIOTECA", 8, true);
	ui_text_center(a.w / 2, 340, 1, COLOR_SECOND, line);
	const float w = 280;
	const float x = (a.w - w) / 2;
	round_rect(x, 388, w, 10, 5, 0x900F0F0F, 0x600F0F0F);
	const float p = (float)(a.frame % 90) / 90.0f;
	round_rect(x + (w - 70) * (p < 0.5f ? p * 2 : 2 - p * 2), 388, 70, 10, 5, COLOR_LBLUE, COLOR_BLUE);
}

// ---------------------------------------------------------------------------------------------------------------
// Rádios

enum { RKB_COLS = 12, RKB_ROWS = 3, RKB_LETTERS = 36 };
static const char rkb_keys[RKB_LETTERS + 1] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
static const char *const rkb_buttons[4] = { "ESPAÇO", "APAGAR", "LIMPAR", "OK" };

// Os gêneros vêm das próprias rádios (as que não foram escondidas), em ordem alfabética. radio_cat 0 = todos.
static void radio_collect_genres(void)
{
	a.radio_genre_n = 0;
	for (uint32_t i = 0; i < radio_count(); i++) {
		const Station *const s = radio_get(i);
		if (s->dead || !s->genre[0])
			continue;
		bool seen = false;
		for (uint32_t k = 0; k < a.radio_genre_n; k++)
			if (strcmp(a.radio_genres[k], s->genre) == 0)
				seen = true;
		if (!seen && a.radio_genre_n < RADIO_GENRES)
			a.radio_genres[a.radio_genre_n++] = s->genre;
	}
	for (uint32_t i = 1; i < a.radio_genre_n; i++) {
		const char *const g = a.radio_genres[i];
		uint32_t k = i;
		for (; k > 0 && strcmp(a.radio_genres[k - 1], g) > 0; k--)
			a.radio_genres[k] = a.radio_genres[k - 1];
		a.radio_genres[k] = g;
	}
	if ((uint32_t)a.radio_cat > a.radio_genre_n)
		a.radio_cat = 0;
}

static const char *radio_cat_name(int cat)
{
	return cat <= 0 ? "TODOS" : a.radio_genres[cat - 1];
}

static bool radio_match(const Station *s)
{
	if (s->dead)
		return false;
	if (a.radio_cat > 0 && strcmp(s->genre, a.radio_genres[a.radio_cat - 1]) != 0)
		return false;
	if (!a.radio_search[0])
		return true;
	char all[160];
	snprintf(all, sizeof all, "%s %s %s", s->name, s->genre, s->city);
	return radio_contains(all, a.radio_search);
}

static void radio_rebuild(void)
{
	radio_collect_genres();
	a.radio_n = 0;
	for (uint32_t i = 0; i < radio_count() && a.radio_n < RADIO_MAX; i++)
		if (radio_match(radio_get(i)))
			a.radio_list[a.radio_n++] = i;
	if (a.radio.sel >= (int32_t)a.radio_n)
		a.radio.sel = a.radio_n ? (int32_t)a.radio_n - 1 : 0;
}

static void radio_set_cat(int delta)
{
	const int total = (int)a.radio_genre_n + 1;
	a.radio_cat = (a.radio_cat + total + delta) % total;
	a.radio = (View){ 0 };
	a.radio_tune_wait = 0;
	radio_rebuild();
}

static void radio_play(uint32_t index)
{
	a.queue_pos = -1;
	player_start_radio(index);
	const Station *const s = radio_get(index);
	char text[96];
	snprintf(text, sizeof text, "Conectando: %s", s ? s->name : "rádio");
	say(text);
}

// LB/RB: próxima rádio. Na tela de rádios anda só pelas que passam no gênero e na pesquisa; nas outras, por todas.
static void radio_step(int32_t delta)
{
	const bool filtered = a.screen == S_RADIO;
	const int32_t total = filtered ? (int32_t)a.radio_n : (int32_t)radio_count();
	if (total == 0)
		return;
	int32_t pos = -1;
	for (int32_t i = 0; i < total; i++)
		if ((filtered ? (int32_t)a.radio_list[i] : i) == player_radio())
			pos = i;
	if (pos < 0)
		pos = delta > 0 ? -1 : 0;
	for (int32_t tries = 0; tries < total; tries++) {
		pos = (pos + delta + total) % total;
		const uint32_t index = filtered ? a.radio_list[pos] : (uint32_t)pos;
		if (radio_get(index)->dead)
			continue;
		if (filtered)
			a.radio.sel = pos;
		radio_play(index);
		return;
	}
}

static const char *radio_status(uint32_t state)
{
	return state == 2 ? (player_paused() ? "PAUSADA" : "AO VIVO") : (state == 1 ? "CONECTANDO" : "SEM SINAL");
}

// Disco liso (24 lados): cor no centro e outra na borda.
static void disc(float cx, float cy, float r, uint32_t center, uint32_t edge)
{
	enum { SEG = 24 };
	float px[SEG + 1];
	float py[SEG + 1];
	for (int i = 0; i <= SEG; i++) {
		const float angle = (float)i * (6.2831853f / (float)SEG);
		px[i] = cx + r * cosf(angle - 3.14159265f);
		py[i] = cy + r * sinf(angle - 3.14159265f);
	}
	const uint32_t colors[4] = { center, edge, edge, edge };
	for (int k = 0; k < SEG / 2; k++) {
		const float xy[8] = { cx, cy, px[2 * k], py[2 * k], px[2 * k + 1], py[2 * k + 1], px[2 * k + 2], py[2 * k + 2] };
		ui_quad4(NULL, xy, NULL, colors);
	}
}

// Traço grosso entre dois pontos.
static void line(float x0, float y0, float x1, float y1, float width, uint32_t color)
{
	const float dx = x1 - x0;
	const float dy = y1 - y0;
	const float len = sqrtf(dx * dx + dy * dy);
	if (len < 0.001f)
		return;
	const float px = -dy / len * width / 2;
	const float py = dx / len * width / 2;
	const float xy[8] = { x0 + px, y0 + py, x1 + px, y1 + py, x1 - px, y1 - py, x0 - px, y0 - py };
	const uint32_t colors[4] = { color, color, color, color };
	ui_quad4(NULL, xy, NULL, colors);
}

// Botão giratório de aparelho de rádio. angle em radianos (0 = para a direita, -pi/2 = para cima).
static void knob(float cx, float cy, float r, float angle)
{
	disc(cx, cy + 8, r + 12, 0x70000000, 0x00000000);
	disc(cx, cy, r + 3, 0xFFF2F2F2, 0xFF4C8CC8);
	disc(cx, cy, r, 0xFFDBDBDB, 0xFF5F5F5F);
	for (int i = 0; i < 16; i++) {
		const float t = (float)i * (6.2831853f / 16.0f) + angle;
		line(cx + cosf(t) * (r - 10), cy + sinf(t) * (r - 10), cx + cosf(t) * (r - 3), cy + sinf(t) * (r - 3), 3, 0x60242424);
	}
	disc(cx, cy, r * 0.62f, 0xFFF4FAFF, 0xFFAAAAAA);
	line(cx + cosf(angle) * r * 0.18f, cy + sinf(angle) * r * 0.18f, cx + cosf(angle) * r * 0.56f, cy + sinf(angle) * r * 0.56f, 6, 0xFF292929);
	orb(cx - r * 0.25f, cy - r * 0.45f, r * 0.55f, 0xFFFFFFFF, 0x70, 0x00);
}

// Fileira de gêneros (chips): o escolhido fica no meio.
static void draw_radio_chips(float y)
{
	const int total = (int)a.radio_genre_n + 1;
	float widths[RADIO_GENRES + 1];
	float offsets[RADIO_GENRES + 1];
	float end = 0;
	for (int i = 0; i < total; i++) {
		uint32_t w = 0;
		uint32_t h = 0;
		xsdk_text_measure(radio_cat_name(i), 1, &w, &h);
		widths[i] = (float)w + 32;
		offsets[i] = end;
		end += widths[i] + 8;
	}
	end -= 8;
	const float area_x = MARGIN_X + 28;
	const float area_w = a.w - 2 * MARGIN_X - 56;
	const float max_scroll = end > area_w ? end - area_w : 0;
	const float want = clampf(offsets[a.radio_cat] + widths[a.radio_cat] / 2 - area_w / 2, 0, max_scroll);
	a.radio_chip_scroll += (want - a.radio_chip_scroll) * 0.25f;
	if (fabsf(want - a.radio_chip_scroll) < 0.5f)
		a.radio_chip_scroll = want;
	for (int i = 0; i < total; i++) {
		const float x = area_x + offsets[i] - a.radio_chip_scroll;
		if (x < area_x - 1 || x + widths[i] > area_x + area_w + 1)
			continue;
		if (i == a.radio_cat) {
			glass(x, y, widths[i], 34, 17, 0xFF3AAEF4, 0xFF0F62BE, 0xFFE4E4E4);
			shadow_text(x + 16, y + 7, 1, COLOR_WHITE, radio_cat_name(i));
		} else {
			round_rect(x, y, widths[i], 34, 17, 0x40FFFFFF, 0x10FFFFFF);
			ui_text(x + 16, y + 7, 1, COLOR_SECOND, radio_cat_name(i));
		}
	}
	ui_text(MARGIN_X + 6, y + 7, 1, 0xFFD1D1D1, "<");
	ui_text(a.w - MARGIN_X - 16, y + 7, 1, 0xFFD1D1D1, ">");
}

// Título, contagem e botão de pesquisa (canto de cima).
static void draw_radio_header(const char *title)
{
	header_bar(title);
	char label[48];
	if (a.radio_search[0])
		snprintf(label, sizeof label, "\xE2\x80\x9C%s\xE2\x80\x9D", a.radio_search);
	else
		snprintf(label, sizeof label, "Start: pesquisar");
	uint32_t w = 0;
	uint32_t h = 0;
	xsdk_text_measure(label, 1, &w, &h);
	const float pill = (float)w + 40;
	const float x = a.w - MARGIN_X - pill;
	if (a.radio_search[0]) {
		glass(x, 30, pill, 36, 18, 0xFF3AAEF4, 0xFF0F62BE, 0xFFE4E4E4);
		shadow_text(x + 20, 38, 1, COLOR_WHITE, label);
	} else {
		round_rect(x, 30, pill, 36, 18, 0x30000000, 0x18000000);
		ui_text(x + 20, 38, 1, 0xFF28282C, label);
	}
	snprintf(label, sizeof label, "%u %s", (unsigned)a.radio_n, a.radio_n == 1 ? "rádio" : "rádios");
	xsdk_text_measure(label, 1, &w, &h);
	ui_text(x - 24 - (float)w, 38, 1, 0xFF28282C, label);
}

// O teclado da pesquisa: Direcional anda, A insere, Y apaga, Start/B fecham. A lista atrás filtra a cada letra.
static void draw_radio_kb(void)
{
	ui_rect(0, 0, a.w, a.h, 0x980F0F0F);
	const float kw = 56;
	const float kh = 48;
	const float gap = 6;
	const float grid_w = (float)RKB_COLS * kw + (float)(RKB_COLS - 1) * gap;
	const float pw = grid_w + 64;
	const float ph = 372;
	const float px = (a.w - pw) / 2;
	const float py = (a.h - ph) / 2 - 24;
	glass(px, py, pw, ph, 24, 0xF0226CC0, 0xF0262626, 0xFFD6D6D6);
	spaced(a.w / 2, py + 20, 1, COLOR_LBLUE, "PESQUISAR RÁDIO", 8, true);
	round_rect(px + 32, py + 52, grid_w, 44, 12, 0xD00F0F0F, 0xA00F0F0F);
	char shown[48];
	snprintf(shown, sizeof shown, "%s%s", a.radio_search, (a.frame / 30) % 2 ? "_" : " ");
	ui_text(px + 50, py + 64, 1, COLOR_WHITE, shown);
	char count[32];
	snprintf(count, sizeof count, "%u %s", (unsigned)a.radio_n, a.radio_n == 1 ? "rádio" : "rádios");
	uint32_t cw = 0;
	uint32_t ch = 0;
	xsdk_text_measure(count, 1, &cw, &ch);
	ui_text(px + 32 + grid_w - 16 - (float)cw, py + 64, 1, COLOR_SECOND, count);
	const float gx = px + 32;
	const float gy = py + 116;
	for (int i = 0; i < RKB_LETTERS; i++) {
		const float x = gx + (float)(i % RKB_COLS) * (kw + gap);
		const float y = gy + (float)(i / RKB_COLS) * (kh + gap);
		const bool selected = i == a.radio_kb_sel;
		if (selected)
			glass(x, y, kw, kh, 10, 0xFF3AAEF4, 0xFF0F62BE, 0xFFE4E4E4);
		else
			ui_gradient(x, y, kw, kh, 0x58FFFFFF, 0x20FFFFFF);
		const char one[2] = { rkb_keys[i], 0 };
		ui_text_center(x + kw / 2, y + 14, 1, selected ? COLOR_WHITE : COLOR_SECOND, one);
	}
	const float bw = (grid_w - 3 * gap) / 4;
	for (int b = 0; b < 4; b++) {
		const float x = gx + (float)b * (bw + gap);
		const float y = gy + (float)RKB_ROWS * (kh + gap);
		const bool selected = RKB_LETTERS + b == a.radio_kb_sel;
		if (selected)
			glass(x, y, bw, kh, 10, 0xFF3AAEF4, 0xFF0F62BE, 0xFFE4E4E4);
		else
			ui_gradient(x, y, bw, kh, 0x58FFFFFF, 0x20FFFFFF);
		ui_text_center(x + bw / 2, y + 14, 1, selected ? COLOR_WHITE : COLOR_SECOND, rkb_buttons[b]);
	}
	draw_hints("A inserir   Y apagar   Start ou B fechar");
}

static void draw_radio(void)
{
	draw_background(COLOR_BG_TOP);
	View *const v = &a.radio;
	const float x = MARGIN_X;
	const float w = a.w - 2 * MARGIN_X;
	const float y0 = CONTENT_TOP + 46;
	const float view_h = CONTENT_BOTTOM - y0;
	follow_center(v, ROW_H, view_h, a.radio_n);
	const int32_t playing = player_radio();
	const uint32_t state = player_radio_state();
	for (uint32_t i = 0; i < a.radio_n; i++) {
		const float y = y0 + (float)i * ROW_H - v->scroll;
		if (y > y0 + view_h || y + ROW_H < y0)
			continue;
		const Station *const s = radio_get(a.radio_list[i]);
		const bool selected = (int32_t)i == v->sel;
		const bool live = playing == (int32_t)a.radio_list[i];
		draw_row_bg(x, y, w, ROW_H - 4, selected);
		const float t = ROW_H - 16;
		ui_gradient(x + 14, y + 4, t, t, 0xFF424242, 0xFF171A20);
		const char *const n = strncmp(s->name, "R\xC3\xA1" "dio ", 7) == 0 ? s->name + 7 : s->name;
		char one[8] = { 0 };
		size_t length = 1;
		while (n[length] && ((unsigned char)n[length] & 0xC0) == 0x80)
			length++;
		memcpy(one, n, length < 7 ? length : 7);
		ui_text_center(x + 14 + t / 2, y + 4 + t / 2 - 10, 1, live ? COLOR_BLUE : COLOR_SECOND, one);
		char text[96];
		fit(text, sizeof text, s->name, 36);
		ui_text(x + 24 + t + 6, y + 6, 1, selected ? COLOR_WHITE : (live ? COLOR_LBLUE : 0xFFCCCCCC), text);
		snprintf(text, sizeof text, "%s  ·  %s", s->genre, s->city);
		ui_text(x + 24 + t + 6, y + 28, 1, selected ? COLOR_SECOND : 0xFFADADAD, text);
		if (live) {
			const char *const label = radio_status(state);
			spaced(x + w - 24 - spaced_width(label, 1, 4), y + (ROW_H - 4) / 2 - 10, 1,
				selected ? COLOR_WHITE : (state == 2 ? COLOR_BLUE : COLOR_SECOND), label, 4, false);
		}
	}
	if (a.radio_n == 0)
		ui_text_center(a.w / 2, 330, 1, COLOR_SECOND, a.radio_search[0] ? "Nenhuma rádio com essa pesquisa" : "Nenhuma rádio neste gênero");
	ui_gradient(0, 0, a.w, y0, COLOR_BG, ui_alpha(COLOR_BG, 0));
	draw_radio_header("RÁDIOS");
	draw_radio_chips(CONTENT_TOP - 4);
	draw_mini_player();
	if (a.radio_kb)
		draw_radio_kb();
	else
		draw_hints("A ouvir   Esq/Dir gênero   Start pesquisar   Y modo rádio   LB/RB trocar rádio   B voltar");
}

// O MODO RÁDIO: um aparelho de FM com dial, agulha, botão de volume e botão de sintonia. Só existe aqui, na tela de
// rádios; o modo normal (lista) continua igual e Y/B volta para ele.
static void draw_radio_receiver(void)
{
	draw_background(COLOR_BG_TOP);
	const float w = 980;
	const float h = 392;
	const float bx = (a.w - w) / 2;
	const float by = 152;
	const uint32_t state = player_radio_state();
	const bool playing = player_radio() >= 0;
	const bool on = playing && state == 2 && !player_paused();
	const bool searching = a.radio_tune_wait > 0 || (playing && state == 1);
	const float f = (float)a.frame;

	// antena
	line(bx + w - 110, by + 4, bx + w - 40, by - 48, 5, 0xFFE8E8E8);
	disc(bx + w - 40, by - 48, 8, 0xFFFFFFFF, 0xFFB8B8B8);
	// corpo
	draw_shadow(bx, by, w, h);
	round_rect(bx - 3, by - 3, w + 6, h + 6, 43, 0xFFE9E9E9, 0xFF4F4F4F);
	round_rect(bx, by, w, h, 40, 0xFF2E86D8, 0xFF2E2E2E);
	gloss(bx, by, w, h, 40, 90.0f, 8.0f);
	spaced(bx + w / 2, by + 11, 1, 0xFFE5E5E5, "XPLAYER  FM  STEREO", 8, true);

	// alto-falante
	const float gx = bx + 36;
	const float gy = by + 40;
	const float gw = 280;
	const float gh = h - 76;
	round_rect(gx, gy, gw, gh, 24, 0xFF252525, 0xFF171717);
	for (int i = 0; i < 15; i++) {
		const float y = gy + 22 + (float)i * ((gh - 44) / 14.0f);
		ui_rect(gx + 22, y, gw - 44, 5, 0xB00A0A0A);
		ui_rect(gx + 22, y + 5, gw - 44, 1, 0x30FFFFFF);
	}
	if (on)
		orb(gx + gw / 2, gy + gh / 2, 110 + 14 * sinf(f * 0.25f), COLOR_LBLUE, 0x48, 0x00);

	// mostrador
	const float dx = bx + 344;
	const float dy = by + 40;
	const float dw = 600;
	const float dh = 170;
	round_rect(dx - 3, dy - 3, dw + 6, dh + 6, 21, 0xFFD7D7D7, 0xFF4F4F4F);
	round_rect(dx, dy, dw, dh, 18, 0xFF313131, 0xFF141414);
	ui_gradient(dx + 8, dy + 8, dw - 16, dh - 16, 0x4066D8FF, 0x0066D8FF);
	gloss(dx, dy, dw, dh, 18, 50.0f, 4.0f);
	const Station *const sel = a.radio_n ? radio_get(a.radio_list[a.radio.sel]) : NULL;
	spaced(dx + 24, dy + 14, 1, COLOR_LBLUE, "FM", 8, false);
	const char *const status = searching ? "SINTONIZANDO" : (playing && (uint32_t)player_radio() == (a.radio_n ? a.radio_list[a.radio.sel] : 0xFFFFFFFFu) ? radio_status(state) : "AGUARDANDO");
	spaced(dx + dw / 2, dy + 14, 1, on ? COLOR_LBLUE : COLOR_SECOND, status, 6, true);
	char text[96];
	if (a.radio_n) {
		snprintf(text, sizeof text, "CANAL %02d/%02u", (int)a.radio.sel + 1, (unsigned)a.radio_n);
		ui_text(dx + dw - 24 - (float)(10 * strlen(text)), dy + 14, 1, COLOR_LBLUE, text);
	}
	if (sel) {
		fit(text, sizeof text, sel->name, 24);
		ui_text_center(dx + dw / 2 + 2, dy + 40, 2, 0xA00F0F0F, text);
		ui_text_center(dx + dw / 2, dy + 38, 2, COLOR_WHITE, text);
		snprintf(text, sizeof text, "%s  ·  %s", sel->genre, sel->city);
		ui_text_center(dx + dw / 2, dy + 80, 1, COLOR_SECOND, text);
	} else {
		ui_text_center(dx + dw / 2, dy + 62, 2, COLOR_SECOND, "SEM RÁDIOS");
		ui_text_center(dx + dw / 2, dy + 100, 1, COLOR_SECOND, "Tire a pesquisa ou troque o gênero");
	}
	if (searching)
		for (uint32_t i = 0; i < 8; i++) {
			const uint32_t hsh = (a.frame + i) * 2654435761u + i * 40503u;
			ui_rect(dx + 20 + (float)(hsh % 470), dy + 44 + (float)((hsh >> 10) % 56), 20.0f + (float)((hsh >> 20) % 50), 2, 0x50FFFFFF);
		}
	// escala 88 a 108, marcas das rádios e agulha
	const float sx = dx + 36;
	const float sw = dw - 72;
	const float base = dy + 120;
	ui_rect(sx, base, sw, 2, 0xC0D7D7D7);
	for (int i = 0; i <= 20; i++) {
		const bool major = i % 4 == 0;
		ui_rect(sx + sw * (float)i / 20.0f - 1, base, 2, major ? 22.0f : 12.0f, major ? 0xE0E9E9E9 : 0x90D7D7D7);
		if (major) {
			char mhz[8];
			snprintf(mhz, sizeof mhz, "%d", 88 + i);
			ui_text_center(sx + sw * (float)i / 20.0f, base + 26, 1, 0xFFD1D1D1, mhz);
		}
	}
	const float span = a.radio_n > 1 ? (float)(a.radio_n - 1) : 1.0f;
	if (a.radio_n > 1 && a.radio_n <= 30)
		for (uint32_t i = 0; i < a.radio_n; i++)
			ui_rect(sx + sw * (float)i / span - 1, base - 10, 3, 8, 0xC0FFFFFF);
	const float target = a.radio_n > 1 ? (float)a.radio.sel / span : 0.5f;
	a.radio_needle += (target - a.radio_needle) * 0.15f;
	float needle = a.radio_needle + (searching ? 0.004f * sinf(f * 0.9f) : 0.0f);
	needle = clampf(needle, 0.0f, 1.0f);
	const float nx = sx + sw * needle;
	orb(nx, base + 6, 30, 0xFFFF4040, 0x50, 0x00);
	ui_rect(nx - 2, dy + 108, 4, dh - 116, 0xFFFF3A3A);
	ui_rect(nx - 1, dy + 108, 1, dh - 116, 0x80FFFFFF);

	// botões: volume (esquerda) e sintonia (direita)
	const float ky = by + 292;
	const float kr = 54;
	const float vol = clampf((float)player_volume(), 0.0f, 100.0f);
	knob(dx + 130, ky, kr, (-225.0f + 2.7f * vol) * (3.14159265f / 180.0f));
	knob(dx + 470, ky, kr, a.radio_needle * 12.5f);
	snprintf(text, sizeof text, "VOLUME %u%%", (unsigned)vol);
	spaced(dx + 130, ky + kr + 16, 1, COLOR_LBLUE, text, 5, true);
	spaced(dx + 470, ky + kr + 16, 1, COLOR_LBLUE, "SINTONIA", 5, true);

	// banda (gênero), lâmpada NO AR e sinal
	const float cx = dx + 300;
	spaced(cx, by + 262, 1, COLOR_LBLUE, "BANDA", 8, true);
	round_rect(cx - 110, by + 288, 220, 36, 12, 0xD00F0F0F, 0xA00F0F0F);
	fit(text, sizeof text, radio_cat_name(a.radio_cat), 18);
	ui_text_center(cx, by + 296, 1, COLOR_WHITE, text);
	ui_text(cx - 104, by + 296, 1, 0xFFADADAD, "<");
	ui_text(cx + 94, by + 296, 1, 0xFFADADAD, ">");
	ui_text_center(cx, by + 330, 1, 0xFFADADAD, "LB / RB");
	disc(cx - 44, by + 362, 9, on ? 0xFFFFC0C0 : 0xFF603030, on ? 0xFFD01818 : 0xFF2A1010);
	if (on)
		orb(cx - 44, by + 362, 22.0f + 4.0f * sinf(f * 0.2f), 0xFFFF4040, 0x60, 0x00);
	ui_text(cx - 28, by + 352, 1, COLOR_SECOND, "NO AR");
	for (int i = 0; i < 5; i++) {
		const float hgt = 6.0f + 4.0f * (float)i;
		const bool lit = on ? true : (searching && (a.frame / 6 + (uint32_t)i) % 5 == 0);
		ui_rect(cx + 50 + (float)i * 9, by + 372 - hgt, 6, hgt, lit ? 0xFF7FD8FF : 0x40FFFFFF);
	}

	if (a.radio_kb)
		draw_radio_kb();
	else
		draw_hints("Esq/Dir sintonizar   Cima/Baixo volume   LB/RB banda   A ouvir/pausar   Start pesquisar   Y ou B modo normal");
}

static void draw_radio_now(void)
{
	draw_background(COLOR_BG_TOP);
	const Station *const s = radio_get((uint32_t)player_radio());
	if (!s) {
		draw_hints("B voltar");
		return;
	}
	const uint32_t state = player_radio_state();
	const bool on = state == 2 && !player_paused();
	char line[96];
	spaced(a.w / 2, 150, 1, state == 2 ? COLOR_BLUE : COLOR_SECOND, radio_status(state), 10, true);
	fit(line, sizeof line, s->name, 30);
	ui_text_center(a.w / 2, 200, 3, COLOR_WHITE, line);
	snprintf(line, sizeof line, "%s  ·  %s", s->genre, s->city);
	ui_text_center(a.w / 2, 280, 1, COLOR_SECOND, line);
	for (int i = 0; i < 36; i++) {
		const float f = (float)a.frame;
		const float k = 0.5f + 0.5f * sinf(f * 0.11f + (float)i * 0.7f);
		const float m = 0.6f + 0.4f * sinf(f * 0.05f + (float)i * 1.3f);
		const float h = on ? 6 + 90 * k * m : 4;
		ui_gradient(a.w / 2 - 36 * 9 + (float)i * 18, 470 - h, 8, h, ui_alpha(COLOR_BLUE, 0xE0), ui_alpha(COLOR_BLUE, 0x30));
	}
	if (state == 3) {
		ui_text_center(a.w / 2, 500, 1, COLOR_SECOND, radio_error()[0] ? radio_error() : "A rádio caiu");
		draw_hints("A tentar de novo   LB/RB trocar rádio   B voltar");
	} else {
		char t[16];
		format_time(t, sizeof t, player_elapsed_s());
		ui_text_center(a.w / 2, 500, 1, 0xFFADADAD, t);
		draw_hints("A pausar   LB/RB trocar rádio   B voltar");
	}
	draw_mini_player();
}// ---------------------------------------------------------------------------------------------------------------
// O controle

typedef struct {
	uint32_t pressed;
	uint32_t buttons; // segurados agora (o quarto anda enquanto o D-pad estiver apertado)
	uint32_t frets; // bits: LT, LB, RB, RT, A apertados agora
	uint32_t held; // os mesmos bits, segurados
	bool up;
	bool down;
	bool left;
	bool right;
	bool lt;
	bool rt;
	float lx, ly, rx, ry; // analógicos, -1 a 1
} Pad;

// Zona morta e curva suave: pouco movimento no analógico anda devagar.
static float stick_value(int16_t raw)
{
	const float dead = 8000.0f;
	float v = (fabsf((float)raw) - dead) / (32767.0f - dead);
	if (v <= 0.0f)
		return 0.0f;
	if (v > 1.0f)
		v = 1.0f;
	v = v * (0.55f + 0.45f * v); // responde desde o começo do curso e continua fino perto do centro
	return raw < 0 ? -v : v;
}

// Soma direcional e analógico sem passar da velocidade máxima.
static float stick_add(float digital, float analog)
{
	const float v = digital + analog;
	return v > 1.0f ? 1.0f : (v < -1.0f ? -1.0f : v);
}

// Quantos passos de 1/60 s o quarto deve andar neste quadro. Assim a velocidade não cai quando o desenho
// passa de 16 ms. Usa o contador de tempo do processador (49,875 MHz no Xbox 360).
static int room_steps(void)
{
#if defined(__powerpc__) || defined(__PPC__)
	static uint64_t last;
	const uint64_t now = __builtin_ppc_get_timebase();
	const uint64_t step = 49875000u / 60u;
	const uint64_t passed = last ? now - last : step;
	last = now;
	if (passed > step * 15u) // voltou de outra tela
		return 1;
	const int n = (int)((passed + step / 2u) / step);
	return n < 1 ? 1 : (n > 3 ? 3 : n);
#else
	return 1;
#endif
}

static bool repeat(uint32_t *held, bool down)
{
	*held = down ? *held + 1 : 0;
	return *held == 1 || (*held > REPEAT_DELAY_FRAMES && *held % REPEAT_EVERY_FRAMES == 0);
}

static void rebuild_shown(void)
{
	a.shown_count = 0;
	const uint32_t first = a.filter >= 0 ? artists[a.filter].first_album : 0;
	const uint32_t count = a.filter >= 0 ? artists[a.filter].album_count : album_count;
	for (uint32_t i = 0; i < count; i++)
		a.shown[a.shown_count++] = first + i;
}

static void move(View *v, int32_t delta, uint32_t count)
{
	if (count == 0)
		return;
	int32_t sel = v->sel + delta;
	if (sel < 0)
		sel = 0;
	if (sel >= (int32_t)count)
		sel = (int32_t)count - 1;
	v->sel = sel;
}

static void open_popup(PopupKind kind, uint32_t arg)
{
	a.popup = kind;
	a.popup_arg = arg;
	a.popup_sel = 0;
}

static void apply_popup(void)
{
	const uint32_t arg = a.popup_arg;
	switch (a.popup) {
	case P_ALBUM:
		if (a.popup_sel == 0 || a.popup_sel == 1) {
			play_album(arg, a.popup_sel == 1);
		} else {
			// De trás para a frente, para "a seguir" manter a ordem do álbum.
			for (uint32_t i = albums[arg].count; i-- > 0;)
				queue_add(albums[arg].first + i, a.popup_sel == 2);
			say(a.popup_sel == 2 ? "Álbum vai tocar a seguir" : "Álbum adicionado à fila");
		}
		break;
	case P_TRACK:
		if (a.popup_sel == 8) {
			a.tab = T_QUEUE;
			a.screen = S_LIB;
		} else if (a.popup_sel >= 3) {
			store_mask[arg] ^= (uint8_t)(1u << (a.popup_sel - 3));
			a.save_in = 60;
			say("Lista atualizada");
		} else if (a.popup_sel == 0) {
			play_list(&arg, 1, 0);
		} else {
			queue_add(arg, a.popup_sel == 1);
			say(a.popup_sel == 1 ? "Vai tocar a seguir" : "Adicionada à fila");
		}
		break;
	case P_QUEUE:
		if (a.popup_sel == 0) {
			queue_remove(arg);
		} else {
			player_stop();
			a.queue_len = 0;
			a.queue_pos = -1;
			a.view[T_QUEUE].sel = 0;
		}
		break;
	case P_NONE:
		break;
	}
	a.popup = P_NONE;
}

static void update_popup(const Pad *pad)
{
	const uint32_t count = popup_count();
	if (pad->up && a.popup_sel > 0)
		a.popup_sel--;
	if (pad->down && a.popup_sel + 1 < (int32_t)count)
		a.popup_sel++;
	if (pad->pressed & INPUT_GAMEPAD_A)
		apply_popup();
	else if (pad->pressed & INPUT_GAMEPAD_B)
		a.popup = P_NONE;
}

static void update_library(const Pad *pad)
{
	View *const v = &a.view[a.tab];
	const uint32_t count = a.tab == T_ALBUMS ? a.shown_count
		: a.tab == T_ARTISTS                ? artist_count
		: a.tab == T_SONGS                  ? track_count
						    : a.queue_len;
	if (pad->pressed & INPUT_GAMEPAD_Y) {
		a.tab = (Tab)((a.tab + 1) % TAB_COUNT);
		if (a.filter >= 0) {
			a.filter = -1;
			rebuild_shown();
			a.view[T_ALBUMS] = (View){ 0 };
		}
		a.pop = 0;
		return;
	}
	if (a.tab == T_ALBUMS) {
		move(v, (pad->left ? -1 : 0) + (pad->right ? 1 : 0) + (pad->up ? -GRID_COLS : 0) + (pad->down ? GRID_COLS : 0), count);
	} else {
		move(v, (pad->up ? -1 : 0) + (pad->down ? 1 : 0), count);
	}
	if (count == 0 || v->sel >= (int32_t)count)
		return;
	const uint32_t sel = (uint32_t)v->sel;
	if (pad->pressed & INPUT_GAMEPAD_A) {
		if (a.tab == T_ALBUMS) {
			a.detail_album = a.shown[sel];
			a.detail = (View){ 0 };
			a.screen = S_ALBUM;
		} else if (a.tab == T_ARTISTS) {
			a.filter = (int32_t)sel;
			a.tab = T_ALBUMS;
			a.view[T_ALBUMS] = (View){ 0 };
			rebuild_shown();
		} else if (a.tab == T_SONGS) {
			play_list(song_order, track_count, sel);
		} else {
			play_at((int32_t)sel);
		}
	} else if (pad->pressed & INPUT_GAMEPAD_START) {
		if (a.tab == T_ALBUMS)
			open_popup(P_ALBUM, a.shown[sel]);
		else if (a.tab == T_SONGS)
			open_popup(P_TRACK, song_order[sel]);
		else if (a.tab == T_QUEUE)
			open_popup(P_QUEUE, sel);
	} else if ((pad->pressed & INPUT_GAMEPAD_B) && a.tab == T_ALBUMS && a.filter >= 0) {
		const int32_t artist = a.filter;
		a.filter = -1;
		rebuild_shown();
		a.view[T_ALBUMS] = (View){ 0 };
		a.tab = T_ARTISTS;
		a.view[T_ARTISTS].sel = artist;
	}
}

static void update_detail(const Pad *pad)
{
	const Album *const al = &albums[a.detail_album];
	move(&a.detail, (pad->up ? -1 : 0) + (pad->down ? 1 : 0), al->count);
	if (pad->pressed & INPUT_GAMEPAD_A)
		play_list(album_tracks(a.detail_album), al->count, (uint32_t)a.detail.sel);
	else if (pad->pressed & INPUT_GAMEPAD_START)
		open_popup(P_TRACK, a.detail_album < album_count ? albums[a.detail_album].first + (uint32_t)a.detail.sel : 0);
	else if (pad->pressed & INPUT_GAMEPAD_B)
		a.screen = a.detail_from;
}

// Escolha do jogo de ritmo: dificuldade, 1 ou 2 jogadores (o 2 usa o controle 2).
static int game_diff = 1;
static int game_players = 1;
static int game_row;
static bool pad2_ok;
static GameInput game_in2;

static void start_game(void)
{
	if (game_players == 2 && !pad2_ok) {
		say("Ligue o controle 2");
		a.screen = S_GAMESETUP;
		return;
	}
	if (current_track() >= 0)
		player_start((uint32_t)current_track());
	else if (track_count)
		play_list(song_order, track_count, 0);
	else {
		say("Biblioteca vazia");
		return;
	}
	if (!player_paused())
		player_toggle_pause();
	game_config(game_diff, game_players);
	game_start();
	a.screen = S_GAME;
}

static void draw_game_setup(void)
{
	draw_background(COLOR_BG_TOP);
	header_bar("Xplayer Games - Ritmo");
	static const uint32_t diff_color[GAME_DIFFS] = { 0xFF4CD08A, 0xFFF0D23A, 0xFFE8803A, 0xFFE8584E };
	spaced(a.w / 2, 140, 1, game_row == 0 ? COLOR_LBLUE : COLOR_SECOND, "DIFICULDADE", 8, true);
	for (int i = 0; i < GAME_DIFFS; i++) {
		const float x = 80.0f + (float)i * 282.0f;
		const bool sel = i == game_diff;
		if (sel)
			glass(x, 170, 262, 120, 22, ui_mix(diff_color[i], 0xFFFFFFFF, 0.3f), ui_mix(diff_color[i], 0xFF000000, 0.45f), 0xFFFFFFFF);
		else
			round_rect(x, 176, 262, 108, 20, 0x50FFFFFF, 0x18FFFFFF);
		bead(x + 34, 230, 14, diff_color[i]);
		shadow_text(x + 60, 214, 2, sel ? COLOR_WHITE : COLOR_SECOND, game_diff_name(i));
	}
	char line[96];
	snprintf(line, sizeof line, "%s", game_diff_info(game_diff));
	ui_text_center(a.w / 2, 312, 1, COLOR_WHITE, line);
	spaced(a.w / 2, 372, 1, game_row == 1 ? COLOR_LBLUE : COLOR_SECOND, "JOGADORES", 8, true);
	for (int i = 0; i < 2; i++) {
		const float x = 330.0f + (float)i * 330.0f;
		if (i + 1 == game_players)
			glass(x, 400, 290, 56, 28, 0xFF3AAEF4, 0xFF0F62BE, 0xFFE4E4E4);
		else
			round_rect(x, 404, 290, 48, 24, 0x50FFFFFF, 0x18FFFFFF);
		ui_text_center(x + 145, 418, 1, i + 1 == game_players ? COLOR_WHITE : COLOR_SECOND, i == 0 ? "1 JOGADOR" : "2 JOGADORES");
	}
	if (game_players == 2)
		ui_text_center(a.w / 2, 474, 1, pad2_ok ? 0xFFCBCBCB : 0xFFFF9A9A,
			pad2_ok ? "Controle 2 conectado: o jogador 2 usa o segundo controle" : "Ligue o controle 2 para jogar em dupla");
	const float bx = a.w / 2 - 150;
	char board[64];
	snprintf(board, sizeof board, "PRANCHA (LB/RB):  %s", board_name());
	ui_text_center(a.w / 2, 588, 1, COLOR_WHITE, board);
	float u0, u1;
	const XsdkTexture *const skin = board_texture(&u0, &u1);
	if (skin)
		ui_quad4(skin, (const float[]){ 1050, 320, 1170, 320, 1170, 560, 1050, 560 },
			(const float[]){ u0, 0, u1, 0, u1, 1, u0, 1 },
			(const uint32_t[]){ 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF });
	if (game_row == 2)
		glass(bx, 520, 300, 58, 29, 0xFF3AAEF4, 0xFF0F62BE, 0xFFE4E4E4);
	else
		round_rect(bx, 524, 300, 50, 25, 0x50FFFFFF, 0x18FFFFFF);
	spaced(a.w / 2, 538, 1, game_row == 2 ? COLOR_WHITE : COLOR_SECOND, "COMEÇAR", 10, true);
	draw_hints("Cima/Baixo escolher   Esquerda/Direita mudar   LB/RB prancha   A jogar   B voltar");
}

static void update_game_setup(const Pad *pad)
{
	if (pad->up && game_row > 0)
		game_row--;
	if (pad->pressed & (INPUT_GAMEPAD_LEFT_SHOULDER | INPUT_GAMEPAD_RIGHT_SHOULDER))
		board_step(pad->pressed & INPUT_GAMEPAD_RIGHT_SHOULDER ? 1 : -1);
	if (pad->down && game_row < 2)
		game_row++;
	const int d = (pad->right ? 1 : 0) - (pad->left ? 1 : 0);
	if (d && game_row == 0)
		game_diff = (game_diff + d + GAME_DIFFS) % GAME_DIFFS;
	else if (d && game_row == 1)
		game_players = game_players == 1 ? 2 : 1;
	if (pad->pressed & INPUT_GAMEPAD_A)
		start_game();
	else if (pad->pressed & INPUT_GAMEPAD_B)
		a.screen = S_HOME;
}

// ---- Menu inicial: Modo normal, Modo 2000, Configurações ----
static void update_mode(const Pad *pad)
{
	a.mode_sel = (a.mode_sel + (pad->right ? 1 : 0) - (pad->left ? 1 : 0) + 3) % 3;
	if (pad->pressed & INPUT_GAMEPAD_Y) { // v46: painel ADM
		sfx_play(SFX_PICK);
		a.adm_stage = a.adm_pos = a.adm_sel = 0;
		memset(a.adm_dig, 0, sizeof a.adm_dig);
		a.screen = S_ADMIN;
		return;
	}
	if (!(pad->pressed & INPUT_GAMEPAD_A))
		return;
	sfx_play(SFX_PICK);
	if (a.mode_sel == 0) {
		a.screen = S_HOME;
	} else if (a.mode_sel == 1) {
		if (room_open())
			a.screen = S_ROOM;
		else
			say("Quarto sem memória");
	} else {
		a.set_back = S_MODE;
		a.screen = S_SETTINGS;
	}
}

static void mode_icon(int i, float cx, float cy, float t)
{
	if (i == 0) { // disco de vinil girando
		round_rect(cx - 62, cy - 62, 124, 124, 62, 0xFF2A2A34, 0xFF0E0E14);
		for (int r = 0; r < 3; r++)
			round_rect(cx - 52 + (float)r * 9, cy - 52 + (float)r * 9, 104 - (float)r * 18, 104 - (float)r * 18, 52 - (float)r * 9, 0xFF1C1C24, 0xFF14141A);
		round_rect(cx - 24, cy - 24, 48, 48, 24, 0xFF3AAEF4, 0xFF0F62BE);
		round_rect(cx - 4, cy - 4, 8, 8, 4, 0xFF0A0A0E, 0xFF0A0A0E);
		round_rect(cx + 40.0f * cosf(t * 0.08f) - 4, cy + 40.0f * sinf(t * 0.08f) - 4, 8, 8, 4, 0xB0FFFFFF, 0x40FFFFFF);
	} else if (i == 1) { // monitor de tubo
		round_rect(cx - 66, cy - 54, 132, 100, 14, 0xFFD8D4C8, 0xFF9C988C);
		round_rect(cx - 54, cy - 42, 108, 76, 10, 0xFF3AAEF4, 0xFF0A2A5C);
		ui_rect(cx - 40, cy - 28 + 8.0f * sinf(t * 0.05f), 80, 3, 0x60FFFFFF);
		ui_text_center(cx, cy - 16, 2, 0xFFFFFFFF, "2000");
		ui_rect(cx - 22, cy + 46, 44, 10, 0xFF9C988C);
		round_rect(cx - 40, cy + 54, 80, 8, 4, 0xFFD8D4C8, 0xFF9C988C);
	} else { // engrenagem
		for (int k = 0; k < 8; k++) {
			const float an = (float)k * 0.7854f + t * 0.02f;
			round_rect(cx + 50.0f * cosf(an) - 11, cy + 50.0f * sinf(an) - 11, 22, 22, 5, 0xFFC8CCD4, 0xFF8C909C);
		}
		round_rect(cx - 50, cy - 50, 100, 100, 50, 0xFFD8DCE4, 0xFF9094A0);
		round_rect(cx - 22, cy - 22, 44, 44, 22, 0xFF22242C, 0xFF22242C);
	}
}

static void draw_mode(void)
{
	draw_background(COLOR_BG_TOP);
	const float cx = a.w / 2, t = (float)a.frame;
	glass(cx - 150, 28, 300, 64, 32, 0xFF3AAEF4, 0xFF0F62BE, 0xFFE4E4E4);
	spaced(cx, 44, 2, 0xA00F0F0F, "XPLAYER", 12, true);
	spaced(cx, 42, 2, COLOR_WHITE, "XPLAYER", 12, true);
	spaced(cx, 112, 1, COLOR_LBLUE, "ESCOLHA COMO QUER USAR", 8, true);
	static const char *const title[3] = { "MODO NORMAL", "MODO 2000", "CONFIGURAÇÕES" };
	static const char *const l1[3] = { "Biblioteca, rádios,", "Seu quarto 3D, TV,", "Tela, papel de parede" };
	static const char *const l2[3] = { "vinil e cinema", "Switch e celular", "e ajustes do player" };
	static const uint32_t accent[3] = { 0xFF3AAEF4, 0xFFB46CF0, 0xFFE8A83A };
	const float cw = 330, ch = 400, gap = 36, x0 = cx - (3 * cw + 2 * gap) / 2;
	for (int i = 0; i < 3; i++) {
		const bool on = i == a.mode_sel;
		const float x = x0 + (float)i * (cw + gap), y = (on ? 168.0f : 190.0f) + (on ? 3.0f * sinf(t * 0.07f) : 0.0f);
		if (on) {
			round_rect(x - 8, y - 8, cw + 16, ch + 16, 34, ui_alpha(accent[i], 90), ui_alpha(accent[i], 20));
			glass(x, y, cw, ch, 28, accent[i], 0xFF101830, 0xFFEAEAEA);
		} else {
			round_rect(x, y, cw, ch, 28, 0xB0383C48, 0xB0161820);
		}
		gloss(x, y, cw, ch, 28, 60.0f, 6.0f);
		mode_icon(i, x + cw / 2, y + 120, t);
		shadow_text(x + cw / 2 - (float)strlen(title[i]) * 10, y + 252, 2, on ? COLOR_WHITE : 0xFFB8BCC8, title[i]);
		ui_text_center(x + cw / 2, y + 310, 1, on ? 0xFFF0F4FF : 0xFF8C90A0, l1[i]);
		ui_text_center(x + cw / 2, y + 336, 1, on ? 0xFFF0F4FF : 0xFF8C90A0, l2[i]);
	}
	ui_text_center(cx, a.h - 40, 1, COLOR_SECOND, "Esq/Dir escolher    A abrir    Y painel ADM");
}

// ---- v46: painel ADM (mod menu) para testar o jogo; senha 1517 ----
static const char *const adm_item[] = { "Dinheiro +R$ 1.000", "Dinheiro +R$ 10.000", "Nível +1", "Nível máximo (9)", "Zerar nível (1)",
	"Garagem: liberar/trancar sem nível", "Todas as peças do carro na garagem", "Montar o carro inteiro", "Desmontar o carro",
	"Ir para a GARAGEM (abre o quarto)", "Ir para o ANEXO (abre o quarto)" };
#define ADM_N ((int)(sizeof adm_item / sizeof adm_item[0]))

static void update_admin(const Pad *pad)
{
	if (pad->pressed & INPUT_GAMEPAD_B) {
		a.screen = S_MODE;
		return;
	}
	if (a.adm_stage == 0) {
		a.adm_pos = (a.adm_pos + (pad->right ? 1 : 0) - (pad->left ? 1 : 0) + 4) % 4;
		a.adm_dig[a.adm_pos] = (a.adm_dig[a.adm_pos] + (pad->up ? 1 : 0) - (pad->down ? 1 : 0) + 10) % 10;
		if (pad->pressed & INPUT_GAMEPAD_A) {
			if (a.adm_dig[0] == 1 && a.adm_dig[1] == 5 && a.adm_dig[2] == 1 && a.adm_dig[3] == 7) {
				a.adm_stage = 1;
				room_admin_status(a.adm_status, sizeof a.adm_status);
				sfx_play(SFX_PICK);
			} else {
				say("Senha incorreta");
				memset(a.adm_dig, 0, sizeof a.adm_dig);
				a.adm_pos = 0;
			}
		}
		return;
	}
	a.adm_sel = (a.adm_sel + (pad->down ? 1 : 0) - (pad->up ? 1 : 0) + ADM_N) % ADM_N;
	if (!(pad->pressed & INPUT_GAMEPAD_A))
		return;
	sfx_play(SFX_PICK);
	if (a.adm_sel >= 9) {
		if (room_open()) {
			room_admin(a.adm_sel);
			a.screen = S_ROOM;
		} else {
			say("Quarto sem memória");
		}
		return;
	}
	room_admin(a.adm_sel);
	room_admin_status(a.adm_status, sizeof a.adm_status);
	say(adm_item[a.adm_sel]);
}

static void draw_admin(void)
{
	draw_background(COLOR_BG_TOP);
	const float cx = a.w / 2;
	glass(cx - 220, 28, 440, 64, 32, 0xFFE04040, 0xFF700F0F, 0xFFE4E4E4);
	spaced(cx, 42, 2, COLOR_WHITE, "PAINEL ADM", 12, true);
	if (a.adm_stage == 0) {
		spaced(cx, 140, 1, COLOR_LBLUE, "DIGITE A SENHA", 8, true);
		for (int i = 0; i < 4; i++) {
			const float x = cx - 150 + (float)i * 80;
			const bool on = i == a.adm_pos;
			round_rect(x, 200, 70, 100, 14, on ? 0xFF3AAEF4 : 0xFF383C48, on ? 0xFF0F62BE : 0xFF161820);
			char d[2] = { (char)('0' + a.adm_dig[i]), 0 };
			ui_text_center(x + 35, 230, 3, COLOR_WHITE, d);
		}
		ui_text_center(cx, 340, 1, COLOR_SECOND, "Cima/Baixo muda o número    Esq/Dir troca de casa    A entrar    B voltar");
		return;
	}
	ui_text_center(cx, 112, 1, 0xFF9CFF88, a.adm_status);
	const float x = cx - 300;
	for (int i = 0; i < ADM_N; i++) {
		const float y = 150.0f + (float)i * 40;
		const bool on = i == a.adm_sel;
		round_rect(x, y, 600, 34, 10, on ? 0xFF3AAEF4 : 0x90383C48, on ? 0xFF0F62BE : 0x90161820);
		ui_text(x + 20, y + 10, 1, on ? COLOR_WHITE : 0xFFB8BCC8, adm_item[i]);
	}
	ui_text_center(cx, a.h - 40, 1, COLOR_SECOND, "Cima/Baixo escolher    A executar    B voltar");
}

static void update_home(const Pad *pad)
{
	a.home = (a.home + (pad->down ? 1 : 0) - (pad->up ? 1 : 0) + HOME_COUNT) % HOME_COUNT;
	if (pad->left || pad->right)
		wall_step(pad->right ? 1 : -1);
	if (pad->pressed & INPUT_GAMEPAD_B) {
		a.screen = S_MODE;
		return;
	}
	if (!(pad->pressed & INPUT_GAMEPAD_A))
		return;
	switch (a.home) {
	case 0: case 1: case 2: case 3: // Álbuns, Artistas, Músicas, Fila: as abas
		a.tab = (Tab)a.home;
		a.filter = -1;
		rebuild_shown();
		a.screen = S_LIB;
		break;
	case 4:
		a.radio_kb = false;
		radio_rebuild();
		a.screen = S_RADIO;
		break;
	case 5:
		a.screen = S_FLOW;
		break;
	case 9:
		a.list = 0;
		a.list_view = (View){ 0 };
		a.list_from = S_HOME;
		a.screen = S_TRACKLIST;
		break;
	case 10:
		a.screen = S_LISTS;
		break;
	case 11:
		a.screen = S_GAMESETUP;
		break;
	case 12:
		a.set_back = S_HOME;
		a.screen = S_SETTINGS;
		break;
	case 13:
		if (room_open())
			a.screen = S_ROOM;
		else
			say("Quarto sem memória");
		break;
	default: // 6 Tocando agora, 7 Modo Cinema, 8 Modo Vinil
		if (a.home != 6)
			a.mode = a.home == 7 ? 2 : 1;
		if (a.mode == 1) {
			vinyl_enter(current_track() >= 0);
			if (current_track() >= 0)
				a.vsel = (int32_t)tracks[current_track()].album_index;
		}
		a.back = S_HOME;
		a.screen = S_NOW;
		break;
	}
}

static void update_flow(const Pad *pad)
{
	move(&a.flow_view, (pad->right ? 1 : 0) - (pad->left ? 1 : 0), album_count);
	a.flow = album_count ? (uint32_t)a.flow_view.sel : 0;
	if (pad->pressed & INPUT_GAMEPAD_B) {
		a.screen = S_HOME;
	} else if (album_count && (pad->pressed & INPUT_GAMEPAD_A)) {
		a.detail_album = a.flow;
		a.detail = (View){ 0 };
		a.detail_from = S_FLOW;
		a.screen = S_ALBUM;
	} else if (album_count && (pad->pressed & INPUT_GAMEPAD_START)) {
		open_popup(P_ALBUM, a.flow);
	}
}

static const char *const list_names[LIST_COUNT] = { "Favoritas", "Playlist 1", "Playlist 2", "Playlist 3", "Playlist 4" };

static uint32_t list_tracks(int n, uint32_t *out)
{
	uint32_t count = 0;
	for (uint32_t i = 0; i < track_count; i++)
		if (store_mask[song_order[i]] >> n & 1)
			out[count++] = song_order[i];
	return count;
}

static uint32_t list_buffer[MAX_TRACKS];

static void draw_lists(void)
{
	draw_background(COLOR_BG_TOP);
	draw_mini_player();
	header_bar("Playlists");
	for (int n = 1; n < LIST_COUNT; n++) {
		const float y = 50 + (float)n * 72;
		const bool selected = n - 1 == a.lists.sel;
		draw_row_bg(MARGIN_X, y, a.w - 2 * MARGIN_X, 64, selected);
		char line[64];
		snprintf(line, sizeof line, "%s   (%u)", list_names[n], (unsigned)list_tracks(n, list_buffer));
		ui_text(MARGIN_X + 24, y + 12, 2, selected ? COLOR_WHITE : COLOR_SECOND, line);
	}
	draw_hints("A abrir   B voltar");
}

static void draw_tracklist(void)
{
	draw_background(COLOR_BG_TOP);
	const uint32_t count = list_tracks(a.list, list_buffer);
	if (a.list_view.sel >= (int32_t)count)
		a.list_view.sel = count ? (int32_t)count - 1 : 0;
	if (count)
		draw_track_rows(&a.list_view, list_buffer, count, MARGIN_X, CONTENT_TOP + 8, a.w - 2 * MARGIN_X, ROW_H,
			CONTENT_BOTTOM - CONTENT_TOP - 8, false, true);
	else
		ui_text_center(a.w / 2, 300, 1, COLOR_SECOND, "Vazia. Aperte Start em uma música para adicionar.");
	ui_gradient(0, 0, a.w, CONTENT_TOP, COLOR_BG, ui_alpha(COLOR_BG, 0));
	header_bar(list_names[a.list]);
	draw_mini_player();
	draw_hints("A tocar   Start opções   B voltar");
}

static void draw_settings(void)
{
	static const char *const names[SET_COUNT] = { "Aleatório", "Repetir", "Volume", "Wallpaper", "Mostrar wallpaper",
		"Animar wallpaper", "Escurecer o fundo", "Tela do player", "Crossfade", "Equalizador: graves",
		"Equalizador: médios", "Equalizador: agudos", "Desligar música em",
		"Atraso das notas (jogo)", "" };
	static const char *const repeats[] = { "não", "fila", "faixa" };
	static const char *const dims[] = { "pouco", "médio", "muito" };
	static const char *const modes[] = { "normal", "vinil", "cinema" };
	int32_t s[SET_COUNT];
	read_settings(s);
	draw_background(COLOR_BG_TOP);
	header_bar("Configurações");
	for (int i = 0; i < SET_RECORD; i++) {
		const float y = 106 + (float)i * 38;
		const bool selected = i == a.setting;
		draw_row_bg(MARGIN_X, y, a.w - 2 * MARGIN_X, 36, selected);
		ui_text(MARGIN_X + 24, y, 2, selected ? COLOR_WHITE : COLOR_SECOND, names[i]);
		char value[32];
		if (i == SET_REPEAT)
			snprintf(value, sizeof value, "%s", repeats[s[i]]);
		else if (i == SET_DIM)
			snprintf(value, sizeof value, "%s", dims[s[i]]);
		else if (i == SET_MODE)
			snprintf(value, sizeof value, "%s", modes[s[i]]);
		else if (i == SET_VOLUME)
			snprintf(value, sizeof value, "%d%%", (int)s[i]);
		else if (i == SET_FADE)
			snprintf(value, sizeof value, "%d s", (int)s[i]);
		else if (i == SET_SLEEP) {
			static const char *const times[] = { "não", "15 min", "30 min", "60 min", "90 min" };
			snprintf(value, sizeof value, "%s", times[s[i]]);
		} else if (i == SET_SYNC)
			snprintf(value, sizeof value, "%+d ms", (int)s[i]);
		else if (i >= SET_BASS) {
			snprintf(value, sizeof value, "%+d dB", (int)s[i] * 2);
			ui_rect(1040, y + 18, 144, 4, 0x40FFFFFF);
			ui_rect(1040 + (float)(s[i] + 4) * 17, y + 8, 8, 24, COLOR_LBLUE);
		} else if (i == SET_WALL)
			snprintf(value, sizeof value, "%u/%u", (unsigned)wall_number(), (unsigned)wall_count());
		else
			snprintf(value, sizeof value, "%s", s[i] ? "sim" : "não");
		ui_text(860, y, 2, COLOR_WHITE, value);
	}
	draw_hints("Cima/Baixo escolher   Esquerda/Direita mudar   B voltar");
}

static void update_lists(const Pad *pad)
{
	move(&a.lists, (pad->down ? 1 : 0) - (pad->up ? 1 : 0), LIST_COUNT - 1);
	if (pad->pressed & INPUT_GAMEPAD_A) {
		a.list = a.lists.sel + 1;
		a.list_view = (View){ 0 };
		a.list_from = S_LISTS;
		a.screen = S_TRACKLIST;
	} else if (pad->pressed & INPUT_GAMEPAD_B) {
		a.screen = S_HOME;
	}
}

static void update_tracklist(const Pad *pad)
{
	const uint32_t count = list_tracks(a.list, list_buffer);
	move(&a.list_view, (pad->down ? 1 : 0) - (pad->up ? 1 : 0), count);
	if (pad->pressed & INPUT_GAMEPAD_B)
		a.screen = a.list_from;
	else if (count && (pad->pressed & INPUT_GAMEPAD_A))
		play_list(list_buffer, count, (uint32_t)a.list_view.sel);
	else if (count && (pad->pressed & INPUT_GAMEPAD_START))
		open_popup(P_TRACK, list_buffer[a.list_view.sel]);
}

static void update_settings(const Pad *pad)
{
	a.setting = (a.setting + (pad->down ? 1 : 0) - (pad->up ? 1 : 0) + SET_RECORD) % SET_RECORD;
	if (pad->pressed & INPUT_GAMEPAD_B) {
		a.screen = a.set_back;
		return;
	}
	const int d = pad->right || (pad->pressed & INPUT_GAMEPAD_A) ? 1 : (pad->left ? -1 : 0);
	if (!d)
		return;
	int32_t s[SET_COUNT];
	read_settings(s);
	if (a.setting == SET_WALL) {
		wall_step(d);
		return;
	}
	if (a.setting == SET_VOLUME)
		s[SET_VOLUME] += d * VOLUME_STEP;
	else if (a.setting == SET_FADE)
		s[SET_FADE] = limit(s[SET_FADE] + d, 4);
	else if (a.setting == SET_SLEEP)
		s[SET_SLEEP] = (s[SET_SLEEP] + d + 5) % 5;
	else if (a.setting == SET_SYNC)
		s[SET_SYNC] += d * 20;
	else if (a.setting >= SET_BASS)
		s[a.setting] += d; // apply_settings limita
	else {
		const int options = a.setting == SET_REPEAT || a.setting == SET_DIM || a.setting == SET_MODE ? 3 : 2;
		s[a.setting] = (s[a.setting] + d + options) % options;
	}
	s[SET_WALL] = -1; // não mexer no wallpaper
	apply_settings(s);
}

static void leave_vinyl(void)
{
	if (a.vinyl_from_room) {
		a.vinyl_from_room = false;
		a.mode = 0;
		a.screen = S_ROOM;
	} else {
		a.mode = 0;
	}
}

static void update_vinyl(const Pad *pad)
{
	const float ph = vinyl_phase();
	if (pad->pressed & INPUT_GAMEPAD_Y) {
		if (a.vinyl_from_room) {
			leave_vinyl();
			return;
		}
		a.mode = current_track() >= 0 ? 2 : 0;
		return;
	}
	if (vinyl_busy())
		return;
	if (ph <= 0.0f) {
		// Caixa de discos.
		if (pad->left && a.vsel > 0)
			a.vsel--;
		if (pad->right && a.vsel + 1 < (int32_t)album_count)
			a.vsel++;
		if (pad->pressed & INPUT_GAMEPAD_A)
			vinyl_start();
		else if (pad->pressed & INPUT_GAMEPAD_B)
			leave_vinyl();
		return;
	}
	// Disco no prato.
	if ((pad->pressed & INPUT_GAMEPAD_A) && current_track() >= 0)
		player_toggle_pause();
	if (pad->pressed & INPUT_GAMEPAD_DPAD_UP) {
		if (current_track() >= 0) {
			a.vsel = (int32_t)tracks[current_track()].album_index;
			if (!player_paused())
				player_toggle_pause();
		}
		vinyl_lift();
	} else if ((pad->pressed & INPUT_GAMEPAD_START) && current_track() >= 0) {
		open_popup(P_TRACK, (uint32_t)current_track());
	} else if (pad->pressed & INPUT_GAMEPAD_B) {
		leave_vinyl();
	}
}

static void update_now(const Pad *pad)
{
	if (a.mode == 1 && album_count) {
		update_vinyl(pad);
		return;
	}
	if ((pad->pressed & INPUT_GAMEPAD_A) && current_track() >= 0)
		player_toggle_pause();
	if ((pad->pressed & INPUT_GAMEPAD_Y) && current_track() >= 0) {
		a.mode = (a.mode + 1) % 3;
		if (a.mode == 2 && current_track() < 0)
			a.mode = 0;
		if (a.mode == 1)
			vinyl_enter(true);
		return;
	}
	if (a.mode == 2 && (pad->left || pad->right))
		wall_step(pad->right ? 1 : -1);
	if (a.mode == 2 && (pad->pressed & INPUT_GAMEPAD_DPAD_DOWN) && cine_level < 2)
		cine_level++;
	if (a.mode == 2 && (pad->pressed & INPUT_GAMEPAD_DPAD_UP) && cine_level > 0)
		cine_level--;
	if (a.mode && (pad->pressed & INPUT_GAMEPAD_B) && current_track() >= 0) {
		a.mode = 0;
		return;
	}
	if ((pad->pressed & INPUT_GAMEPAD_START) && current_track() >= 0) {
		open_popup(P_TRACK, (uint32_t)current_track());
	} else if (pad->pressed & INPUT_GAMEPAD_B) {
		a.screen = a.back;
	}
}

static void radio_search_changed(void)
{
	a.radio = (View){ 0 };
	a.radio_tune_wait = 0;
	radio_rebuild();
}

static void radio_kb_type(char c)
{
	const size_t length = strlen(a.radio_search);
	if (length + 1 < sizeof a.radio_search) {
		a.radio_search[length] = c;
		a.radio_search[length + 1] = 0;
		radio_search_changed();
	}
}

static void radio_kb_erase(void)
{
	const size_t length = strlen(a.radio_search);
	if (length > 0) {
		a.radio_search[length - 1] = 0;
		radio_search_changed();
	}
}

static void update_radio_kb(const Pad *pad)
{
	int sel = a.radio_kb_sel;
	if (sel < RKB_LETTERS) {
		int r = sel / RKB_COLS;
		int c = sel % RKB_COLS;
		bool bottom = false;
		if (pad->left)
			c = (c + RKB_COLS - 1) % RKB_COLS;
		if (pad->right)
			c = (c + 1) % RKB_COLS;
		if (pad->up) {
			if (r == 0)
				bottom = true;
			else
				r--;
		}
		if (pad->down) {
			if (r == RKB_ROWS - 1)
				bottom = true;
			else
				r++;
		}
		sel = bottom ? RKB_LETTERS + c / 3 : r * RKB_COLS + c;
	} else {
		int b = sel - RKB_LETTERS;
		if (pad->left)
			b = (b + 3) % 4;
		if (pad->right)
			b = (b + 1) % 4;
		if (pad->up)
			sel = (RKB_ROWS - 1) * RKB_COLS + b * 3 + 1;
		else if (pad->down)
			sel = b * 3 + 1;
		else
			sel = RKB_LETTERS + b;
	}
	a.radio_kb_sel = sel;
	if (pad->pressed & INPUT_GAMEPAD_A) {
		if (sel < RKB_LETTERS) {
			radio_kb_type(rkb_keys[sel]);
		} else {
			switch (sel - RKB_LETTERS) {
			case 0:
				radio_kb_type(' ');
				break;
			case 1:
				radio_kb_erase();
				break;
			case 2:
				a.radio_search[0] = 0;
				radio_search_changed();
				break;
			default:
				a.radio_kb = false;
				break;
			}
		}
	} else if (pad->pressed & INPUT_GAMEPAD_Y) {
		radio_kb_erase();
	} else if (pad->pressed & (INPUT_GAMEPAD_B | INPUT_GAMEPAD_START)) {
		a.radio_kb = false;
	}
}

static void radio_volume(int dir)
{
	const uint32_t v = player_volume();
	player_set_volume(dir > 0 ? v + VOLUME_STEP : (v >= VOLUME_STEP ? v - VOLUME_STEP : 0));
	char text[32];
	snprintf(text, sizeof text, "Volume %u%%", (unsigned)player_volume());
	say(text);
}

// Sintonizar: anda pela lista e só conecta quando o botão para (meio segundo), para não abrir uma conexão por clique.
static void radio_tune(int32_t delta)
{
	if (a.radio_n == 0)
		return;
	a.radio.sel = (a.radio.sel + delta + (int32_t)a.radio_n) % (int32_t)a.radio_n;
	a.radio_tune_wait = 24;
}

static void update_radio(const Pad *pad)
{
	if (a.radio_kb) {
		update_radio_kb(pad);
		return;
	}
	if (a.radio_tune_wait && --a.radio_tune_wait == 0 && a.radio_n) {
		const uint32_t index = a.radio_list[a.radio.sel];
		if (player_radio() != (int32_t)index)
			radio_play(index);
	}
	if (pad->pressed & INPUT_GAMEPAD_START) {
		a.radio_kb = true;
		return;
	}
	if (pad->pressed & INPUT_GAMEPAD_Y) {
		a.radio_mode = !a.radio_mode;
		return;
	}
	if (a.radio_mode) {
		if (pad->left)
			radio_tune(-1);
		if (pad->right)
			radio_tune(1);
		if (pad->up)
			radio_volume(1);
		if (pad->down)
			radio_volume(-1);
		if (pad->pressed & INPUT_GAMEPAD_LEFT_SHOULDER)
			radio_set_cat(-1);
		if (pad->pressed & INPUT_GAMEPAD_RIGHT_SHOULDER)
			radio_set_cat(1);
		if ((pad->pressed & INPUT_GAMEPAD_A) && a.radio_n) {
			const uint32_t index = a.radio_list[a.radio.sel];
			a.radio_tune_wait = 0;
			if (player_radio() != (int32_t)index || player_radio_state() == 3)
				radio_play(index);
			else
				player_toggle_pause();
		} else if (pad->pressed & INPUT_GAMEPAD_B) {
			a.radio_mode = false;
		}
		return;
	}
	if (pad->down)
		move(&a.radio, 1, a.radio_n);
	if (pad->up)
		move(&a.radio, -1, a.radio_n);
	if (pad->left || pad->right)
		radio_set_cat(pad->right ? 1 : -1);
	if ((pad->pressed & INPUT_GAMEPAD_A) && a.radio_n) {
		const uint32_t index = a.radio_list[a.radio.sel];
		if (player_radio() == (int32_t)index && player_radio_state() == 2) {
			a.back = S_RADIO;
			a.screen = S_NOW;
		} else {
			radio_play(index);
		}
	} else if (pad->pressed & INPUT_GAMEPAD_B) {
		a.screen = S_HOME;
	}
}

static void update_radio_now(const Pad *pad)
{
	if (pad->pressed & INPUT_GAMEPAD_A) {
		if (player_radio_state() == 3)
			radio_play((uint32_t)player_radio());
		else
			player_toggle_pause();
	} else if (pad->pressed & INPUT_GAMEPAD_B) {
		a.screen = a.back;
	}
}

// Sai do jogo de ritmo do quarto: pausa a música e roda a animação de guardar a guitarra.
static void leave_game_room(void)
{
	if (!player_paused())
		player_toggle_pause();
	a.game_room = false;
	game_set_veil(false);
	room_guitar_put();
	a.screen = S_ROOM;
}

static void room_tv_off(void)
{
	if (!a.room_tv)
		return;
	a.room_tv = false;
	tv_close();
	a.queue_pos = -1;
}

static void update(const Pad *pad)
{
	if (a.popup != P_NONE) {
		update_popup(pad);
		return;
	}
	if (a.screen == S_TV) {
		const TvPad tp = { pad->up, pad->down, (pad->pressed & INPUT_GAMEPAD_A) != 0, (pad->pressed & INPUT_GAMEPAD_B) != 0,
			(pad->pressed & INPUT_GAMEPAD_Y) != 0 };
		if (tv_update(&tp)) {
			tv_close();
			a.queue_pos = -1; // a música anterior foi interrompida pelo áudio da TV
			room_close();
			a.screen = S_MODE;
		}
		if (pad->lt || pad->rt) {
			const uint32_t v = player_volume();
			player_set_volume(pad->rt ? v + VOLUME_STEP : (v >= VOLUME_STEP ? v - VOLUME_STEP : 0));
		}
		return;
	}
	if (a.screen == S_ROOM) {
		const uint32_t b = pad->buttons;
		RoomPad rp = { .move = stick_add((b & INPUT_GAMEPAD_DPAD_UP ? 1.0f : 0.0f) - (b & INPUT_GAMEPAD_DPAD_DOWN ? 1.0f : 0.0f), pad->ly),
			.strafe = stick_add((b & INPUT_GAMEPAD_RIGHT_SHOULDER ? 1.0f : 0.0f) - (b & INPUT_GAMEPAD_LEFT_SHOULDER ? 1.0f : 0.0f), pad->lx),
			.turn = stick_add((b & INPUT_GAMEPAD_DPAD_RIGHT ? 1.0f : 0.0f) - (b & INPUT_GAMEPAD_DPAD_LEFT ? 1.0f : 0.0f), pad->rx),
			.look = stick_add((pad->held & 1u ? 1.0f : 0.0f) - (pad->held & 8u ? 1.0f : 0.0f), pad->ry), .up = pad->up, .down = pad->down, .left = pad->left, .right = pad->right,
			.rotate = (b & INPUT_GAMEPAD_RIGHT_SHOULDER ? 1.0f : 0.0f) - (b & INPUT_GAMEPAD_LEFT_SHOULDER ? 1.0f : 0.0f), .strafe_stick = pad->lx,
			.gas = (pad->held & 8u ? 1.0f : 0.0f) - (pad->held & 1u ? 1.0f : 0.0f),
			.a = (pad->pressed & INPUT_GAMEPAD_A) != 0, .y = (pad->pressed & INPUT_GAMEPAD_Y) != 0,
			.menu = (pad->pressed & (INPUT_GAMEPAD_B | INPUT_GAMEPAD_START)) != 0 };
		room_set_albums(album_count, room_album);
		const int steps = room_steps();
		bool closing = room_update(&rp);
		for (int i = 1; i < steps && !closing; i++) { // quadro atrasado: repõe os passos, sem repetir apertos
			rp.a = rp.y = rp.menu = rp.up = rp.down = rp.left = rp.right = false;
			closing = room_update(&rp);
		}
		if (room_radio_opened()) { // chegou ao rádio: monta a lista e liga o modo rádio
			a.radio_kb = false;
			radio_rebuild();
			a.radio_mode = true;
		}
		int radio_touch = 0;
		if (room_radio_active()) { // volume, sintonia, banda e A são os do modo rádio; B volta ao quarto
			Pad rp2 = *pad;
			rp2.pressed &= ~(uint32_t)(INPUT_GAMEPAD_Y | INPUT_GAMEPAD_START | INPUT_GAMEPAD_B);
			update_radio(&rp2);
			radio_touch = (pad->up || pad->down) ? 1 : ((pad->left || pad->right) ? 2 : 0);
		}
		{ // estado do rádio para o aparelho 3D e o painel
			const Station *const st = a.radio_n ? radio_get(a.radio_list[a.radio.sel]) : NULL;
			const uint32_t rstate = player_radio_state();
			const bool rplaying = player_radio() >= 0;
			char info[64] = "";
			if (st)
				snprintf(info, sizeof info, "%s  ·  %s", st->genre, st->city);
			room_set_radio(st ? st->name : "", info, (int)player_volume(), a.radio_n > 1 ? (float)a.radio.sel / (float)(a.radio_n - 1) : 0.5f,
				rplaying && rstate == 2 && !player_paused(), a.radio_tune_wait > 0 || (rplaying && rstate == 1), (int)a.radio.sel, (int)a.radio_n, radio_touch);
		}
		if (room_vinyl_started()) {
			room_tv_off();
			if (current_track() >= 0 && !player_paused())
				player_toggle_pause();
		}
		if (room_guitar_ready()) { // guitarra pronta: começa o jogo de ritmo com o quarto de fundo
			game_players = 1;
			a.game_room = true;
			game_set_veil(true);
			start_game();
			if (a.screen != S_GAME) { // biblioteca vazia: guarda a guitarra
				a.game_room = false;
				game_set_veil(false);
				room_guitar_put();
			}
		}
		if (closing) {
			room_close();
			a.screen = S_MODE;
		} else if (room_tv_requested()) {
			if (a.room_tv) {
				sfx_play(SFX_TV_OFF);
				room_tv_off();
			} else if (tv_room_start()) {
				sfx_play(SFX_TV_ON);
				a.room_tv = true;
				a.queue_pos = -1; // o áudio da TV substitui a música
			} else {
				say("TV sem episódios em tv/videos (ou sem memória)");
			}
		}
		if (a.screen == S_ROOM && a.room_tv && !tv_room_update()) {
			room_tv_off();
			say("A TV não conseguiu tocar");
		}
		if (a.screen != S_ROOM)
			room_tv_off();
		room_set_tv(a.room_tv, a.room_tv ? tv_frame() : NULL);
		room_set_tv_bars(a.room_tv && tv_room_bars());
		return;
	}
	if (a.screen == S_GAME) {
		if (a.game_room) { // o quarto anima (guitarra na mão) e o jogo desenha por cima
			static const RoomPad none = { 0 };
			room_update(&none);
			room_set_guitar(pad->held, pad->frets != 0);
		} else if (pad->left || pad->right) {
			wall_step(pad->right ? 1 : -1);
		}
		const GameInput in[2] = { { pad->frets, pad->held, (pad->pressed & INPUT_GAMEPAD_Y) != 0, (pad->pressed & INPUT_GAMEPAD_START) != 0 },
			game_in2 };
		if (!game_update(in)) {
			if (pad->pressed & INPUT_GAMEPAD_A)
				start_game();
			else if (pad->pressed & INPUT_GAMEPAD_Y) {
				if (a.game_room)
					leave_game_room();
				else
					a.screen = S_GAMESETUP;
			}
		}
		return;
	}
	if (a.screen == S_GAMESETUP) {
		update_game_setup(pad);
		return;
	}
	if (a.screen == S_RADIO)
		update_radio(pad);
	else if (a.screen == S_LISTS)
		update_lists(pad);
	else if (a.screen == S_TRACKLIST)
		update_tracklist(pad);
	else if (a.screen == S_SETTINGS)
		update_settings(pad);
	else if (a.screen == S_MODE)
		update_mode(pad);
	else if (a.screen == S_ADMIN)
		update_admin(pad);
	else if (a.screen == S_HOME)
		update_home(pad);
	else if (a.screen == S_FLOW)
		update_flow(pad);
	else if (a.screen == S_LIB) {
		const bool filtered = a.tab == T_ALBUMS && a.filter >= 0;
		a.detail_from = S_LIB;
		if ((pad->pressed & INPUT_GAMEPAD_B) && !filtered)
			a.screen = S_HOME;
		else
			update_library(pad);
	}
	else if (a.screen == S_ALBUM)
		update_detail(pad);
	else if (player_radio() >= 0)
		update_radio_now(pad);
	else
		update_now(pad);
	if (player_radio() >= 0) {
		if (!(a.screen == S_RADIO && (a.radio_mode || a.radio_kb))) {
			if (pad->pressed & INPUT_GAMEPAD_RIGHT_SHOULDER)
				radio_step(1);
			if (pad->pressed & INPUT_GAMEPAD_LEFT_SHOULDER)
				radio_step(-1);
		}
	} else {
		if (pad->pressed & INPUT_GAMEPAD_RIGHT_SHOULDER)
			go_next();
		if (pad->pressed & INPUT_GAMEPAD_LEFT_SHOULDER)
			go_prev();
	}
	if (pad->lt || pad->rt) {
		const uint32_t v = player_volume();
		player_set_volume(pad->rt ? v + VOLUME_STEP : (v >= VOLUME_STEP ? v - VOLUME_STEP : 0));
		char text[32];
		snprintf(text, sizeof text, "Volume %u%%", (unsigned)player_volume());
		say(text);
	}
	// Acabou a faixa e o anel esvaziou: a próxima.
	const bool has_next = a.repeat || (a.shuffle && a.queue_len > 1) || (uint32_t)(a.queue_pos + 1) < a.queue_len;
	if (current_track() >= 0 && player_finished(has_next)) {
		a.fading = a.fade > 0 && has_next;
		if (a.repeat == 2)
			play_at(a.queue_pos);
		else if (a.repeat == 1 && !a.shuffle && (uint32_t)a.queue_pos + 1 >= a.queue_len)
			play_at(0);
		else
			go_next();
		a.fading = false;
	}
}

// A abertura: boot de PC antigo, tela de tubo ligando, disco girando, logo com equalizador e fade para o menu.
static void draw_intro(void)
{
	const float t = (float)a.intro, cx = a.w / 2;
	const float keep = 1.0f - clampf((t - 270.0f) / 60.0f, 0.0f, 1.0f);
	const uint32_t al = (uint32_t)(keep * 255.0f);
	if (t < 110.0f) { // preto, texto de boot e a tela de tubo acendendo
		ui_rect(0, 0, a.w, a.h, 0xFF000000);
		static const char *const boot[5] = { "XPLAYER BIOS v2000.1", "CPU: XENON 3.2GHZ ........ OK", "MEMORIA: 512 MB ........... OK",
			"DISCO: HDD1 ............... OK", "CARREGANDO MY ROOM 2000s" };
		for (int i = 0; i < 5; i++) {
			const int n = (int)((t - (float)i * 11.0f) * 2.5f);
			if (n <= 0)
				continue;
			char row[48];
			const int len = (int)strlen(boot[i]);
			snprintf(row, sizeof row, "%.*s%s", n < len ? n : len, boot[i], n < len && (a.frame / 6) % 2 ? "_" : "");
			ui_text(60, 60 + (float)i * 28, 1, 0xFF50E070, row);
		}
		if (t > 70.0f) {
			const float p = clampf((t - 70.0f) / 14.0f, 0.0f, 1.0f), q = clampf((t - 84.0f) / 26.0f, 0.0f, 1.0f);
			const float hh = 3.0f + q * q * (a.h - 3.0f);
			ui_rect(0, 0, a.w, a.h, ui_alpha(0xFF000000, (uint32_t)(clampf((t - 80.0f) / 8.0f, 0, 1) * 255.0f)));
			ui_rect(cx - a.w * 0.5f * p, a.h / 2 - hh / 2, a.w * p, hh, 0xFFE8F4FF);
		}
		return;
	}
	ui_gradient(0, 0, a.w, a.h, ui_alpha(0xFF0C2A5A, al), ui_alpha(0xFF020610, al));
	for (int i = 0; i < 12; i++) { // chão em perspectiva andando
		const float f = fmodf((float)i / 12.0f + t * 0.004f, 1.0f), y = a.h * 0.62f + f * f * a.h * 0.38f;
		ui_rect(0, y, a.w, 2, ui_alpha(0xFF2FA8F0, (uint32_t)(f * 90.0f * keep)));
	}
	const float flash = 1.0f - clampf((t - 110.0f) / 20.0f, 0.0f, 1.0f); // brilho de quando a tela acende
	if (flash > 0.0f)
		ui_rect(0, 0, a.w, a.h, ui_alpha(0xFFE8F4FF, (uint32_t)(flash * 200.0f)));
	for (int i = 0; i < 32; i++) { // equalizador
		const float v = 0.5f + 0.5f * sinf(t * 0.11f + (float)i * 0.7f), v2 = 0.5f + 0.5f * sinf(t * 0.05f + (float)i * 0.3f);
		const float bh = (16.0f + 70.0f * v * v2) * clampf((t - 130.0f) / 30.0f, 0.0f, 1.0f);
		ui_rect(cx - 352 + (float)i * 22, a.h - 40 - bh, 16, bh, ui_alpha(ui_mix(0xFF2FA8F0, 0xFFB46CF0, (float)i / 31.0f), (uint32_t)(220.0f * keep)));
	}
	const float dp = clampf((t - 115.0f) / 30.0f, 0.0f, 1.0f), dy = 230.0f - (1.0f - dp) * 300.0f; // disco cai e gira
	round_rect(cx - 104, dy - 104, 208, 208, 104, ui_alpha(0xFF2C2C38, al), ui_alpha(0xFF0C0C12, al));
	for (int r = 0; r < 4; r++)
		round_rect(cx - 92 + (float)r * 12, dy - 92 + (float)r * 12, 184 - (float)r * 24, 184 - (float)r * 24, 92 - (float)r * 12, ui_alpha(0xFF1C1C26, al), ui_alpha(0xFF12121A, al));
	round_rect(cx - 38, dy - 38, 76, 76, 38, ui_alpha(0xFF3AAEF4, al), ui_alpha(0xFF0F62BE, al));
	round_rect(cx - 6, dy - 6, 12, 12, 6, ui_alpha(0xFF050508, al), ui_alpha(0xFF050508, al));
	round_rect(cx + 72.0f * cosf(t * 0.12f) - 7, dy + 72.0f * sinf(t * 0.12f) - 7, 14, 14, 7, ui_alpha(0xFFFFFFFF, (uint32_t)(150.0f * keep)), ui_alpha(0xFFFFFFFF, (uint32_t)(30.0f * keep)));
	const char *const word = "XPLAYER";
	const float adv = ui_text_width(6, word) / 7.0f, x0 = cx - adv * 3.5f;
	for (int i = 0; i < 7; i++) { // letras caem uma a uma
		const float p = clampf((t - 140.0f - (float)i * 6.0f) / 18.0f, 0.0f, 1.0f), off = (1.0f - p) * (1.0f - p) * -220.0f;
		const char ch[2] = { word[i], 0 };
		const uint32_t k = (uint32_t)(p * 255.0f * keep);
		ui_text(x0 + (float)i * adv + 4, 372 + off + 4, 6, ui_alpha(0xFF0F62BE, k), ch);
		ui_text(x0 + (float)i * adv, 372 + off, 6, ui_alpha(0xFFF4F8FF, k), ch);
	}
	const float k2 = clampf((t - 195.0f) / 25.0f, 0.0f, 1.0f) * keep, k3 = clampf((t - 215.0f) / 25.0f, 0.0f, 1.0f) * keep;
	spaced(cx, 458, 1, ui_alpha(0xFFD8E4F8, (uint32_t)(k2 * 255.0f)), "SUA MÚSICA NO XBOX 360", 6, true);
	spaced(cx, 490, 2, ui_alpha(0xFF2FA8F0, (uint32_t)(k3 * 255.0f)), "MY ROOM 2000s", 10, true);
	ui_text_center(cx, 540, 1, ui_alpha(0xFF8C9CB8, (uint32_t)(k3 * 200.0f * (0.6f + 0.4f * sinf(t * 0.15f)))), "A  pular");
}

static void draw_exit_hint(uint32_t held)
{
	if (held < 15)
		return;
	const float w = 360;
	const float x = (a.w - w) / 2;
	glass(x - 20, 500, w + 40, 62, 18, 0xF0226CC0, 0xF0262626, 0xFFD6D6D6);
	ui_text_center(a.w / 2, 512, 1, COLOR_WHITE, "Segure Back para sair");
	draw_progress(x, 546, w, (float)held / EXIT_HOLD_FRAMES, COLOR_LBLUE);
}

void app_run(uint32_t width, uint32_t height)
{
	memset(&a, 0, sizeof a);
	a.w = (float)width;
	a.h = (float)height;
	a.filter = -1;
	a.screen = S_MODE;
	a.queue_pos = -1;
	a.last_sel = -1;
	a.shown = malloc(MAX_ALBUMS * sizeof *a.shown);
	if (!a.shown)
		return;

	HANDLE scanner = 0;
	if (!NT_SUCCESS(xsdk_thread_create_on(&scanner, 128 * 1024, library_thread, NULL, 4))) {
		xsdk_log_write("xplayer: thread da biblioteca falhou");
		return;
	}
	bool library_started = false;
	wall_open();
	radio_load();
	a.show_wall = true;
	a.animate = true;
	a.dim = 1;
	memset(store_mask, 0, sizeof store_mask);
	uint32_t last_buttons = 0;
	uint32_t up_held = 0;
	uint32_t down_held = 0;
	uint32_t left_held = 0;
	uint32_t right_held = 0;
	uint32_t lt_held = 0;
	uint32_t rt_held = 0;
	uint32_t back_held = 0;
	uint32_t last_result = ERROR_SUCCESS;

	for (;; a.frame++) {
		INPUT_STATE input = { 0 };
		const uint32_t result = XamInputGetState(0, 0, &input);
		if (result != last_result)
			xsdk_log_write("xplayer: XamInputGetState devolveu 0x%08X", (unsigned)result);
		last_result = result;
		if (result != ERROR_SUCCESS)
			input = (INPUT_STATE){ 0 };
		{
			static uint32_t last2;
			static bool lt2_was, rt2_was;
			INPUT_STATE in2 = { 0 };
			pad2_ok = XamInputGetState(1, 0, &in2) == ERROR_SUCCESS;
			if (!pad2_ok)
				in2 = (INPUT_STATE){ 0 };
			const uint32_t b2 = in2.gamepad.buttons;
			const uint32_t p2 = b2 & ~last2;
			last2 = b2;
			const bool l2 = in2.gamepad.left_trigger > TRIGGER_THRESHOLD;
			const bool r2 = in2.gamepad.right_trigger > TRIGGER_THRESHOLD;
			game_in2.frets = (l2 && !lt2_was ? 1u : 0u) | (p2 & INPUT_GAMEPAD_LEFT_SHOULDER ? 2u : 0u)
				| (p2 & INPUT_GAMEPAD_RIGHT_SHOULDER ? 4u : 0u) | (r2 && !rt2_was ? 8u : 0u) | (p2 & INPUT_GAMEPAD_A ? 16u : 0u);
			game_in2.held = (l2 ? 1u : 0u) | (b2 & INPUT_GAMEPAD_LEFT_SHOULDER ? 2u : 0u) | (b2 & INPUT_GAMEPAD_RIGHT_SHOULDER ? 4u : 0u)
				| (r2 ? 8u : 0u) | (b2 & INPUT_GAMEPAD_A ? 16u : 0u);
			game_in2.star = (p2 & INPUT_GAMEPAD_Y) != 0;
			game_in2.pause = false;
			lt2_was = l2;
			rt2_was = r2;
		}
		const uint32_t buttons = input.gamepad.buttons;
		Pad pad = { .pressed = buttons & ~last_buttons, .buttons = buttons };
		last_buttons = buttons;
		static bool lt_was, rt_was;
		const bool lt_now = input.gamepad.left_trigger > TRIGGER_THRESHOLD;
		const bool rt_now = input.gamepad.right_trigger > TRIGGER_THRESHOLD;
		pad.frets = (lt_now && !lt_was ? 1u : 0u) | (pad.pressed & INPUT_GAMEPAD_LEFT_SHOULDER ? 2u : 0u)
			| (pad.pressed & INPUT_GAMEPAD_RIGHT_SHOULDER ? 4u : 0u) | (rt_now && !rt_was ? 8u : 0u)
			| (pad.pressed & INPUT_GAMEPAD_A ? 16u : 0u);
		pad.held = (lt_now ? 1u : 0u) | (buttons & INPUT_GAMEPAD_LEFT_SHOULDER ? 2u : 0u)
			| (buttons & INPUT_GAMEPAD_RIGHT_SHOULDER ? 4u : 0u) | (rt_now ? 8u : 0u) | (buttons & INPUT_GAMEPAD_A ? 16u : 0u);
		lt_was = lt_now;
		rt_was = rt_now;
		pad.up = repeat(&up_held, buttons & INPUT_GAMEPAD_DPAD_UP);
		pad.down = repeat(&down_held, buttons & INPUT_GAMEPAD_DPAD_DOWN);
		pad.left = repeat(&left_held, buttons & INPUT_GAMEPAD_DPAD_LEFT);
		pad.right = repeat(&right_held, buttons & INPUT_GAMEPAD_DPAD_RIGHT);
		pad.lt = repeat(&lt_held, input.gamepad.left_trigger > TRIGGER_THRESHOLD);
		pad.rt = repeat(&rt_held, input.gamepad.right_trigger > TRIGGER_THRESHOLD);
		pad.lx = stick_value(input.gamepad.thumb_lx);
		pad.ly = stick_value(input.gamepad.thumb_ly);
		pad.rx = stick_value(input.gamepad.thumb_rx);
		pad.ry = stick_value(input.gamepad.thumb_ry);

		// Back: um toque abre ou fecha Reproduzindo agora; segurar sai.
		if (buttons & INPUT_GAMEPAD_BACK) {
			back_held++;
			if (back_held >= EXIT_HOLD_FRAMES)
				break;
		} else if (back_held > 0) {
			if (library_ready() && a.popup == P_NONE) {
				if (a.screen == S_TV || a.screen == S_ROOM) {
					// Na TV o B sai; o toque em Back não faz nada.
				} else if (a.screen == S_GAME) {
					if (a.game_room) {
						leave_game_room();
					} else {
						if (player_paused())
							player_toggle_pause();
						a.screen = S_HOME;
					}
				} else if (a.screen == S_NOW) {
					if (a.vinyl_from_room)
						leave_vinyl();
					else
						a.screen = a.back;
				} else {
					a.back = a.screen;
					a.screen = S_NOW;
				}
			}
			back_held = 0;
		}

		if (!library_started && library_ready()) {
			thread_join(scanner, "da biblioteca");
			library_started = true;
			rebuild_shown();
			read_settings(a.saved);
			store_load(a.saved);
			a.saved[SET_SLEEP] = 0; // o temporizador não volta sozinho
			apply_settings(a.saved);
			read_settings(a.saved);
			xsdk_log_write("xplayer: %u faixas, %u álbuns, %u artistas", (unsigned)track_count, (unsigned)album_count,
				(unsigned)artist_count);
			if (!covers_open())
				xsdk_log_write("xplayer: sem capas");
		}
		a.idle = buttons ? 0 : a.idle + 1;
		wall_update(a.animate && a.screen != S_TV && a.screen != S_ROOM); // na TV o wallpaper para de decodificar
		if (a.intro < INTRO_FRAMES) {
			if (pad.pressed & (INPUT_GAMEPAD_A | INPUT_GAMEPAD_START))
				a.intro = a.intro < 270 ? 270 : a.intro;
			a.intro++;
			pad = (Pad){ 0 };
		}
		if (library_started) {
			update(&pad);
			covers_update(a.frame);
			// O realce da seleção cresce a cada troca.
			const View *const v = a.screen == S_ALBUM ? &a.detail : &a.view[a.tab];
			const int32_t key = (int32_t)a.screen * 100000 + (int32_t)a.tab * 10000 + v->sel;
			if (key != a.last_sel) {
				a.last_sel = key;
				a.pop = 0;
			}
			a.pop += (1.0f - a.pop) * 0.3f;
			if (a.sleep_frames && --a.sleep_frames == 0) {
				a.sleep = 0;
				if ((current_track() >= 0 || player_radio() >= 0) && !player_paused())
					player_toggle_pause();
				say("Temporizador: música pausada");
			}
			if (a.screen == S_GAME && (int32_t)game_score() > a.record)
				a.record = (int32_t)game_score();
			// Salva 1 s depois da última mudança.
			int32_t now[SET_COUNT];
			read_settings(now);
			if (memcmp(now, a.saved, sizeof now) != 0) {
				memcpy(a.saved, now, sizeof now);
				a.save_in = 60;
			}
			if (a.save_in && a.screen != S_GAME && --a.save_in == 0 && !store_save(a.saved))
				say("Não consegui salvar");
			vinyl_update(current_track() >= 0 && !player_paused());
			if (a.screen == S_ROOM)
				room_set_music(current_track() >= 0 && !player_paused(),
					current_track() >= 0 ? (int32_t)tracks[current_track()].album_index : -1, play_fraction());
			if (vinyl_take_placed() && album_count)
				play_album((uint32_t)a.vsel, false);
			if (a.screen == S_ROOM && room_jukebox_request() && library_ready() && track_count) // Jukebox
				play_list(song_order, track_count, (a.frame_juke += 7919u) % track_count);
			const char *const song = a.screen == S_ROOM ? room_song_request() : NULL;
			if (song && library_ready()) {
				const int32_t cur = current_track();
				if (!song[0]) { // fechou o Switch: pausa só se for música do jogo
					if (cur >= 0 && strstr(tracks[cur].path, "Elyndra/") && !player_paused())
						player_toggle_pause();
				} else {
					for (uint32_t i = hidden_first; i < hidden_first + hidden_count; i++)
						if (strstr(tracks[i].path, song)) {
							play_list(&i, 1, 0);
							break;
						}
				}
			}
			const int32_t from_room = a.screen == S_ROOM ? room_vinyl_placed() : -1;
			if (from_room >= 0 && (uint32_t)from_room < album_count) {
				const int32_t cur = current_track();
				if (cur >= 0 && tracks[cur].album_index == (uint32_t)from_room && player_paused())
					player_toggle_pause(); // a agulha voltou: continua de onde parou
				else
					play_album((uint32_t)from_room, false);
			}
			static uint32_t radio_was;
			const uint32_t radio_now = player_radio() >= 0 ? player_radio_state() : 0;
			if (radio_now == 3 && radio_was != 3) {
				const Station *const bad = radio_get((uint32_t)player_radio());
				if (bad && bad->dead)
					say("Sem http/MP3: rádio tirada da lista");
				else
					say(radio_error()[0] ? radio_error() : "A rádio caiu");
			}
			radio_was = radio_now;
			static uint32_t dead_seen;
			if (radio_dead_count() != dead_seen) {
				dead_seen = radio_dead_count();
				radio_rebuild();
			}
		}

		uint32_t address;
		const NTSTATUS status = xsdk_present_begin(&address, BEGIN_TIMEOUT_MS);
		if (!NT_SUCCESS(status)) {
			xsdk_log_write("xplayer: xsdk_present_begin falhou: 0x%08X", (unsigned)status);
			break;
		}
		ui_begin();
		if (!library_started)
			draw_loading();
		else if (a.screen == S_TV)
			tv_draw(a.w, a.h);
		else if (a.screen == S_ROOM)
			room_draw(a.w, a.h);
		else if (a.screen == S_NOW && a.mode == 1 && album_count)
			draw_vinyl();
		else if (a.screen == S_NOW && a.mode == 2 && current_track() >= 0)
			draw_cinema();
		else if (a.screen == S_GAME && current_track() >= 0) {
			if (a.game_room)
				room_draw(a.w, a.h);
			else
				draw_game_background();
			char name[96];
			fit(name, sizeof name, tracks[current_track()].title, 22);
			game_draw(name);
			char record[48];
			snprintf(record, sizeof record, "Recorde %d", (int)a.record);
			if (game_players == 1)
				ui_text(1040, 40, 1, COLOR_SECOND, record);
		} else if (a.screen == S_RADIO) {
			if (a.radio_mode)
				draw_radio_receiver();
			else
				draw_radio();
		} else if (a.screen == S_NOW && player_radio() >= 0)
			draw_radio_now();
		else if (a.screen == S_LISTS)
			draw_lists();
		else if (a.screen == S_TRACKLIST)
			draw_tracklist();
		else if (a.screen == S_GAMESETUP)
			draw_game_setup();
		else if (a.screen == S_SETTINGS)
			draw_settings();
		else if (a.screen == S_MODE)
			draw_mode();
		else if (a.screen == S_ADMIN)
			draw_admin();
		else if (a.screen == S_HOME)
			draw_home();
		else if (a.screen == S_FLOW)
			draw_flow();
		else if (a.screen == S_NOW)
			draw_now_playing();
		else if (a.screen == S_ALBUM)
			draw_album_detail();
		else
			draw_library();
		if (library_started) {
			draw_toast();
			draw_popup();
		}
		if (a.intro < INTRO_FRAMES)
			draw_intro();
		draw_exit_hint(back_held);
		ui_end(address, COLOR_CLEAR);
		xsdk_present_end();
	}
	if (!library_started)
		thread_join(scanner, "da biblioteca");
	else {
		if (a.save_in)
			(void)store_save(a.saved);
		(void)xsdk_gpu_wait(xsdk_gpu_fence(), 1000);
		covers_close();
	}
	(void)xsdk_gpu_wait(xsdk_gpu_fence(), 1000);
	tv_close();
	room_close();
	wall_close();
	free(a.shown);
}
