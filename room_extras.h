// Celular e Game Boy do quarto (desenho 2D por cima da cena). Incluído só pelo room.c.
enum { DEV_NONE, DEV_PHONE, DEV_GB, DEV_GAMES };
enum { ACT_NONE, ACT_DECOR, ACT_LIGHT, ACT_HINTS };

static struct {
	int dev, sel, app; // app do Game Boy: 0 menu, 1 blocos, 2 labirinto
	float raise; // 0 guardado .. 1 na mão
	uint32_t frame, rng, score;
	bool over;
	uint8_t well[16][10];
	int piece, rot, px, py;
	float x, y, a, ex[3], ey[3], flash, hp;
	int gsel; // estojo de jogos: CD escolhido
	float gpos; // posição suave da fileira de CDs
	char msg[72];
} dv;

static void dev_open(int dev)
{
	dv.dev = dev;
	sfx_play(dev == DEV_PHONE ? SFX_PHONE : SFX_PICK);
	dv.sel = dv.app = 0;
	dv.raise = 0.0f;
	if (dev == DEV_GAMES) { // lê de novo os jogos do HD
		games_scan();
		dv.gsel = 0;
		dv.gpos = 0.0f;
		dv.msg[0] = 0;
	}
}

static uint32_t rnd(void) { return dv.rng = dv.rng * 1103515245u + 12345u + dv.frame; }

// ---- Blocos (estilo Tetris) ----
static const uint16_t shape[7] = { 0x00F0, 0x0066, 0x0072, 0x0036, 0x0063, 0x0071, 0x0074 }; // 4x4 bits

static bool cell(int piece, int rot, int x, int y)
{
	const int n = piece == 0 ? 4 : 3;
	if (piece == 1)
		rot = 0;
	for (int r = 0; r < rot; r++) {
		const int t = x;
		x = y;
		y = n - 1 - t;
	}
	return x >= 0 && x < 4 && y >= 0 && y < 4 && (shape[piece] >> (y * 4 + x) & 1);
}

static bool well_blocked(int px, int py, int rot)
{
	for (int y = 0; y < 4; y++)
		for (int x = 0; x < 4; x++)
			if (cell(dv.piece, rot, x, y) && (px + x < 0 || px + x >= 10 || py + y >= 16 || (py + y >= 0 && dv.well[py + y][px + x])))
				return true;
	return false;
}

static void next_piece(void)
{
	dv.piece = (int)((rnd() >> 16) % 7u);
	dv.rot = 0;
	dv.px = 3;
	dv.py = 0;
	dv.over = well_blocked(dv.px, dv.py, 0);
}

static void blocks_update(const RoomPad *p)
{
	const int dx = (p->right ? 1 : 0) - (p->left ? 1 : 0);
	if (dx && !well_blocked(dv.px + dx, dv.py, dv.rot))
		dv.px += dx;
	if (p->a && !well_blocked(dv.px, dv.py, (dv.rot + 1) & 3))
		dv.rot = (dv.rot + 1) & 3;
	if (dv.frame % (p->move < -0.5f ? 3u : 30u))
		return;
	if (!well_blocked(dv.px, dv.py + 1, dv.rot)) {
		dv.py++;
		return;
	}
	for (int y = 0; y < 4; y++)
		for (int x = 0; x < 4; x++)
			if (cell(dv.piece, dv.rot, x, y) && dv.py + y >= 0)
				dv.well[dv.py + y][dv.px + x] = 1;
	for (int y = 0; y < 16; y++) {
		int n = 0;
		for (int x = 0; x < 10; x++)
			n += dv.well[y][x];
		if (n == 10) {
			memmove(dv.well[1], dv.well[0], (size_t)y * 10);
			memset(dv.well[0], 0, 10);
			dv.score += 100;
		}
	}
	next_piece();
}

// ---- Labirinto (tiro em primeira pessoa, estilo Doom, com arte própria) ----
static const char *const maze[10] = { "##########", "#........#", "#.##..#..#", "#.#...#..#", "#.....##.#",
	"###.#....#", "#...#..#.#", "#.###..#.#", "#........#", "##########" };

static bool wall_at(float x, float y) { return maze[(int)y][(int)x] == '#'; }

