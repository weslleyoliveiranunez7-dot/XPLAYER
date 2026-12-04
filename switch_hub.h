// Menu inicial do Switch + mini-jogos clássicos (mecânicas genéricas, nomes e visual próprios).
enum { SW_HUB, SW_ELY, SW_PONG, SW_SNAKE, SW_BREAK, SW_INV, SW_FLAP, SW_KART, SW_N };
static const struct { const char *name; uint32_t col; } sw_def[SW_N - 1] = {
	{ "ELYNDRA", 0xFF7040C0 }, { "PONG", 0xFF3FA0FF }, { "COBRINHA", 0xFF40A860 },
	{ "BLOQUINHOS", 0xFFE8A030 }, { "INVASORES", 0xFFC03040 }, { "PASSARINHO", 0xFFD8B820 }, { "KART RACE", 0xFFE04820 },
};
static struct {
	int scr, sel, t, over, score, score2, best[SW_N];
	uint32_t seed;
	float bx, by, vx, vy, p1, p2; // bola e raquetes/nave/pássaro
	int go, lives, len, dir, dx, dy, wave, fx, fy;
	int sx[240], sy[240];
	unsigned char br[5][8], iv[4][8];
	float ox, oy, ebx[3], eby[3], shx, shy, pipe[3], gap[3];
	bool shot;
	float tr[8][2]; // rastro da bola
	int fr; // quadros desde que abriu o Switch
} mg;

#define REC_PATH "game:/xplayer_recordes.dat"
static int mg_prize; // prêmio em dinheiro do último recorde (0 = nenhum)
static bool mg_loaded;

static void mg_load_records(void)
{
	if (mg_loaded)
		return;
	mg_loaded = true;
	FILE *const f = fopen(REC_PATH, "r");
	if (!f)
		return;
	for (int i = 0; i < SW_N; i++)
		if (fscanf(f, "%d", &mg.best[i]) != 1 || mg.best[i] < 0)
			mg.best[i] = 0;
	fclose(f);
}

static void mg_save_records(void)
{
	FILE *const f = fopen(REC_PATH, "w");
	if (!f)
		return;
	for (int i = 0; i < SW_N; i++)
		fprintf(f, "%d ", mg.best[i]);
	fclose(f);
}

static float mg_rnd(void)
{
	mg.seed = mg.seed * 1664525u + 1013904223u;
	return (float)((mg.seed >> 8) & 0xFFFF) / 65536.0f;
}

#include "switch_kart.h"

static void mg_start(void)
{
	mg.t = mg.over = mg.score = mg.score2 = mg.go = 0;
	mg.lives = 3, mg.wave = 0, mg.p1 = mg.p2 = 0.5f;
	mg.bx = mg.by = 0.5f;
	switch (mg.scr) {
	case SW_PONG:
		mg.vx = mg_rnd() < 0.5f ? -0.012f : 0.012f, mg.vy = (mg_rnd() - 0.5f) * 0.01f;
		break;
	case SW_SNAKE:
		mg.len = 3, mg.dx = 1, mg.dy = 0, mg.dir = 1, mg.fx = 14, mg.fy = 5;
		for (int i = 0; i < 3; i++)
			mg.sx[i] = 6 - i, mg.sy[i] = 6;
		break;
	case SW_BREAK:
		memset(mg.br, 1, sizeof mg.br);
		mg.by = 0.85f, mg.vx = 0.005f, mg.vy = -0.009f;
		break;
	case SW_INV:
		memset(mg.iv, 1, sizeof mg.iv);
		mg.ox = 0.1f, mg.oy = 0.12f, mg.vx = 1.0f, mg.shot = false;
		mg.ebx[0] = mg.ebx[1] = mg.ebx[2] = mg.eby[0] = mg.eby[1] = mg.eby[2] = -1.0f;
		break;
	case SW_KART:
		kart_start();
		break;
	case SW_FLAP:
		mg.by = 0.5f, mg.vy = 0.0f;
		for (int i = 0; i < 3; i++)
			mg.pipe[i] = 1.0f + (float)i * 0.45f, mg.gap[i] = 0.2f + mg_rnd() * 0.4f;
		break;
	}
}

static void mg_open(void)
{
	mg_load_records();
	mg.scr = SW_HUB, mg.sel = 0;
	sfx_music(-1);
	ely_story = false, eb.st = EB_SELECT;
}

static void mg_end(void)
{
	mg.over = 1, mg.t = 0;
	mg_prize = 0;
	if (mg.score > mg.best[mg.scr]) { // recorde novo vale dinheiro (20 + melhora x taxa do jogo, até 500)
		static const int rate[SW_N] = { 0, 0, 15, 3, 1, 1, 5, 1 };
		if (mg.scr != SW_HUB && mg.scr != SW_ELY) {
			mg_prize = 20 + (mg.score - mg.best[mg.scr]) * rate[mg.scr];
			mg_prize = mg_prize > 500 ? 500 : mg_prize;
			shop_earn(mg_prize);
		}
		mg.best[mg.scr] = mg.score;
		mg_save_records();
	}
	sfx_play(SFX_DROP);
}

