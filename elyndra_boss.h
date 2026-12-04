// Chefes de Elyndra no Switch (versão simplificada): desviar e depois atacar na barra.
#define EB_N 12
#define EB_SHOTS 14
static const struct { const char *name; uint32_t color; int hp, pattern; float speed; } eb_def[EB_N] = {
	{ "Floris", 0xFFFF9AC8, 40, 0, 0.8f }, { "Guardião", 0xFF9098A8, 50, 1, 0.8f }, { "Fúrias", 0xFFC03040, 55, 2, 0.9f },
	{ "Hidra", 0xFF40A860, 60, 3, 0.9f }, { "Athena", 0xFFE8D070, 70, 4, 1.0f }, { "Sereia", 0xFFA77BFF, 70, 3, 1.1f },
	{ "Poseidon", 0xFF3FA0FF, 80, 1, 1.1f }, { "Midas", 0xFFFFC820, 85, 0, 1.2f }, { "Thor", 0xFF80D0FF, 90, 4, 1.3f },
	{ "Loki", 0xFF50C878, 90, 2, 1.25f }, { "Judas", 0xFF806050, 100, 5, 1.2f }, { "Morpheus", 0xFF7040C0, 120, 5, 1.4f },
};
enum { EB_SELECT, EB_MENU, EB_TALK, EB_DODGE, EB_ATTACK, EB_WIN, EB_LOSE, EB_SPARE };
#define EB_BW 300.0f // caixa de batalha (unidades lógicas; o desenho escala)
#define EB_BH 150.0f
static struct { int st, id, hp, boss, t, turn, sel, acts, inv; float x, y, mark, sx[EB_SHOTS], sy[EB_SHOTS], vx[EB_SHOTS], vy[EB_SHOTS]; } eb;
static char eb_msg[96];

// Sprite do chefe: game:/elyndra/NN.png, 4 quadros de 192x192. Uma textura só, recarregada ao trocar de chefe.
static XsdkTexture eb_tex;
static bool eb_tex_made, eb_tex_ok;
static int eb_tex_id = -1;
static char eb_song[32]; // pedido de música para o app
static bool eb_song_new;

static void eb_music(int id) // -1: parar
{
	if (id < 0)
		eb_song[0] = 0;
	else
		snprintf(eb_song, sizeof eb_song, "Elyndra/%02d", id);
	eb_song_new = true;
}

static void eb_load(int id)
{
	if (id == eb_tex_id)
		return;
	eb_tex_id = id;
	eb_tex_ok = false;
	static unsigned char file[256 * 1024];
	static uint32_t px[768 * 192];
	char path[48];
	snprintf(path, sizeof path, "game:/elyndra/%02d.png", id);
	FILE *const f = fopen(path, "rb");
	if (!f)
		return; // sem o arquivo: fica o quadrado colorido
	const size_t n = fread(file, 1, sizeof file, f);
	fclose(f);
	int w = 0, h = 0, comp = 0;
	unsigned char *const rgba = stbi_load_from_memory(file, (int)n, &w, &h, &comp, 4);
	if (rgba && w == 768 && h == 192) {
		for (int i = 0; i < w * h; i++)
			px[i] = (uint32_t)rgba[i * 4 + 3] << 24 | (uint32_t)rgba[i * 4] << 16 | (uint32_t)rgba[i * 4 + 1] << 8 | rgba[i * 4 + 2];
		if (!eb_tex_made)
			eb_tex_made = xsdk_texture_create(&eb_tex, XSDK_FORMAT_A8R8G8B8, 768, 192, 1, true) >= 0;
		if (eb_tex_made) {
			xsdk_texture_upload(&eb_tex, 0, px, 768 * 4);
			xsdk_gpu_invalidate(eb_tex.address, eb_tex.size_bytes);
			eb_tex_ok = true;
		}
	}
	if (rgba)
		stbi_image_free(rgba);
	xsdk_log_write("%s: elyndra: sprite %d", eb_tex_ok ? "PASS" : "FAIL", id);
}

static void eb_sprite(int id, int frame, float cx, float y, float size)
{
	eb_load(id);
	if (!eb_tex_ok) {
		ui_rect(cx - size * 0.3f, y + size * 0.2f, size * 0.6f, size * 0.8f, eb_def[id].color);
		return;
	}
	const float x0 = cx - size * 0.5f, u = (float)frame * 0.25f;
	const float xy[8] = { x0, y, x0 + size, y, x0 + size, y + size, x0, y + size };
	const float uv[8] = { u, 0, u + 0.25f, 0, u + 0.25f, 1, u, 1 };
	const uint32_t col[4] = { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF };
	ui_quad4(&eb_tex, xy, uv, col);
}