static void spawn(int i)
{
	do {
		dv.ex[i] = 1.5f + (float)((rnd() >> 16) % 8u);
		dv.ey[i] = 1.5f + (float)((rnd() >> 8) % 8u);
	} while (wall_at(dv.ex[i], dv.ey[i]) || fabsf(dv.ex[i] - dv.x) + fabsf(dv.ey[i] - dv.y) < 4.0f);
}

static float ray(float a)
{
	float d = 0.05f;
	while (d < 14.0f && !wall_at(dv.x + cosf(a) * d, dv.y + sinf(a) * d))
		d += 0.04f;
	return d;
}

// Ângulo do inimigo em relação à mira, entre -pi e pi.
static float bearing(int i)
{
	float a = atan2f(dv.ey[i] - dv.y, dv.ex[i] - dv.x) - dv.a;
	while (a > 3.14159f)
		a -= 6.28318f;
	while (a < -3.14159f)
		a += 6.28318f;
	return a;
}

static void maze_update(const RoomPad *p)
{
	dv.a += p->turn * 0.045f;
	const float nx = dv.x + cosf(dv.a) * p->move * 0.045f, ny = dv.y + sinf(dv.a) * p->move * 0.045f;
	if (!wall_at(nx, dv.y))
		dv.x = nx;
	if (!wall_at(dv.x, ny))
		dv.y = ny;
	dv.flash = p->a ? 8.0f : fmaxf(dv.flash - 1.0f, 0.0f);
	for (int i = 0; i < 3; i++) {
		const float dx = dv.x - dv.ex[i], dy = dv.y - dv.ey[i], d = sqrtf(dx * dx + dy * dy) + 0.001f;
		if (p->a && fabsf(bearing(i)) < 0.25f / d + 0.04f && ray(dv.a + bearing(i)) > d) {
			dv.score += 10;
			spawn(i);
			continue;
		}
		if (d > 0.6f) {
			const float mx = dv.ex[i] + dx / d * 0.008f, my = dv.ey[i] + dy / d * 0.008f;
			if (!wall_at(mx, my))
				dv.ex[i] = mx, dv.ey[i] = my;
		} else {
			dv.hp -= 0.5f;
		}
	}
	dv.over = dv.hp <= 0.0f;
}

static void game_start(int app)
{
	dv.app = app;
	dv.score = 0;
	dv.over = false;
	memset(dv.well, 0, sizeof dv.well);
	if (app == 1) {
		next_piece();
	} else {
		dv.x = dv.y = 1.5f;
		dv.a = 0.4f;
		dv.hp = 100.0f;
		for (int i = 0; i < 3; i++)
			spawn(i);
	}
}

// Uma vez por quadro com o aparelho na mão. Devolve a ação pedida no celular.
static int dev_update(const RoomPad *p)
{
	dv.frame++;
	dv.raise = fminf(dv.raise + 0.08f, 1.0f);
	if (p->menu) {
		if (dv.dev == DEV_GB && dv.app)
			dv.app = 0;
		else
			dv.dev = DEV_NONE;
		return ACT_NONE;
	}
	if (dv.dev == DEV_GAMES) {
		const int n = (int)games_count();
		if (n > 0) {
			if (p->left && dv.gsel > 0)
				dv.gsel--, dv.msg[0] = 0, sfx_play(SFX_PICK);
			if (p->right && dv.gsel < n - 1)
				dv.gsel++, dv.msg[0] = 0, sfx_play(SFX_PICK);
			static int was; // rotate fica ligado enquanto LB/RB está apertado
			const int turn = p->rotate > 0.5f ? 1 : p->rotate < -0.5f ? -1 : 0;
			const bool jump = turn && turn != was;
			was = turn;
			if (jump) { // listas grandes
				dv.gsel += turn * 10;
				dv.gsel = dv.gsel < 0 ? 0 : dv.gsel > n - 1 ? n - 1 : dv.gsel;
				dv.gpos = (float)dv.gsel;
				dv.msg[0] = 0;
				sfx_play(SFX_PICK);
			}
			if (p->a) {
				sfx_play(SFX_DROP);
				(void)games_launch((uint32_t)dv.gsel, dv.msg, sizeof dv.msg); // só volta se falhou
			}
		}
		dv.gpos += ((float)dv.gsel - dv.gpos) * 0.25f;
		return ACT_NONE;
	}
	if (dv.dev == DEV_PHONE) {
		if (p->left || p->right)
			dv.sel ^= 1;
		if (p->up || p->down)
			dv.sel ^= 2;
		if (p->y)
			dv.dev = DEV_NONE;
		else if (p->a && dv.sel == 0)
			return ACT_DECOR;
		else if (p->a && dv.sel == 1)
			return ACT_LIGHT;
		else if (p->a && dv.sel == 2)
			return ACT_HINTS;
		else if (p->a)
			dv.app ^= 1; // tela "Disco"
		return ACT_NONE;
	}
	if (!dv.app) {
		if (p->up || p->down)
			dv.sel ^= 1;
		if (p->a)
			game_start(dv.sel + 1);
	} else if (dv.over) {
		if (p->a)
			game_start(dv.app);
	} else if (dv.app == 1) {
		blocks_update(p);
	} else {
		maze_update(p);
	}
	return ACT_NONE;
}

