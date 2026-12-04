// Elyndra (prólogo) no Nintendo Switch do quarto. Versão reduzida em C do jogo em HTML (W7NNON).
#include "elyndra_text.h"
#include "elyndra_boss.h"

static bool ely_story; // false: chefes; true: prólogo

#define ELY_N(a) ((int)(sizeof(a) / sizeof(a)[0]))
// Etapas pares são falas; WALK, DODGE1 e DODGE2 são jogadas.
enum { E_KIDNAP, E_MEET, E_WALK, E_LESSON, E_DODGE1, E_MID, E_DODGE2, E_END, E_FIN };
static struct { int st, line, t, hp, got; float chars, x, y, bx[8], by[8], vx[8]; } ely;

static void ely_go(int st)
{
	ely.st = st;
	ely.line = ely.t = ely.got = 0;
	ely.chars = 0.0f;
	ely.x = ely.y = 0.5f;
	ely.hp = 20;
	for (int i = 0; i < 8; i++) {
		ely.bx[i] = (float)(i * 37 % 100) / 100.0f;
		ely.by[i] = -0.15f * (float)i;
		ely.vx[i] = (float)(i % 3 - 1) * 0.002f;
	}
}

static const ElyLine *ely_script(int *n)
{
	switch (ely.st) {
	case E_KIDNAP: *n = ELY_N(ely_p0); return ely_p0;
	case E_MEET: *n = ELY_N(ely_p1); return ely_p1;
	case E_LESSON: *n = ELY_N(ely_p2); return ely_p2;
	case E_MID: *n = ELY_N(ely_p3); return ely_p3;
	case E_END: *n = ELY_N(ely_p4); return ely_p4;
	default: *n = 0; return NULL;
	}
}

static void ely_update(const RoomPad *p)
{
	int n;
	const ElyLine *const s = ely_script(&n);
	if (!ely_story) {
		if (eb.st == EB_SELECT && p->y)
			ely_story = true, ely_go(E_KIDNAP), eb_music(0);
		else
			eb_update(p);
		return;
	}
	ely.t++;
	if (s) {
		ely.chars += 0.8f;
		if (p->a) {
			if (ely.chars < (float)strlen(s[ely.line].text)) {
				ely.chars = 1000.0f;
			} else if (++ely.line >= n) {
				ely_go(ely.st + 1);
			} else {
				ely.chars = 0.0f;
			}
		}
		return;
	}
	if (ely.st == E_FIN) {
		if (p->a)
			ely_go(E_KIDNAP);
		return;
	}
	ely.x = clampf(ely.x + p->strafe * 0.014f, 0.03f, 0.97f);
	ely.y = clampf(ely.y - p->move * 0.018f, 0.04f, 0.96f);
	if (ely.st == E_WALK) {
		static const float px[3] = { 0.15f, 0.85f, 0.5f }, py[3] = { 0.25f, 0.4f, 0.85f };
		if (fabsf(ely.x - px[ely.got]) < 0.06f && fabsf(ely.y - py[ely.got]) < 0.08f) {
			sfx_play(SFX_PICK);
			if (ely.got == 2)
				ely_go(E_LESSON);
			else
				ely.got++;
		}
		return;
	}
	for (int i = 0; i < 8; i++) { // desviar das sementes
		ely.by[i] += ely.st == E_DODGE2 ? 0.011f : 0.008f;
		ely.bx[i] += ely.vx[i];
		if (ely.by[i] > 1.0f) {
			ely.by[i] = -0.1f;
			ely.bx[i] = (float)((ely.t * 53 + i * 29) % 100) / 100.0f;
		}
		if (fabsf(ely.bx[i] - ely.x) < 0.035f && fabsf(ely.by[i] - ely.y) < 0.05f) {
			ely.by[i] = -0.2f;
			ely.hp -= 4;
			sfx_play(SFX_DROP);
		}
	}
	if (ely.hp <= 0)
		ely_go(ely.st); // tenta de novo
	else if (ely.t > 600)
		ely_go(ely.st + 1);
}