static void mg_update(const RoomPad *p)
{
	mg.seed += 7;
	mg.fr++;
	if (mg.scr == SW_HUB) {
		const int n = SW_N - 1;
		if (p->left)
			mg.sel = (mg.sel + n - 1) % n, sfx_play(SFX_PICK);
		if (p->right)
			mg.sel = (mg.sel + 1) % n, sfx_play(SFX_PICK);
		if (p->up || p->down)
			mg.sel = mg.sel < 4 ? (mg.sel + 4 < n ? mg.sel + 4 : mg.sel) : mg.sel - 4, sfx_play(SFX_PICK);
		if (p->a) {
			mg.scr = mg.sel + 1;
			sfx_play(SFX_PICK);
			if (mg.scr == SW_ELY)
				ely_story = false, eb.st = EB_SELECT;
			else
				mg_start();
		}
		return;
	}
	if (mg.scr == SW_ELY) {
		ely_update(p);
		return;
	}
	mg.t++;
	if (mg.over) {
		if (p->a && mg.t > 30)
			mg_start();
		return;
	}
	const float mv = p->strafe, ud = -p->move;
	if (mg.scr == SW_PONG || mg.scr == SW_BREAK) {
		memmove(mg.tr[1], mg.tr[0], sizeof(float) * 2 * 7);
		mg.tr[0][0] = mg.bx, mg.tr[0][1] = mg.by;
	}
	switch (mg.scr) {
	case SW_PONG:
		mg.p1 = clampf(mg.p1 + ud * 0.02f, 0.1f, 0.9f);
		mg.p2 = clampf(mg.p2 + clampf(mg.by - mg.p2, -0.008f, 0.008f), 0.1f, 0.9f);
		mg.bx += mg.vx, mg.by += mg.vy;
		if (mg.by < 0.02f || mg.by > 0.98f)
			mg.vy = -mg.vy, mg.by = clampf(mg.by, 0.02f, 0.98f);
		if (mg.bx < 0.06f && mg.vx < 0 && fabsf(mg.by - mg.p1) < 0.11f)
			mg.vx = -mg.vx * 1.06f, mg.vy += (mg.by - mg.p1) * 0.08f, sfx_play(SFX_PICK);
		if (mg.bx > 0.94f && mg.vx > 0 && fabsf(mg.by - mg.p2) < 0.11f)
			mg.vx = -mg.vx * 1.06f, mg.vy += (mg.by - mg.p2) * 0.08f, sfx_play(SFX_PICK);
		if (mg.bx < 0.0f || mg.bx > 1.0f) {
			if (mg.bx < 0.0f)
				mg.score2++;
			else
				mg.score++;
			mg.bx = mg.by = 0.5f, mg.vx = mg.vx < 0 ? 0.012f : -0.012f, mg.vy = (mg_rnd() - 0.5f) * 0.01f;
			if (mg.score >= 7 || mg.score2 >= 7)
				mg_end();
		}
		break;
	case SW_SNAKE: {
		if (p->left || mv < -0.5f)
			mg.dx = -1, mg.dy = 0;
		else if (p->right || mv > 0.5f)
			mg.dx = 1, mg.dy = 0;
		else if (p->up || ud < -0.5f)
			mg.dx = 0, mg.dy = -1;
		else if (p->down || ud > 0.5f)
			mg.dx = 0, mg.dy = 1;
		if (mg.dx == -mg.sx[0] + mg.sx[1] && mg.dy == -mg.sy[0] + mg.sy[1] && mg.len > 1)
			mg.dx = mg.sx[0] - mg.sx[1], mg.dy = mg.sy[0] - mg.sy[1]; // não dá meia-volta
		const int step = 9 - (mg.len > 30 ? 5 : mg.len / 6);
		if (mg.t % step)
			break;
		const int nx = mg.sx[0] + mg.dx, ny = mg.sy[0] + mg.dy;
		bool hit = nx < 0 || nx >= 20 || ny < 0 || ny >= 12;
		for (int i = 0; i < mg.len - 1 && !hit; i++)
			hit = mg.sx[i] == nx && mg.sy[i] == ny;
		if (hit) {
			mg_end();
			break;
		}
		const bool eat = nx == mg.fx && ny == mg.fy;
		if (eat && mg.len < 239)
			mg.len++;
		memmove(mg.sx + 1, mg.sx, (size_t)(mg.len - 1) * sizeof(int));
		memmove(mg.sy + 1, mg.sy, (size_t)(mg.len - 1) * sizeof(int));
		mg.sx[0] = nx, mg.sy[0] = ny;
		if (eat) {
			mg.score++, sfx_play(SFX_PICK);
			for (int tries = 0; tries < 40; tries++) { // a comida nunca nasce em cima da cobra
				mg.fx = (int)(mg_rnd() * 20.0f) % 20, mg.fy = (int)(mg_rnd() * 12.0f) % 12;
				bool on = false;
				for (int q = 0; q < mg.len; q++)
					on |= mg.sx[q] == mg.fx && mg.sy[q] == mg.fy;
				if (!on)
					break;
			}
		}
		break;
	}
	case SW_BREAK: {
		mg.p1 = clampf(mg.p1 + mv * 0.02f, 0.09f, 0.91f);
		if (!mg.go) {
			mg.bx = mg.p1, mg.by = 0.85f;
			if (p->a)
				mg.go = 1;
			break;
		}
		mg.bx += mg.vx, mg.by += mg.vy;
		if (mg.bx < 0.01f || mg.bx > 0.99f)
			mg.vx = -mg.vx, mg.bx = clampf(mg.bx, 0.01f, 0.99f);
		if (mg.by < 0.01f)
			mg.vy = fabsf(mg.vy);
		const int cx = (int)(mg.bx * 8.0f), cy = (int)((mg.by - 0.1f) / 0.05f);
		if (cx >= 0 && cx < 8 && cy >= 0 && cy < 5 && mg.br[cy][cx]) {
			mg.br[cy][cx] = 0, mg.vy = -mg.vy, mg.score += 10, sfx_play(SFX_PICK);
			bool left = false;
			for (int r = 0; r < 5; r++)
				for (int c = 0; c < 8; c++)
					left |= mg.br[r][c] != 0;
			if (!left)
				memset(mg.br, 1, sizeof mg.br), mg.go = 0, mg.vy *= 1.1f;
		}
		if (mg.vy > 0 && mg.by > 0.89f && mg.by < 0.93f && fabsf(mg.bx - mg.p1) < 0.1f)
			mg.vy = -fabsf(mg.vy), mg.vx = (mg.bx - mg.p1) * 0.1f;
		if (mg.by > 1.0f) {
			if (--mg.lives <= 0)
				mg_end();
			mg.go = 0;
		}
		break;
	}
	case SW_INV: {
		mg.p1 = clampf(mg.p1 + mv * 0.012f, 0.05f, 0.95f);
		if (p->a && !mg.shot)
			mg.shot = true, mg.shx = mg.p1, mg.shy = 0.88f, sfx_play(SFX_PICK);
		int alive = 0;
		float lo = 9.0f, hi = -9.0f, low = 0.0f;
		for (int r = 0; r < 4; r++)
			for (int c = 0; c < 8; c++)
				if (mg.iv[r][c]) {
					alive++;
					const float x = mg.ox + (float)c * 0.09f, y = mg.oy + (float)r * 0.07f;
					lo = fminf(lo, x), hi = fmaxf(hi, x), low = fmaxf(low, y);
				}
		if (!alive) {
			mg.wave++, memset(mg.iv, 1, sizeof mg.iv), mg.ox = 0.1f, mg.oy = 0.12f;
			break;
		}
		mg.ox += mg.vx * (0.0012f + (float)(32 - alive) * 0.00012f + (float)mg.wave * 0.0004f);
		if (hi > 0.92f || lo < 0.03f)
			mg.vx = -mg.vx, mg.oy += 0.03f, mg.ox += mg.vx * 0.004f;
		if (low > 0.8f) {
			mg_end();
			break;
		}
		if (mg.shot) {
			mg.shy -= 0.018f;
			if (mg.shy < 0.0f)
				mg.shot = false;
			for (int r = 0; r < 4 && mg.shot; r++)
				for (int c = 0; c < 8; c++)
					if (mg.iv[r][c] && fabsf(mg.shx - (mg.ox + (float)c * 0.09f)) < 0.04f && fabsf(mg.shy - (mg.oy + (float)r * 0.07f)) < 0.03f) {
						mg.iv[r][c] = 0, mg.shot = false, mg.score += 10, sfx_play(SFX_DROP);
						break;
					}
		}
		for (int i = 0; i < 3; i++) {
			if (mg.eby[i] < 0.0f) {
				if (mg.t % 50 == i * 16 && mg.t > 40) {
					const int c = (int)(mg_rnd() * 8.0f) % 8;
					for (int r = 3; r >= 0; r--)
						if (mg.iv[r][c]) {
							mg.ebx[i] = mg.ox + (float)c * 0.09f, mg.eby[i] = mg.oy + (float)r * 0.07f + 0.03f;
							break;
						}
				}
				continue;
			}
			mg.eby[i] += 0.007f + (float)mg.wave * 0.001f;
			if (mg.eby[i] > 0.86f && mg.eby[i] < 0.94f && fabsf(mg.ebx[i] - mg.p1) < 0.045f) {
				mg.eby[i] = -1.0f, sfx_play(SFX_DROP);
				if (--mg.lives <= 0)
					mg_end();
			} else if (mg.eby[i] > 1.0f) {
				mg.eby[i] = -1.0f;
			}
		}
		break;
	}
	case SW_KART:
		kart_update(p);
		break;
	case SW_FLAP:
		if (!mg.go) {
			mg.by = 0.5f + sinf((float)mg.t * 0.1f) * 0.03f;
			if (p->a)
				mg.go = 1, mg.vy = -0.012f;
			break;
		}
		if (p->a)
			mg.vy = -0.012f, sfx_play(SFX_PICK);
		mg.vy += 0.0006f, mg.by += mg.vy;
		for (int i = 0; i < 3; i++) {
			const float before = mg.pipe[i];
			mg.pipe[i] -= 0.005f;
			if (mg.pipe[i] < -0.1f)
				mg.pipe[i] += 1.35f, mg.gap[i] = 0.2f + mg_rnd() * 0.4f;
			if (before >= 0.25f && mg.pipe[i] < 0.25f)
				mg.score++;
			if (mg.pipe[i] < 0.31f && mg.pipe[i] + 0.09f > 0.19f && (mg.by - 0.03f < mg.gap[i] || mg.by + 0.03f > mg.gap[i] + 0.3f))
				mg_end();
		}
		if (mg.by < 0.0f || mg.by > 0.95f)
			mg_end();
		break;
	}
}