#define G0 0xFF0F380Fu
#define G1 0xFF306230u
#define G2 0xFF8BAC0Fu
#define G3 0xFF9BBC0Fu

static void gb_screen(float x, float y) // 320 x 288
{
	char line[40];
	ui_rect(x, y, 320, 288, G3);
	if (!dv.app) {
		ui_text(x + 90, y + 40, 2, G0, "JOGOS");
		ui_rect(x + 50, y + 120 + (float)dv.sel * 50, 220, 36, G2);
		ui_text(x + 70, y + 128, 1, G0, "Blocos");
		ui_text(x + 70, y + 178, 1, G0, "Labirinto");
		return;
	}
	if (dv.app == 1) {
		ui_rect(x + 20, y + 8, 170, 272, G2);
		for (int r = 0; r < 16; r++)
			for (int c = 0; c < 10; c++)
				if (dv.well[r][c] || cell(dv.piece, dv.rot, c - dv.px, r - dv.py))
					ui_rect(x + 20 + (float)c * 17, y + 8 + (float)r * 17, 16, 16, dv.well[r][c] ? G1 : G0);
	} else {
		ui_rect(x, y + 144, 320, 144, G2);
		float depth[80];
		for (int i = 0; i < 80; i++) {
			const float off = ((float)i - 39.5f) * 0.0135f, d = ray(dv.a + off) * cosf(off);
			const float h = fminf(200.0f / d, 288.0f);
			depth[i] = d;
			ui_rect(x + (float)i * 4, y + 144 - h * 0.5f, 4, h, d < 3.0f ? G0 : G1);
		}
		for (int i = 0; i < 3; i++) {
			const float a = bearing(i), dx = dv.ex[i] - dv.x, dy = dv.ey[i] - dv.y, d = sqrtf(dx * dx + dy * dy) + 0.001f;
			const int col = (int)(39.5f + a / 0.0135f);
			if (col < 6 || col > 73 || depth[col] < d)
				continue;
			const float s = fminf(120.0f / d, 100.0f), cx = x + (float)col * 4;
			ui_rect(cx - s * 0.5f, y + 144 - s * 0.4f, s, s, G0);
			ui_rect(cx - s * 0.4f, y + 144 - s * 0.3f, s * 0.8f, s * 0.8f, G2);
			ui_rect(cx - s * 0.25f, y + 144 - s * 0.1f, s * 0.15f, s * 0.15f, G0);
			ui_rect(cx + s * 0.1f, y + 144 - s * 0.1f, s * 0.15f, s * 0.15f, G0);
		}
		ui_rect(x + 148, y + 232 - (dv.flash > 0 ? 8 : 0), 24, 56, G0);
		if (dv.flash > 4)
			ui_rect(x + 142, y + 196, 36, 28, G3);
		ui_rect(x + 158, y + 143, 4, 4, G3);
		snprintf(line, sizeof line, "VIDA %d", (int)fmaxf(dv.hp, 0));
		ui_text(x + 8, y + 264, 1, G3, line);
	}
	snprintf(line, sizeof line, "%u", (unsigned)dv.score);
	ui_text(x + 240, y + 12, 1, dv.app == 1 ? G0 : G3, line);
	if (dv.over) {
		ui_rect(x + 40, y + 110, 240, 60, G0);
		ui_text_center(x + 160, y + 120, 1, G3, "FIM DE JOGO");
		ui_text_center(x + 160, y + 144, 1, G3, "A de novo");
	}
}