// Quebra o texto em linhas de até 40 letras, mostrando só os primeiros `shown` bytes.
static void ely_text(float x, float y, const char *s, int shown)
{
	const int len = (int)strlen(s);
	for (int start = 0; start < len && start < shown; y += 44.0f) {
		int end = start, space = -1, cols = 0;
		for (; end < len && cols < 40; end++) {
			if (((unsigned char)s[end] & 0xC0) != 0x80)
				cols++;
			if (s[end] == ' ')
				space = end;
		}
		while (end < len && ((unsigned char)s[end] & 0xC0) == 0x80)
			end++;
		if (end < len && space > start)
			end = space + 1;
		char row[100];
		int m = (shown < end ? shown : end) - start;
		m = m > 99 ? 99 : m;
		while (m > 0 && ((unsigned char)s[start + m] & 0xC0) == 0x80)
			m--;
		memcpy(row, s + start, (size_t)m);
		row[m] = 0;
		ui_text(x, y, 2, 0xFFFFFFFF, row);
		start = end;
	}
}

static void ely_draw(float w, float h)
{
	const float x = w * 0.15f, y = h * 0.09f, sw = w * 0.70f, sh = h * 0.78f; // tela do aparelho
	ui_rect(0, 0, w, h, 0xE0000000);
	ui_rect(x - w * 0.09f, y - 14, w * 0.075f, sh + 28, 0xFF14B4E8);
	ui_rect(x + sw + w * 0.015f, y - 14, w * 0.075f, sh + 28, 0xFFF04048);
	ui_rect(x - w * 0.015f, y - 14, sw + w * 0.03f, sh + 28, 0xFF18191C);
	ui_rect(x, y, sw, sh, 0xFF0C0814);
	int n;
	const ElyLine *const s = ely_script(&n);
	char line[64];
	if (!ely_story) {
		eb_draw(x, y, sw, sh);
	} else if (s) {
		if (ely.st != E_KIDNAP)
			eb_sprite(0, ely.st == E_END && ely.line >= 1 ? 2 : (ely.t / 12) % 2, w * 0.5f, y + sh * 0.08f, sh * 0.45f);
		ui_rect(x + 12, y + sh * 0.56f, sw - 24, sh * 0.42f, 0xFF000000);
		ui_rect(x + 12, y + sh * 0.56f, sw - 24, 3, 0xFFFFFFFF);
		ui_text(x + 30, y + sh * 0.59f, 2, 0xFFFFE066, s[ely.line].who);
		ely_text(x + 30, y + sh * 0.59f + 48, s[ely.line].text, (int)ely.chars);
	} else if (ely.st == E_FIN) {
		ui_text_center(w * 0.5f, y + sh * 0.35f, 4, 0xFFFFFFFF, "ELYNDRA");
		ui_text_center(w * 0.5f, y + sh * 0.55f, 2, 0xFFC0B0E0, "Fim do prólogo. A  jogar de novo");
	} else {
		ui_rect(x + ely.x * sw - 9, y + ely.y * sh - 9, 18, 18, 0xFFFF2030); // a alma
		if (ely.st == E_WALK) {
			static const float px[3] = { 0.15f, 0.85f, 0.5f }, py[3] = { 0.25f, 0.4f, 0.85f };
			ui_rect(x + px[ely.got] * sw - 8, y + py[ely.got] * sh - 8, 16, 16, 0xFFC9A0FF);
			snprintf(line, sizeof line, "Luzes: %d / 3", ely.got);
		} else {
			for (int i = 0; i < 8; i++)
				if (ely.by[i] >= 0.0f && ely.by[i] <= 0.98f && ely.bx[i] >= 0.0f && ely.bx[i] <= 0.98f)
					ui_rect(x + ely.bx[i] * sw - 7, y + ely.by[i] * sh - 7, 14, 14, 0xFFFFFFFF);
			snprintf(line, sizeof line, "Desvie!   HP %d / 20", ely.hp);
		}
		ui_text_center(w * 0.5f, y + 16, 2, 0xFFFFFFFF, line);
	}
	ui_text_center(w * 0.5f, h - 34, 1, 0xFFD1D1D1, "Analógico mover   A avançar   B voltar ao menu");
}