static float eb_rnd(int n) { return (float)((unsigned)(n * 7919 + eb.t * 131 + eb.turn * 37) % 1000u) / 1000.0f; }

static void eb_spawn(int i)
{
	const float v = 1.5f * eb_def[eb.id].speed, r = eb_rnd(i), q = eb_rnd(i + 91);
	float x = r * EB_BW, y = -6.0f, vx = 0.0f, vy = v;
	switch (eb_def[eb.id].pattern) {
	case 1: // dos lados
		x = i & 1 ? -6.0f : EB_BW + 6.0f, y = r * EB_BH, vx = i & 1 ? v : -v, vy = 0.0f;
		break;
	case 2: { // mira no coração
		y = i & 1 ? -6.0f : EB_BH + 6.0f;
		const float dx = eb.x - x, dy = eb.y - y, d = sqrtf(dx * dx + dy * dy) + 0.001f;
		vx = dx / d * v, vy = dy / d * v;
		break;
	}
	case 3: // onda
		vx = q < 0.5f ? v * 0.7f : -v * 0.7f;
		break;
	case 4: // colunas
		x = EB_BW * (0.1f + 0.2f * (float)(int)(r * 5.0f)), vy = v * 1.5f;
		break;
	case 5: { // explosão a partir do chefe
		const float an = 0.3f + r * (PI_F - 0.6f);
		x = EB_BW * 0.5f, vx = cosf(an) * v, vy = sinf(an) * v + 0.2f;
		break;
	}
	default: // chuva
		break;
	}
	eb.sx[i] = x, eb.sy[i] = y, eb.vx[i] = vx, eb.vy[i] = vy;
}

static void eb_say(const char *fmt, const char *a, int n)
{
	snprintf(eb_msg, sizeof eb_msg, fmt, a, n);
}

static void eb_menu(void)
{
	eb.st = EB_MENU, eb.t = 0;
	eb_say("* %s bloqueia o caminho.", eb_def[eb.id].name, 0);
}

static void eb_dodge(void)
{
	eb.st = EB_DODGE;
	eb.t = 0;
	eb.turn++;
	eb.x = EB_BW * 0.5f, eb.y = EB_BH * 0.5f, eb.inv = 0;
	for (int i = 0; i < EB_SHOTS; i++)
		eb.sx[i] = 9999.0f; // entra aos poucos
}

static void eb_update(const RoomPad *p)
{
	eb.t++;
	if (eb.st == EB_SELECT) {
		if (p->left || p->right)
			eb.id = (eb.id + (p->right ? 1 : EB_N - 1)) % EB_N, sfx_play(SFX_PICK);
		if (p->a) {
			eb.hp = 40, eb.boss = eb_def[eb.id].hp, eb.turn = 0, eb.acts = 0, eb.sel = 0;
			eb_menu();
			eb_music(eb.id);
		}
	} else if (eb.st == EB_MENU) {
		if (p->left || p->right)
			eb.sel = (eb.sel + (p->right ? 1 : 2)) % 3, sfx_play(SFX_PICK);
		if (p->a && eb.t > 8) {
			if (eb.sel == 0) {
				eb.st = EB_ATTACK, eb.t = 0, eb.mark = 0.0f;
			} else if (eb.sel == 1) {
				eb.acts++;
				eb.st = EB_TALK, eb.t = 0;
				if (eb.acts >= 3)
					eb_say("* Você conversa com %s. Já dá para poupar.", eb_def[eb.id].name, 0);
				else
					eb_say("* Você conversa com %s. (%d/3)", eb_def[eb.id].name, eb.acts);
			} else if (eb.acts >= 3 || eb.boss * 4 <= eb_def[eb.id].hp) {
				eb.st = EB_SPARE, eb.t = 0;
				eb_music(-1);
			} else {
				eb.st = EB_TALK, eb.t = 0;
				eb_say("* %s ainda não quer parar. Fale (AGIR) ou lute.", eb_def[eb.id].name, 0);
			}
			sfx_play(SFX_PICK);
		}
	} else if (eb.st == EB_TALK) {
		if (p->a && eb.t > 20)
			eb_dodge();
	} else if (eb.st == EB_DODGE) {
		eb.x = clampf(eb.x + p->strafe * 3.0f, 8.0f, EB_BW - 8.0f);
		eb.y = clampf(eb.y - p->move * 3.0f, 8.0f, EB_BH - 8.0f);
		if (eb.inv > 0)
			eb.inv--;
		for (int i = 0; i < EB_SHOTS; i++) {
			if (eb.sx[i] < -12.0f || eb.sx[i] > EB_BW + 12.0f || eb.sy[i] < -12.0f || eb.sy[i] > EB_BH + 12.0f) {
				if (eb.t >= i * 14)
					eb_spawn(i);
				continue;
			}
			eb.sx[i] += eb.vx[i], eb.sy[i] += eb.vy[i];
			if (eb_def[eb.id].pattern == 3)
				eb.sx[i] += sinf((float)((eb.t + i * 9) % 63) * 0.1f - PI_F) * 1.2f;
			if (eb.inv == 0 && fabsf(eb.sx[i] - eb.x) < 11.0f && fabsf(eb.sy[i] - eb.y) < 11.0f) {
				eb.sx[i] = 9999.0f;
				eb.hp -= 4;
				eb.inv = 40;
				sfx_play(SFX_DROP);
			}
		}
		if (eb.hp <= 0)
			eb.st = EB_LOSE;
		else if (eb.t > 360)
			eb_menu();
	} else if (eb.st == EB_ATTACK) {
		const int k = eb.t % 100;
		eb.mark = (float)(k < 50 ? k : 100 - k) / 50.0f;
		if (p->a && eb.t > 10) {
			eb.boss -= 5 + (int)(20.0f * (1.0f - fabsf(eb.mark - 0.5f) * 2.0f));
			sfx_play(SFX_DROP);
			if (eb.boss <= 0)
				eb.st = EB_WIN;
			else
				eb_dodge();
		} else if (eb.t > 240) {
			eb_dodge(); // errou o ataque
		}
	} else if (p->a && eb.t > 20) {
		eb.st = EB_SELECT;
		eb_music(-1);
	}
}