// Mão que segura o aparelho: dedos atrás pela esquerda, polegar na frente pela direita.
static void dev_hand(float x, float y, float w, bool front)
{
	if (!front) {
		ui_rect(x + 30, y + 250, w - 20, 500, 0xFFB98262);
		for (int i = 0; i < 4; i++)
			ui_rect(x - 26, y + 190 + (float)i * 52, 70, 42, i & 1 ? 0xFFC8916E : 0xFFD8A07C);
		return;
	}
	const float px[8] = { x + w - 26, y + 270, x + w + 26, y + 252, x + w + 70, y + 460, x + w, y + 480 };
	const uint32_t c[4] = { 0xFFE2AC88, 0xFFD8A07C, 0xFFB98262, 0xFFC8916E };
	ui_quad4(NULL, px, NULL, c);
}

// Círculo cheio em 2D (leque de quadriláteros).
static void fill_circle(float cx, float cy, float r, uint32_t c)
{
	enum { N = 20 };
	const uint32_t col[4] = { c, c, c, c };
	for (int i = 0; i < N; i++) {
		const float a0 = (float)i * (2.0f * PI_F / N), a1 = (float)(i + 1) * (2.0f * PI_F / N);
		const float xy[8] = { cx, cy, cx + r * cosf(a0), cy + r * sinf(a0), cx + r * cosf(a1), cy + r * sinf(a1), cx + r * cosf(a1), cy + r * sinf(a1) };
		ui_quad4(NULL, xy, NULL, col);
	}
}

// Estojo de jogos aberto: fileira de CDs com o nome de cada jogo; A abre o escolhido.
static void games_draw(float w, float h)
{
	static const uint32_t label[8] = { 0xFF2E86D8, 0xFF6ACB1B, 0xFFD02830, 0xFFE8B820, 0xFFC25CFF, 0xFF1FB8A8, 0xFFFF8C1A, 0xFFE8548C };
	char s[80];
	const int n = (int)games_count();
	ui_rect(0, 0, w, h, 0xD0080A10);
	ui_text_center(w * 0.5f, h * 0.06f, 3, 0xFFE8FFD0, "ESTOJO DE JOGOS");
	snprintf(s, sizeof s, n == 1 ? "%d jogo no HD" : "%d jogos no HD", n);
	ui_text_center(w * 0.5f, h * 0.06f + 52, 1, 0xFFA0B0C0, s);
	if (n == 0) {
		ui_text_center(w * 0.5f, h * 0.42f, 2, 0xFFFFFFFF, "Nenhum jogo encontrado");
		ui_text_center(w * 0.5f, h * 0.42f + 50, 1, 0xFFA0B0C0, "Coloque os jogos em Hdd1:\\Games\\NomeDoJogo\\default.xex");
		ui_text_center(w * 0.5f, h * 0.42f + 76, 1, 0xFFA0B0C0, "ou liste em jogos.txt ao lado do .xex:  Nome|Hdd1:\\Games\\Pasta\\default.xex");
		ui_text_center(w * 0.5f, h - 34, 1, 0xFFD1D1D1, "B fechar");
		return;
	}
	const float cy = h * 0.43f;
	for (int pass = 3; pass >= 0; pass--) {
		for (int i = 0; i < n; i++) {
			const float dd = (float)i - dv.gpos, ad = fabsf(dd);
			if ((int)(ad + 0.5f) != pass || ad > 3.4f)
				continue;
			const float sc = 1.0f - 0.17f * ad, r = h * 0.215f * (sc < 0.45f ? 0.45f : sc), x = w * 0.5f + dd * w * 0.19f;
			const float dim = 1.0f - 0.13f * ad;
			const GameEntry *const g = games_get((uint32_t)i);
			uint32_t hsh = 2166136261u;
			for (const char *c = g->name; *c; c++)
				hsh = (hsh ^ (uint8_t)*c) * 16777619u;
			float lc[4];
			unpack(label[hsh % 8u], lc);
			for (int k = 0; k < 3; k++)
				lc[k] *= dim;
			lc[3] = 1.0f;
			float sv[4] = { 0.80f * dim, 0.82f * dim, 0.86f * dim, 1.0f };
			fill_circle(x + 4, cy + 6, r, 0x50000000);
			fill_circle(x, cy, r, pack(sv));
			fill_circle(x, cy, r * 0.93f, i == dv.gsel ? 0xFFEDEFF4 : 0xFFB8BBC4);
			fill_circle(x, cy, r * 0.66f, pack(lc));
			fill_circle(x, cy, r * 0.25f, 0xFFD7D9DF);
			fill_circle(x, cy, r * 0.12f, 0xFF14161C);
			clip_text(s, sizeof s, g->name, i == dv.gsel ? 16 : 11);
			ui_text_center(x, cy - r * 0.46f, i == dv.gsel ? 2 : 1, 0xFFFFFFFF, s);
		}
	}
	const GameEntry *const sel = games_get((uint32_t)dv.gsel);
	clip_text(s, sizeof s, sel->name, 30);
	ui_text_center(w * 0.5f, h * 0.72f, 3, 0xFFFFFFFF, s);
	clip_text(s, sizeof s, sel->path, 60);
	ui_text_center(w * 0.5f, h * 0.72f + 46, 1, 0xFFA0B0C0, s);
	snprintf(s, sizeof s, "%d / %d", dv.gsel + 1, n);
	ui_text_center(w * 0.5f, h * 0.72f + 70, 1, 0xFF7FD8FF, s);
	if (dv.msg[0])
		ui_text_center(w * 0.5f, h * 0.88f, 1, 0xFFFF8080, dv.msg);
	ui_text_center(w * 0.5f, h - 34, 1, 0xFFD1D1D1, "Esq/Dir escolher   LB/RB pular 10   A abrir o jogo   B fechar");
}