static void mg_r(float x, float y, float sw, float sh, float fx, float fy, float fw, float fh, uint32_t c) // retângulo em frações da tela, cortado nas bordas
{
	const float x0 = fx < 0.0f ? 0.0f : fx, y0 = fy < 0.0f ? 0.0f : fy, x1 = fx + fw > 1.0f ? 1.0f : fx + fw, y1 = fy + fh > 1.0f ? 1.0f : fy + fh;
	if (x1 > x0 && y1 > y0)
		ui_rect(x + x0 * sw, y + y0 * sh, (x1 - x0) * sw, (y1 - y0) * sh, c);
}

static void mg_blk(float x, float y, float sw, float sh, float fx, float fy, float fw, float fh, uint32_t c) // bloco com brilho e sombra
{
	mg_r(x, y, sw, sh, fx, fy, fw, fh, ui_mix(c, 0xFF000000, 0.4f));
	mg_r(x, y, sw, sh, fx, fy, fw * 0.96f, fh * 0.85f, c);
	mg_r(x, y, sw, sh, fx + fw * 0.04f, fy + fh * 0.06f, fw * 0.88f, fh * 0.18f, ui_mix(c, 0xFFFFFFFF, 0.5f));
}

static const uint8_t mg_spr[3][2][6] = { // invasores 8x6, dois quadros
	{ { 0x18, 0x3C, 0x7E, 0xDB, 0xFF, 0x24 }, { 0x18, 0x3C, 0x7E, 0xDB, 0xFF, 0x42 } },
	{ { 0x24, 0xBD, 0xFF, 0xDB, 0x7E, 0x24 }, { 0x24, 0x24, 0xFF, 0xDB, 0x7E, 0x42 } },
	{ { 0x3C, 0x7E, 0xDB, 0xFF, 0x5A, 0xA5 }, { 0x3C, 0x7E, 0xDB, 0xFF, 0x24, 0x5A } },
};