// Coração pixelado (7x6) do Undertale.
static void eb_heart(float cx, float cy, float u, uint32_t col)
{
	static const char *const rows[6] = { "0110110", "1111111", "1111111", "0111110", "0011100", "0001000" };
	for (int r = 0; r < 6; r++)
		for (int c = 0; c < 7; c++)
			if (rows[r][c] == '1')
				ui_rect(cx + ((float)c - 3.5f) * u, cy + ((float)r - 3.0f) * u, u, u, col);
}

static void eb_wrap(float x, float y, float maxw, uint32_t col, const char *t) // quebra por palavras
{
	char row[96];
	int n = 0;
	for (const char *p = t;;) {
		const char *e = p;
		while (*e && *e != ' ')
			e++;
		const int len = (int)(e - p);
		char test[96];
		snprintf(test, sizeof test, "%.*s%s%.*s", n, row, n ? " " : "", len, p);
		if (ui_text_width(2, test) > maxw && n) {
			row[n] = 0;
			ui_text(x, y, 2, col, row);
			y += 26;
			n = snprintf(row, sizeof row, "%.*s", len, p);
		} else {
			n = snprintf(row, sizeof row, "%s", test);
		}
		if (n > 90)
			n = 90;
		if (!*e)
			break;
		p = e + 1;
	}
	row[n] = 0;
	ui_text(x, y, 2, col, row);
}

static void eb_frame(float x, float y, float w, float h, float t) // moldura branca da caixa
{
	ui_rect(x - t, y - t, w + 2 * t, h + 2 * t, 0xFFFFFFFF);
	ui_rect(x, y, w, h, 0xFF000000);
}