// Retângulo de cantos redondos (2 retângulos + 4 círculos).
static void rrectp(float x, float y, float w, float h, float r, uint32_t c)
{
	ui_rect(x + r, y, w - 2 * r, h, c);
	ui_rect(x, y + r, r, h - 2 * r, c);
	ui_rect(x + w - r, y + r, r, h - 2 * r, c);
	fill_circle(x + r, y + r, r, c);
	fill_circle(x + w - r, y + r, r, c);
	fill_circle(x + r, y + h - r, r, c);
	fill_circle(x + w - r, y + h - r, r, c);
}

// Papel de parede com cantos redondos: faixas horizontais recuadas nos cantos.
static void phone_wall(float x, float y, float w, float h, float r, uint32_t top, uint32_t bot)
{
	for (float o = 0; o < h; o += 5.0f) {
		const float c = o + 2.5f, e = c < r ? r - c : (c > h - r ? c - (h - r) : 0.0f);
		const float inset = e > 0 ? r - sqrtf(fmaxf(r * r - e * e, 0.0f)) : 0.0f;
		ui_rect(x + inset, y + o, w - 2 * inset, fminf(5.0f, h - o), ui_mix(top, bot, o / h));
	}
}

static void phone_icon(int i, float cx, float cy)
{
	switch (i) {
	case 0: // Decorar: quatro blocos
		for (int k = 0; k < 4; k++)
			rrectp(cx - 17 + (float)(k & 1) * 19, cy - 17 + (float)(k / 2) * 19, 15, 15, 4, 0xFFFFFFFF);
		break;
	case 1: // Luz: lâmpada
		fill_circle(cx, cy - 5, 14, 0xFFFFFFFF);
		rrectp(cx - 7, cy + 7, 14, 12, 3, 0xFFFFFFFF);
		break;
	case 2: // Dicas
		ui_text_center(cx, cy - 14, 3, 0xFFFFFFFF, "?");
		break;
	default: // Disco
		fill_circle(cx, cy, 19, 0xFFFFFFFF);
		fill_circle(cx, cy, 13, 0xFFD02830);
		fill_circle(cx, cy, 5, 0xFFFFFFFF);
		break;
	}
}