static void mg_inv_sprite(float x, float y, float sw, float sh, float cx, float cy, int type, int frame, uint32_t col)
{
	const float pw = 0.0075f, ph = 0.0058f;
	for (int r = 0; r < 6; r++) {
		const uint8_t b = mg_spr[type][frame][r];
		for (int c = 0; c < 8; c++) {
			if (!(b & (0x80 >> c)))
				continue;
			int e = c;
			while (e + 1 < 8 && (b & (0x80 >> (e + 1))))
				e++;
			mg_r(x, y, sw, sh, cx - 4.0f * pw + (float)c * pw, cy - 3.0f * ph + (float)r * ph, (float)(e - c + 1) * pw, ph + 0.0004f, col);
			c = e;
		}
	}
}

static void mg_icon(int i, float cx, float cy, float u) // figurinha de cada jogo no menu
{
	switch (i) {
	case 0: // coração
		ui_rect(cx - 22 * u, cy - 18 * u, 20 * u, 20 * u, 0xFFFFD8E8);
		ui_rect(cx + 2 * u, cy - 18 * u, 20 * u, 20 * u, 0xFFFFD8E8);
		ui_rect(cx - 22 * u, cy - 6 * u, 44 * u, 16 * u, 0xFFFFD8E8);
		ui_rect(cx - 14 * u, cy + 10 * u, 28 * u, 8 * u, 0xFFFFD8E8);
		ui_rect(cx - 6 * u, cy + 18 * u, 12 * u, 6 * u, 0xFFFFD8E8);
		ui_rect(cx - 16 * u, cy - 12 * u, 8 * u, 8 * u, 0xFFFFFFFF);
		break;
	case 1: // pong
		ui_rect(cx - 36 * u, cy - 20 * u, 7 * u, 30 * u, 0xFFFFFFFF);
		ui_rect(cx + 29 * u, cy - 8 * u, 7 * u, 30 * u, 0xFFFFFFFF);
		ui_rect(cx - 5 * u, cy - 6 * u, 10 * u, 10 * u, 0xFFFFE066);
		for (int k = 0; k < 4; k++)
			ui_rect(cx - 1 * u, cy - 26 * u + (float)k * 14 * u, 3 * u, 8 * u, 0x80FFFFFF);
		break;
	case 2: // cobrinha
		for (int k = 0; k < 5; k++)
			ui_rect(cx - 30 * u + (float)k * 12 * u, cy + (k % 2 ? -8.0f : 4.0f) * u, 12 * u, 12 * u, ui_mix(0xFF90FFB0, 0xFF206840, (float)k / 5.0f));
		ui_rect(cx + 28 * u, cy - 14 * u, 12 * u, 12 * u, 0xFFFF4050);
		break;
	case 3: // bloquinhos
		for (int r = 0; r < 3; r++)
			for (int c = 0; c < 4; c++)
				ui_rect(cx - 36 * u + (float)c * 19 * u, cy - 22 * u + (float)r * 11 * u, 17 * u, 9 * u, r == 0 ? 0xFFFF6070 : r == 1 ? 0xFFFFD060 : 0xFF60E090);
		ui_rect(cx - 4 * u, cy + 8 * u, 8 * u, 8 * u, 0xFFFFFFFF);
		ui_rect(cx - 18 * u, cy + 22 * u, 36 * u, 6 * u, 0xFFFFFFFF);
		break;
	case 4: // invasor
		for (int r = 0; r < 6; r++)
			for (int c = 0; c < 8; c++)
				if (mg_spr[1][0][r] & (0x80 >> c))
					ui_rect(cx - 32 * u + (float)c * 8 * u, cy - 24 * u + (float)r * 8 * u, 8 * u, 8 * u, 0xFFA0FFB8);
		break;
	case 5: // passarinho
		ui_rect(cx - 20 * u, cy - 18 * u, 38 * u, 34 * u, 0xFFFFE066);
		ui_rect(cx - 20 * u, cy - 4 * u, 20 * u, 14 * u, 0xFFFFB020);
		ui_rect(cx + 18 * u, cy - 4 * u, 16 * u, 10 * u, 0xFFFF7020);
		ui_rect(cx + 4 * u, cy - 12 * u, 12 * u, 12 * u, 0xFFFFFFFF);
		ui_rect(cx + 10 * u, cy - 8 * u, 5 * u, 5 * u, 0xFF101010);
		break;
	default: // kart visto de trás
		ui_rect(cx - 26 * u, cy - 4 * u, 12 * u, 24 * u, 0xFF181818);
		ui_rect(cx + 14 * u, cy - 4 * u, 12 * u, 24 * u, 0xFF181818);
		ui_rect(cx - 18 * u, cy - 2 * u, 36 * u, 20 * u, 0xFFFFE8A0);
		ui_rect(cx - 18 * u, cy - 2 * u, 36 * u, 6 * u, 0xFFFFFFFF);
		ui_rect(cx - 8 * u, cy - 22 * u, 16 * u, 18 * u, 0xFFF4F4F4);
		ui_rect(cx - 7 * u, cy - 34 * u, 14 * u, 14 * u, 0xFFFFF0C0);
		break;
	}
}