static void eb_draw(float x, float y, float sw, float sh)
{
	const float mid = x + sw * 0.5f, k = sh / 560.0f;
	char s[96];
	if (eb.st == EB_SELECT) {
		ui_text_center(mid, y + 24, 3, 0xFFFFFFFF, "CHEFES DE ELYNDRA");
		eb_sprite(eb.id, (eb.t / 12) % (eb.id == 0 ? 2 : 4), mid, y + sh * 0.18f, sh * 0.40f);
		snprintf(s, sizeof s, "<  %s  >", eb_def[eb.id].name);
		ui_text_center(mid, y + sh * 0.60f, 3, eb_def[eb.id].color, s);
		ui_text_center(mid, y + sh * 0.76f, 2, 0xFFFFFFFF, "Esq/Dir escolher   A lutar");
		ui_text_center(mid, y + sh * 0.88f, 2, 0xFFC0B0E0, "Y  ver o prólogo");
		return;
	}
	if (eb.st == EB_WIN || eb.st == EB_LOSE || eb.st == EB_SPARE) {
		const bool ok = eb.st != EB_LOSE;
		ui_text_center(mid, y + sh * 0.30f, 4, eb.st == EB_SPARE ? 0xFFFFFF40 : ok ? 0xFFFFE066 : 0xFFFF5060, eb.st == EB_SPARE ? "POUPADO" : ok ? "VITÓRIA" : "VOCÊ CAIU");
		if (eb.st == EB_LOSE)
			eb_heart(mid, y + sh * 0.5f, 6.0f, 0xFFFF2030);
		ui_text_center(mid, y + sh * 0.68f, 2, 0xFFFFFFFF, "A  voltar aos chefes");
		return;
	}
	// chefe no alto + barra de vida dele
	eb_sprite(eb.id, eb.st == EB_DODGE ? (eb.t / 12) % (eb.id == 0 ? 2 : 4) : 0, mid, y + sh * 0.03f, sh * 0.27f);
	snprintf(s, sizeof s, "%s", eb_def[eb.id].name);
	ui_text(x + 12, y + 8, 2, eb_def[eb.id].color, s);
	const float bw = sw * 0.22f, bf = (float)(eb.boss > 0 ? eb.boss : 0) / (float)eb_def[eb.id].hp;
	ui_rect(x + sw - bw - 12, y + 12, bw, 12, 0xFF601018);
	ui_rect(x + sw - bw - 12, y + 12, bw * bf, 12, 0xFF40E060);
	// caixa de batalha
	const float bx = mid - EB_BW * k * 0.5f, by = y + sh * 0.34f, bwid = EB_BW * k, bh = EB_BH * k;
	eb_frame(bx, by, bwid, bh, 4.0f);
	if (eb.st == EB_DODGE) {
		for (int i = 0; i < EB_SHOTS; i++)
			if (eb.sx[i] >= 0.0f && eb.sx[i] <= EB_BW && eb.sy[i] >= 0.0f && eb.sy[i] <= EB_BH) {
				ui_rect(bx + eb.sx[i] * k - 7, by + eb.sy[i] * k - 7, 14, 14, 0xFFFFFFFF);
				ui_rect(bx + eb.sx[i] * k - 4, by + eb.sy[i] * k - 4, 8, 8, eb_def[eb.id].color);
			}
		if (eb.inv == 0 || (eb.inv / 4) % 2)
			eb_heart(bx + eb.x * k, by + eb.y * k, 3.0f, 0xFFFF2030);
	} else if (eb.st == EB_ATTACK) {
		ui_text_center(mid, by + 6, 2, 0xFFFFE066, "Aperte A no meio!");
		ui_rect(bx + 10, by + bh * 0.4f, bwid - 20, 40, 0xFF302840);
		ui_rect(mid - 16, by + bh * 0.4f, 32, 40, 0xFF40A860);
		ui_rect(bx + 10 + (bwid - 20) * eb.mark - 4, by + bh * 0.4f - 6, 8, 52, 0xFFFFFFFF);
	} else {
		eb_wrap(bx + 14, by + 14, bwid - 28, 0xFFFFFFFF, eb_msg);
	}
	// vida do jogador + menu
	const float my = by + bh + 22;
	ui_text(bx, my, 2, 0xFFFFFFFF, "GUTS");
	ui_rect(bx + 90, my + 2, 60, 18, 0xFFC00020);
	ui_rect(bx + 90, my + 2, 60.0f * (float)(eb.hp > 0 ? eb.hp : 0) / 40.0f, 18, 0xFFFFE020);
	snprintf(s, sizeof s, "%d / 40", eb.hp > 0 ? eb.hp : 0);
	ui_text(bx + 160, my, 2, 0xFFFFFFFF, s);
	static const char *const cmd[3] = { "LUTAR", "AGIR", "PIEDADE" };
	for (int i = 0; i < 3; i++) {
		const float cx = bx + (float)i * (bwid / 3.0f), cw = bwid / 3.0f - 10;
		const bool on = eb.st == EB_MENU && eb.sel == i;
		const uint32_t col = on ? 0xFFFFE020 : 0xFFFF8020;
		ui_rect(cx, my + 34, cw, 4, col);
		ui_rect(cx, my + 34 + 40, cw, 4, col);
		ui_rect(cx, my + 34, 4, 44, col);
		ui_rect(cx + cw - 4, my + 34, 4, 44, col);
		ui_text_center(cx + cw * 0.5f + 8, my + 46, 2, col, cmd[i]);
		if (on)
			eb_heart(cx + 22, my + 56, 2.0f, 0xFFFF2030);
	}
}