static void phone_draw(float x, float y, float k, const char *light, const char *disc_name)
{
	static const char *const name[4] = { "Decorar", "Luz", "Dicas", "Disco" };
	static const uint32_t color[4] = { 0xFF34A853, 0xFFF9AB00, 0xFF4285F4, 0xFFEA4335 };
	const float sx = x + 8, sy = y + 8, sw = 264, sh = 524;
	char t[16];
	(void)k;
	rrectp(x + 3, y + 5, 280, 540, 36, 0x50000000); // sombra
	rrectp(x, y, 280, 540, 36, 0xFF1A1B20); // corpo
	rrectp(x + 1, y + 1, 278, 538, 35, 0xFF0C0D10);
	phone_wall(sx, sy, sw, sh, 28, 0xFF2B3A8C, 0xFF0E1B3D);
	fill_circle(sx + 60, sy + 120, 90, 0x182E9CFF); // brilho do papel de parede
	fill_circle(sx + 230, sy + 330, 110, 0x14B05CFF);
	// barra de status
	const int m = clock_min >= 0 ? clock_min : 720;
	snprintf(t, sizeof t, "%02d:%02d", m / 60 % 24, m % 60);
	ui_text(sx + 22, sy + 12, 1, 0xFFFFFFFF, t);
	fill_circle(sx + sw * 0.5f, sy + 16, 7, 0xFF050507); // câmera
	fill_circle(sx + sw * 0.5f, sy + 16, 3, 0xFF1C2A44);
	for (int i = 0; i < 3; i++) // wifi / sinal
		ui_rect(sx + sw - 82 + (float)i * 6, sy + 22 - (float)i * 4 - 4, 4, 4 + (float)i * 4, 0xFFFFFFFF);
	rrectp(sx + sw - 44, sy + 12, 22, 11, 3, 0xFFFFFFFF); // bateria
	ui_rect(sx + sw - 22, sy + 15, 2, 5, 0xFFFFFFFF);
	ui_rect(sx + sw - 42, sy + 14, 16, 7, 0xFF0E1B3D);
	ui_rect(sx + sw - 42, sy + 14, 12, 7, 0xFF7CE0A0);
	// relógio grande
	ui_text_center(sx + sw * 0.5f, sy + 50, 4, 0xFFFFFFFF, t);
	ui_text_center(sx + sw * 0.5f, sy + 96, 1, 0xFFC8D4F0, "MY ROOM");
	// ícones
	for (int i = 0; i < 4; i++) {
		const float cx = sx + 66 + (float)(i & 1) * 132, cy = sy + 190 + (float)(i / 2) * 110;
		if (i == dv.sel)
			rrectp(cx - 52, cy - 44, 104, 100, 22, 0x38FFFFFF);
		rrectp(cx - 31, cy - 31, 62, 62, 20, color[i]);
		phone_icon(i, cx, cy);
		ui_text_center(cx, cy + 38, 1, 0xFFFFFFFF, name[i]);
	}
	// cartão de notificação
	rrectp(sx + 16, sy + 372, sw - 32, 62, 18, 0x40FFFFFF);
	fill_circle(sx + 40, sy + 403, 10, color[dv.sel]);
	ui_text(sx + 60, sy + 386, 1, 0xFFFFFFFF, dv.app ? disc_name : light);
	ui_text(sx + 60, sy + 410, 1, 0xFFC8D4F0, "A abrir   B guardar");
	// pesquisa + gesto
	rrectp(sx + 16, sy + 450, sw - 32, 36, 18, 0x50FFFFFF);
	fill_circle(sx + 38, sy + 467, 7, 0xFFFFFFFF);
	fill_circle(sx + 38, sy + 467, 4, 0xFF2B3A8C);
	ui_text(sx + 56, sy + 460, 1, 0xFFE8ECFF, "Pesquisar");
	rrectp(sx + sw * 0.5f - 44, sy + sh - 14, 88, 5, 2, 0xFFFFFFFF);
}

static void dev_draw(float w, float h, const char *light, const char *disc_name)
{
	if (dv.dev == DEV_GAMES) {
		games_draw(w, h);
		return;
	}
	const float k = 1.0f - (1.0f - dv.raise) * (1.0f - dv.raise);
	if (dv.dev == DEV_GB) {
		const float x = w * 0.5f - 190, y = 30 + (1.0f - k) * h;
		dev_hand(x, y + 160, 380, false);
		ui_rect(x, y, 380, 660, 0xFFB9B7B0);
		ui_rect(x + 12, y + 14, 356, 330, 0xFF55565E);
		gb_screen(x + 30, y + 36);
		ui_rect(x + 50, y + 420, 96, 32, 0xFF222226);
		ui_rect(x + 82, y + 388, 32, 96, 0xFF222226);
		ui_rect(x + 250, y + 420, 48, 48, 0xFF8A1E50);
		ui_rect(x + 310, y + 396, 48, 48, 0xFF8A1E50);
		dev_hand(x, y + 160, 380, true);
		ui_text_center(w * 0.5f, h - 40, 1, 0xFFFFFFFF, "A girar/atirar    D-pad mover    B voltar");
		return;
	}
	const float x = w - 380, y = h - 520 * k;
	dev_hand(x, y, 280, false);
	phone_draw(x, y, k, light, disc_name);
	dev_hand(x, y, 280, true);
}