static void mg_play_draw(float x, float y, float sw, float sh)
{
	char s[64];
	switch (mg.scr) {
	case SW_PONG:
		ui_gradient(x, y, sw, sh, 0xFF0C1432, 0xFF04060E);
		mg_r(x, y, sw, sh, 0.0f, 0.0f, 1.0f, 0.010f, 0xFF3FA0FF);
		mg_r(x, y, sw, sh, 0.0f, 0.990f, 1.0f, 0.010f, 0xFF3FA0FF);
		for (int i = 0; i < 12; i++)
			mg_r(x, y, sw, sh, 0.497f, (float)i * 0.083f + 0.02f, 0.006f, 0.045f, 0xFF3A4C88);
		snprintf(s, sizeof s, "%d", mg.score);
		ui_text_center(x + sw * 0.25f, y + sh * 0.08f, 6, 0xFF2C3C70, s);
		snprintf(s, sizeof s, "%d", mg.score2);
		ui_text_center(x + sw * 0.75f, y + sh * 0.08f, 6, 0xFF2C3C70, s);
		for (int t = 7; t >= 1; t--)
			mg_r(x, y, sw, sh, mg.tr[t][0] - 0.007f, mg.tr[t][1] - 0.010f, 0.014f, 0.020f, ui_alpha(0xFFFFE066, (uint32_t)(8 - t) * 0x0C));
		mg_r(x, y, sw, sh, 0.015f, mg.p1 - 0.115f, 0.05f, 0.23f, 0x303FA0FF);
		mg_r(x, y, sw, sh, 0.935f, mg.p2 - 0.115f, 0.05f, 0.23f, 0x30FF6070);
		mg_blk(x, y, sw, sh, 0.03f, mg.p1 - 0.1f, 0.017f, 0.2f, 0xFF7FC4FF);
		mg_blk(x, y, sw, sh, 0.953f, mg.p2 - 0.1f, 0.017f, 0.2f, 0xFFFF8090);
		mg_r(x, y, sw, sh, mg.bx - 0.016f, mg.by - 0.024f, 0.032f, 0.048f, 0x40FFE066);
		mg_r(x, y, sw, sh, mg.bx - 0.008f, mg.by - 0.012f, 0.016f, 0.024f, 0xFFFFF4B0);
		break;
	case SW_SNAKE: {
		const float cw = sw / 20.0f, ch = sh / 12.0f;
		ui_gradient(x, y, sw, sh, 0xFF14381C, 0xFF0C2614);
		for (int cy = 0; cy < 12; cy++)
			for (int cx = 0; cx < 20; cx++)
				if ((cx + cy) & 1)
					ui_rect(x + (float)cx * cw, y + (float)cy * ch, cw, ch, 0x18000000);
		const float pulse = 2.0f * sinf((float)mg.t * 0.2f);
		ui_rect(x + (float)mg.fx * cw + cw * 0.5f - 3, y + (float)mg.fy * ch + 1 - pulse * 0.3f, 6, 5, 0xFF40C040); // folha
		ui_rect(x + (float)mg.fx * cw + 3 - pulse * 0.5f, y + (float)mg.fy * ch + 5, cw - 6 + pulse, ch - 8 + pulse * 0.5f, 0xFFE02838);
		ui_rect(x + (float)mg.fx * cw + 3 - pulse * 0.5f, y + (float)mg.fy * ch + 5, cw * 0.3f, ch * 0.25f, 0xFFFF9098);
		for (int i = mg.len - 1; i >= 0; i--) {
			const uint32_t col = ui_mix(0xFF70F098, 0xFF1C6A3C, (float)i / (float)mg.len);
			ui_rect(x + (float)mg.sx[i] * cw + 2, y + (float)mg.sy[i] * ch + 2, cw - 4, ch - 4, col);
			if (i + 1 < mg.len) { // liga os gomos
				const int ax = mg.sx[i] < mg.sx[i + 1] ? mg.sx[i] : mg.sx[i + 1], ay = mg.sy[i] < mg.sy[i + 1] ? mg.sy[i] : mg.sy[i + 1];
				ui_rect(x + (float)ax * cw + 4, y + (float)ay * ch + 4, (float)(abs(mg.sx[i] - mg.sx[i + 1]) + 1) * cw - 8, (float)(abs(mg.sy[i] - mg.sy[i + 1]) + 1) * ch - 8, col);
			}
		}
		{ // olhos da cabeça
			const float hx = x + (float)mg.sx[0] * cw + cw * 0.5f, hy = y + (float)mg.sy[0] * ch + ch * 0.5f;
			const float px = (float)mg.dx, py = (float)mg.dy, ex = mg.dy != 0 ? cw * 0.2f : 0.0f, ey = mg.dx != 0 ? ch * 0.2f : 0.0f;
			ui_rect(hx - ex - 3 + px * 3, hy - ey - 3 + py * 3, 6, 6, 0xFFFFFFFF);
			ui_rect(hx + ex - 3 + px * 3, hy + ey - 3 + py * 3, 6, 6, 0xFFFFFFFF);
			ui_rect(hx - ex - 1 + px * 5, hy - ey - 1 + py * 5, 3, 3, 0xFF101010);
			ui_rect(hx + ex - 1 + px * 5, hy + ey - 1 + py * 5, 3, 3, 0xFF101010);
		}
		snprintf(s, sizeof s, "Pontos %d", mg.score);
		ui_text(x + 10, y + 6, 2, 0xFFFFFFFF, s);
		break;
	}
	case SW_BREAK: {
		static const uint32_t bc[5] = { 0xFFE04050, 0xFFE8A030, 0xFFE8D040, 0xFF40B060, 0xFF4090E0 };
		ui_gradient(x, y, sw, sh, 0xFF1C1442, 0xFF07060F);
		for (int r = 0; r < 5; r++)
			for (int c = 0; c < 8; c++)
				if (mg.br[r][c])
					mg_blk(x, y, sw, sh, (float)c * 0.125f + 0.004f, 0.1f + (float)r * 0.05f + 0.004f, 0.117f, 0.042f, bc[r]);
		for (int t = 7; t >= 1; t--)
			mg_r(x, y, sw, sh, mg.tr[t][0] - 0.007f, mg.tr[t][1] - 0.010f, 0.014f, 0.020f, ui_alpha(0xFFFFE066, (uint32_t)(8 - t) * 0x0C));
		mg_r(x, y, sw, sh, mg.p1 - 0.11f, 0.905f, 0.22f, 0.055f, 0x305090FF);
		mg_blk(x, y, sw, sh, mg.p1 - 0.09f, 0.92f, 0.18f, 0.025f, 0xFFE8F0FF);
		mg_r(x, y, sw, sh, mg.bx - 0.016f, mg.by - 0.024f, 0.032f, 0.048f, 0x40FFE066);
		mg_r(x, y, sw, sh, mg.bx - 0.008f, mg.by - 0.012f, 0.016f, 0.024f, 0xFFFFF4B0);
		for (int i = 0; i < mg.lives; i++)
			mg_blk(x, y, sw, sh, 0.95f - (float)i * 0.03f, 0.02f, 0.022f, 0.03f, 0xFFFF5070);
		snprintf(s, sizeof s, "Pontos %d%s", mg.score, mg.go ? "" : "   A lançar");
		ui_text(x + 10, y + 6, 2, 0xFFFFFFFF, s);
		break;
	}
	case SW_INV: {
		ui_gradient(x, y, sw, sh, 0xFF080824, 0xFF020208);
		for (int i = 0; i < 40; i++)
			mg_r(x, y, sw, sh, (float)((i * 97 + 11) % 100) * 0.01f, (float)((i * 53 + mg.t / (2 + i % 3)) % 100) * 0.01f, 0.003f, 0.005f, ui_alpha(0xFFFFFFFF, 0x30 + (uint32_t)(i % 4) * 0x30));
		for (int r = 0; r < 4; r++)
			for (int c = 0; c < 8; c++)
				if (mg.iv[r][c])
					mg_inv_sprite(x, y, sw, sh, mg.ox + (float)c * 0.09f, mg.oy + (float)r * 0.07f + 0.0025f, r == 0 ? 0 : (r < 3 ? 1 : 2), (mg.t / 24) & 1, r < 1 ? 0xFFFF5060 : r < 3 ? 0xFF60E088 : 0xFF70B0FF);
		mg_r(x, y, sw, sh, 0.0f, 0.955f, 1.0f, 0.004f, 0xFF40A070);
		mg_r(x, y, sw, sh, mg.p1 - 0.045f, 0.905f, 0.09f, 0.022f, 0xFF70E0A0);
		mg_r(x, y, sw, sh, mg.p1 - 0.03f, 0.885f, 0.06f, 0.022f, 0xFF90F0B8);
		mg_r(x, y, sw, sh, mg.p1 - 0.008f, 0.86f, 0.016f, 0.03f, 0xFFD0FFE0);
		mg_r(x, y, sw, sh, mg.p1 - 0.02f, 0.927f, 0.04f, 0.01f, (mg.t / 3) & 1 ? 0xFFFFB030 : 0xFFFF6020);
		if (mg.shot) {
			mg_r(x, y, sw, sh, mg.shx - 0.008f, mg.shy - 0.025f, 0.016f, 0.05f, 0x50FFE066);
			mg_r(x, y, sw, sh, mg.shx - 0.003f, mg.shy - 0.02f, 0.006f, 0.04f, 0xFFFFF4B0);
		}
		for (int i = 0; i < 3; i++)
			if (mg.eby[i] >= 0.0f) {
				mg_r(x, y, sw, sh, mg.ebx[i] - 0.008f, mg.eby[i] - 0.005f, 0.016f, 0.045f, 0x50FF4030);
				mg_r(x, y, sw, sh, mg.ebx[i] - 0.004f + ((mg.t / 4) & 1 ? 0.002f : -0.002f), mg.eby[i], 0.008f, 0.035f, 0xFFFF7050);
			}
		for (int i = 0; i < mg.lives; i++)
			mg_r(x, y, sw, sh, 0.95f - (float)i * 0.05f, 0.02f, 0.04f, 0.02f, 0xFF70E0A0);
		snprintf(s, sizeof s, "Pontos %d   Onda %d", mg.score, mg.wave + 1);
		ui_text(x + 10, y + 6, 2, 0xFFFFFFFF, s);
		break;
	}
	case SW_KART:
		kart_draw(x, y, sw, sh);
		break;
	case SW_FLAP: {
		const float sc = fmodf((float)mg.t * 0.005f, 0.06f);
		ui_gradient(x, y, sw, sh, 0xFF4CA8F0, 0xFFC0ECFA);
		for (int k = 0; k < 5; k++) { // nuvens
			const float cx = fmodf(1.3f - (float)mg.t * (0.0006f + 0.0002f * (float)(k % 3)) + (float)k * 0.27f, 1.4f) - 0.15f, cy = 0.08f + 0.07f * (float)((k * 3) % 4);
			mg_r(x, y, sw, sh, cx, cy + 0.02f, 0.14f, 0.04f, 0xD0FFFFFF);
			mg_r(x, y, sw, sh, cx + 0.03f, cy, 0.08f, 0.04f, 0xD0FFFFFF);
		}
		for (int k = 0; k < 9; k++) // morros ao fundo
			mg_r(x, y, sw, sh, (float)k * 0.14f - fmodf((float)mg.t * 0.0012f, 0.14f), 0.86f - 0.05f * (1.0f + sinf((float)k * 1.7f)), 0.14f, 0.2f, 0xFF8CD0A0);
		for (int i = 0; i < 3; i++) {
			const float px = mg.pipe[i], gp = mg.gap[i];
			mg_r(x, y, sw, sh, px, 0.0f, 0.09f, gp, 0xFF3CA83C);
			mg_r(x, y, sw, sh, px + 0.01f, 0.0f, 0.02f, gp, 0xFF80E070);
			mg_r(x, y, sw, sh, px + 0.068f, 0.0f, 0.02f, gp, 0xFF2C7A30);
			mg_r(x, y, sw, sh, px - 0.01f, gp - 0.04f, 0.11f, 0.04f, 0xFF48B848);
			mg_r(x, y, sw, sh, px - 0.005f, gp - 0.035f, 0.02f, 0.03f, 0xFF90F080);
			mg_r(x, y, sw, sh, px, gp + 0.3f, 0.09f, 0.7f - gp, 0xFF3CA83C);
			mg_r(x, y, sw, sh, px + 0.01f, gp + 0.3f, 0.02f, 0.7f - gp, 0xFF80E070);
			mg_r(x, y, sw, sh, px + 0.068f, gp + 0.3f, 0.02f, 0.7f - gp, 0xFF2C7A30);
			mg_r(x, y, sw, sh, px - 0.01f, gp + 0.3f, 0.11f, 0.04f, 0xFF48B848);
			mg_r(x, y, sw, sh, px - 0.005f, gp + 0.305f, 0.02f, 0.03f, 0xFF90F080);
		}
		mg_r(x, y, sw, sh, 0.0f, 0.95f, 1.0f, 0.05f, 0xFFD8C078);
		for (int k = 0; k < 20; k++)
			mg_r(x, y, sw, sh, (float)k * 0.06f - sc, 0.965f, 0.025f, 0.035f, 0xFFC4AC60);
		mg_r(x, y, sw, sh, 0.0f, 0.95f, 1.0f, 0.014f, 0xFF58C040);
		{ // passarinho
			const float wing = mg.vy < 0.0f ? -0.02f : 0.012f, tilt = clampf(mg.vy * 1.5f, -0.02f, 0.03f);
			mg_r(x, y, sw, sh, 0.217f, mg.by - 0.033f, 0.066f, 0.066f, 0xFF8A5A10);
			mg_r(x, y, sw, sh, 0.22f, mg.by - 0.03f, 0.06f, 0.06f, 0xFFFFE066);
			mg_r(x, y, sw, sh, 0.22f, mg.by + 0.012f, 0.06f, 0.018f, 0xFFFFC030);
			mg_r(x, y, sw, sh, 0.222f, mg.by - 0.005f + wing, 0.032f, 0.022f, 0xFFFFA020);
			mg_r(x, y, sw, sh, 0.258f, mg.by - 0.026f, 0.022f, 0.026f, 0xFFFFFFFF);
			mg_r(x, y, sw, sh, 0.268f, mg.by - 0.018f, 0.011f, 0.014f, 0xFF101010);
			mg_r(x, y, sw, sh, 0.28f, mg.by - 0.002f + tilt, 0.03f, 0.016f, 0xFFFF7020);
		}
		snprintf(s, sizeof s, "%d", mg.score);
		ui_text_center(x + sw * 0.5f + 3, y + 13, 4, 0xFF101010, s);
		ui_text_center(x + sw * 0.5f, y + 10, 4, 0xFFFFFFFF, s);
		if (!mg.go)
			ui_text_center(x + sw * 0.5f, y + sh * 0.8f, 2, 0xFFFFFFFF, "A  bater asas");
		break;
	}
	}
	if (mg.over) {
		ui_rect(x + sw * 0.2f, y + sh * 0.35f, sw * 0.6f, sh * 0.38f, 0xE0000000);
		{
			char tt[32] = "FIM DE JOGO";
			if (mg.scr == SW_KART)
				snprintf(tt, sizeof tt, "%dº LUGAR", mg.score2);
			ui_text_center(x + sw * 0.5f, y + sh * 0.38f, 3, 0xFFFF5060, mg.scr == SW_PONG && mg.score >= 7 ? "VOCÊ VENCEU" : tt);
		}
		snprintf(s, sizeof s, "Pontos %d   Recorde %d", mg.score, mg.best[mg.scr]);
		ui_text_center(x + sw * 0.5f, y + sh * 0.49f, 2, 0xFFFFFFFF, s);
		ui_text_center(x + sw * 0.5f, y + sh * 0.57f, 2, 0xFFC0B0E0, "A de novo   B menu");
		if (mg_prize > 0) {
			snprintf(s, sizeof s, "NOVO RECORDE!  +R$ %d", mg_prize);
			ui_text_center(x + sw * 0.5f, y + sh * 0.65f, 2, 0xFFFFE066, s);
		}
	}
}

static void mg_draw(float w, float h)
{
	const float x = w * 0.15f, y = h * 0.09f, sw = w * 0.70f, sh = h * 0.78f;
	ui_rect(0, 0, w, h, 0xE0000000);
	ui_rect(x - w * 0.09f, y - 14, w * 0.075f, sh + 28, 0xFF14B4E8);
	ui_rect(x + sw + w * 0.015f, y - 14, w * 0.075f, sh + 28, 0xFFF04048);
	ui_rect(x - w * 0.015f, y - 14, sw + w * 0.03f, sh + 28, 0xFF18191C);
	ui_rect(x, y, sw, sh, mg.scr == SW_HUB ? 0xFF1A1830 : 0xFF080810);
	if (mg.scr == SW_HUB) {
		ui_gradient(x, y, sw, sh, 0xFF2A2060, 0xFF0A0818);
		for (int i = 0; i < 40; i++)
			ui_rect(x + (float)((i * 97 + 13) % 100) * 0.01f * sw, y + (float)((i * 53 + mg.fr / (2 + i % 3)) % 100) * 0.01f * sh, 2, 2, ui_alpha(0xFFFFFFFF, 0x40 + (uint32_t)(i % 4) * 0x28));
		ui_text_center(x + sw * 0.5f + 2, y + 18, 3, 0xFF000000, "MEUS JOGOS");
		ui_text_center(x + sw * 0.5f, y + 16, 3, 0xFFFFFFFF, "MEUS JOGOS");
		for (int i = 0; i < SW_N - 1; i++) {
			const float tw = sw * 0.215f, th = sh * 0.30f, tx = x + sw * 0.03f + (float)(i % 4) * (tw + sw * 0.025f);
			float ty = y + sh * 0.18f + (float)(i / 4) * (th + sh * 0.08f);
			const bool on = i == mg.sel;
			if (on) {
				ty -= 6.0f + 2.0f * sinf((float)mg.fr * 0.15f);
				ui_rect(tx - 5, ty - 5, tw + 10, th + 10, 0xFFFFFFFF);
			}
			ui_gradient(tx, ty, tw, th * 0.62f, ui_mix(sw_def[i].col, 0xFFFFFFFF, 0.3f), sw_def[i].col);
			mg_icon(i, tx + tw * 0.5f, ty + th * 0.30f, tw / 120.0f);
			ui_rect(tx, ty + th * 0.62f, tw, th * 0.38f, ui_mix(sw_def[i].col, 0xFF000000, 0.55f));
			ui_text_center(tx + tw * 0.5f, ty + th * 0.72f, ui_text_width(2, sw_def[i].name) <= tw - 6 ? 2 : 1, 0xFFFFFFFF, sw_def[i].name);
			if (i > 0 && mg.best[i + 1] > 0) {
				char b[24];
				snprintf(b, sizeof b, "Recorde %d", mg.best[i + 1]);
				ui_text_center(tx + tw * 0.5f, ty + th * 0.87f, 1, 0xFFFFE066, b);
			}
		}
		ui_text_center(w * 0.5f, h - 34, 1, 0xFFD1D1D1, "Setas escolher   A jogar   B fechar o Switch");
	} else if (mg.scr == SW_ELY) {
		ely_draw(w, h);
	} else {
		mg_play_draw(x, y, sw, sh);
		ui_text_center(w * 0.5f, h - 34, 1, 0xFFD1D1D1, mg.scr == SW_KART ? (kt.menu ? "Esq/Dir pista   Cima/Baixo personagem   A largar   B menu" : "RT acelera   LT freia   Esq/Dir ou LB/RB vira   A usa o item   B menu") : "Analógico mover   A ação   B voltar ao menu");
	}
}
