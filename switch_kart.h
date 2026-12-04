// v53: 6 personagens, 6 pistas, música e sons. (v40: KART RACE no Switch. Visto de cima, 3 voltas, 3 rivais. Mistura de ideias de corridas de kart (nome e visual próprios):
// caixas de item (cogumelo, banana, casco teleguiado), frutas que aumentam a velocidade máxima (10 = SUPER) e derrapagem com mini-turbo.
// Controles: RT acelera, LT freia (Cima/Baixo também), Esq/Dir (LB/RB, analógico ou setas) vira, A usa o item. Incluído por switch_hub.h.
#define KT_N 120    // pontos da pista
#define KT_LAPS 3
#define KT_HW 0.065f // meia largura
#define KT_MAXV 0.0066f
#define KT_BAN 8
#define KT_WORLD_W 1.6f

static void mg_end(void);

typedef struct {
	float x, y, ang, v;
	int ci, lap, boost, spin, item, fruit, drift, fin, ai_item_t;
	float skill;
} KKart;
static struct {
	KKart k[4];
	float tx[KT_N], ty[KT_N], nx[KT_N], ny[KT_N];
	int box_t[4], fruit_t[12];
	struct { float x, y; int life; } ban[KT_BAN];
	struct { float x, y; int life, target; } shell;
	int start, done_t, fin_n, track, menu, pick, ch[4];
	float cam;
	bool ready;
} kt;
#define KT_TRACKS 6
#define KT_CHARS 6
typedef struct {
	const char *name, *desc;
	uint32_t col, suit;
	float spd, acc, grip, tb;
	int hat;
} KChar;
static const KChar kt_chars[KT_CHARS] = {
	{ "BOB", "Equilibrado em tudo", 0xFF2878E0, 0xFFF4F4F4, 1.00f, 1.00f, 1.00f, 1.00f, 0 },
	{ "LIA", "Curvas fechadas e firmes", 0xFF30B050, 0xFFE8F8E8, 0.97f, 1.05f, 1.28f, 1.00f, 4 },
	{ "ZECA", "Velocidade máxima alta", 0xFFE0B020, 0xFFFFF4C0, 1.07f, 0.84f, 0.86f, 1.00f, 1 },
	{ "NINA", "Arranca muito rápido", 0xFFE05AA0, 0xFFFFE0F0, 0.97f, 1.35f, 1.00f, 1.00f, 2 },
	{ "TITO", "Pesado e forte", 0xFFE07020, 0xFFFFE8D0, 1.05f, 0.80f, 0.94f, 1.00f, 5 },
	{ "DUDA", "Mini-turbo mais longo", 0xFF8A4AD8, 0xFFEADCFF, 1.00f, 1.00f, 1.05f, 1.45f, 3 },
};
static const int kt_box_i[4] = { 14, 44, 74, 104 };
static const int kt_fruit_i[12] = { 6, 22, 30, 38, 52, 60, 68, 82, 90, 98, 112, 118 };

static void kt_build(void)
{
	static const float kt_cp[KT_TRACKS][10][2] = {
		{ { 0.35f, 0.25f }, { 0.8f, 0.15f }, { 1.25f, 0.25f }, { 1.42f, 0.5f }, { 1.2f, 0.72f }, { 0.95f, 0.55f }, { 0.75f, 0.78f }, { 0.45f, 0.86f }, { 0.2f, 0.7f }, { 0.18f, 0.45f } },
		{ { 0.30f, 0.24f }, { 0.78f, 0.12f }, { 1.22f, 0.20f }, { 1.46f, 0.44f }, { 1.36f, 0.72f }, { 1.04f, 0.88f }, { 0.78f, 0.66f }, { 0.52f, 0.84f }, { 0.22f, 0.74f }, { 0.14f, 0.46f } },
		{ { 0.22f, 0.50f }, { 0.38f, 0.22f }, { 0.72f, 0.14f }, { 1.00f, 0.30f }, { 1.30f, 0.16f }, { 1.50f, 0.45f }, { 1.36f, 0.78f }, { 1.02f, 0.70f }, { 0.72f, 0.88f }, { 0.36f, 0.80f } },
		{ { 0.25f, 0.30f }, { 0.62f, 0.15f }, { 1.00f, 0.24f }, { 1.36f, 0.17f }, { 1.48f, 0.48f }, { 1.24f, 0.64f }, { 1.04f, 0.84f }, { 0.66f, 0.70f }, { 0.40f, 0.88f }, { 0.16f, 0.62f } },
		{ { 0.20f, 0.22f }, { 0.62f, 0.14f }, { 0.82f, 0.38f }, { 1.10f, 0.20f }, { 1.44f, 0.26f }, { 1.46f, 0.64f }, { 1.14f, 0.86f }, { 0.88f, 0.64f }, { 0.50f, 0.86f }, { 0.16f, 0.62f } },
		{ { 0.28f, 0.22f }, { 0.68f, 0.30f }, { 1.02f, 0.12f }, { 1.40f, 0.22f }, { 1.46f, 0.52f }, { 1.24f, 0.62f }, { 1.10f, 0.88f }, { 0.66f, 0.84f }, { 0.40f, 0.62f }, { 0.16f, 0.50f } },
	};
	const float(*cp)[2] = kt_cp[kt.track];
	for (int i = 0; i < KT_N; i++) {
		const float f = (float)i * 10.0f / (float)KT_N;
		const int s = (int)f;
		const float t = f - (float)s, t2 = t * t, t3 = t2 * t;
		const float *p0 = cp[(s + 9) % 10], *p1 = cp[s % 10], *p2 = cp[(s + 1) % 10], *p3 = cp[(s + 2) % 10];
		for (int a = 0; a < 2; a++) {
			const float v = 0.5f * ((2.0f * p1[a]) + (-p0[a] + p2[a]) * t + (2.0f * p0[a] - 5.0f * p1[a] + 4.0f * p2[a] - p3[a]) * t2 + (-p0[a] + 3.0f * p1[a] - 3.0f * p2[a] + p3[a]) * t3);
			if (a == 0)
				kt.tx[i] = v;
			else
				kt.ty[i] = v;
		}
	}
	for (int i = 0; i < KT_N; i++) {
		const int a = (i + KT_N - 1) % KT_N, b = (i + 1) % KT_N;
		float dx = kt.tx[b] - kt.tx[a], dy = kt.ty[b] - kt.ty[a];
		const float l = sqrtf(dx * dx + dy * dy) + 1e-6f;
		dx /= l, dy /= l;
		kt.nx[i] = -dy, kt.ny[i] = dx;
	}
	kt.ready = true;
}

static int kt_near(float x, float y, int ci, float *dist) // ponto mais próximo da linha central, perto do último
{
	int best = ci;
	float bd = 1e9f;
	for (int d = -8; d <= 8; d++) {
		const int i = (ci + d + KT_N) % KT_N;
		const float dx = x - kt.tx[i], dy = y - kt.ty[i], q = dx * dx + dy * dy;
		if (q < bd)
			bd = q, best = i;
	}
	*dist = sqrtf(bd);
	return best;
}

static void kt_setup(void)
{
	kt_build();
	static const int slot[4] = { 2, 0, 1, 3 }; // o jogador (0) larga na segunda fila
	memset(kt.k, 0, sizeof kt.k);
	for (int k = 0; k < 4; k++)
		kt.ch[k] = (kt.pick + k) % KT_CHARS; // o jogador é o 0; os rivais são os 3 seguintes
	memset(kt.ban, 0, sizeof kt.ban);
	memset(&kt.shell, 0, sizeof kt.shell);
	for (int k = 0; k < 4; k++) {
		const int s = slot[k], idx = KT_N - 3 - (s / 2) * 4, a = (idx + 1) % KT_N;
		const float side = (s & 1) ? 0.03f : -0.03f;
		kt.k[k].x = kt.tx[idx] + kt.nx[idx] * side;
		kt.k[k].y = kt.ty[idx] + kt.ny[idx] * side;
		kt.k[k].ang = atan2f(kt.ty[a] - kt.ty[idx], kt.tx[a] - kt.tx[idx]);
		kt.k[k].ci = idx;
		kt.k[k].lap = -1;
		kt.k[k].skill = k == 0 ? 1.0f : 0.90f + 0.03f * (float)k;
	}
	for (int i = 0; i < 4; i++)
		kt.box_t[i] = 0;
	for (int i = 0; i < 12; i++)
		kt.fruit_t[i] = 0;
	kt.start = 0, kt.done_t = 0, kt.fin_n = 0;
	kt.cam = kt.k[0].ang;
}

static void kart_start(void) // abre a escolha de pista; a corrida começa com A
{
	kt.menu = 1;
	kt_setup();
}

static void kt_cam_update(void)
{
	const KKart *const k = &kt.k[0];
	if (k->spin > 0)
		return;
	float d = k->ang - kt.cam;
	while (d > PI_F)
		d -= 2.0f * PI_F;
	while (d < -PI_F)
		d += 2.0f * PI_F;
	kt.cam += d * 0.16f;
}

static void kt_hit(KKart *k)
{
	if (k->spin > 0)
		return;
	k->spin = 55;
	k->v *= 0.4f;
	k->boost = 0;
	k->drift = 0;
}

static int kt_rank_of(int me) // posição atual (1 a 4)
{
	int pos = 1;
	const float m = (float)kt.k[me].lap * KT_N + (float)kt.k[me].ci;
	for (int o = 0; o < 4; o++) {
		if (o == me)
			continue;
		if (kt.k[o].fin ? (!kt.k[me].fin || kt.k[o].fin < kt.k[me].fin) : (!kt.k[me].fin && (float)kt.k[o].lap * KT_N + (float)kt.k[o].ci > m))
			pos++;
	}
	return pos;
}

static void kt_use_item(int me)
{
	KKart *const k = &kt.k[me];
	if (k->item == 1) {
		k->boost = 100;
		sfx_play(SFX_BOOST);
	} else if (k->item == 2) {
		for (int i = 0; i < KT_BAN; i++)
			if (kt.ban[i].life <= 0) {
				kt.ban[i].x = k->x - cosf(k->ang) * 0.045f, kt.ban[i].y = k->y - sinf(k->ang) * 0.045f, kt.ban[i].life = 1800;
				break;
			}
		sfx_play(SFX_DROP);
	} else if (k->item == 3 && kt.shell.life <= 0) {
		int tgt = -1, bd = 1000;
		const float m = (float)k->lap * KT_N + (float)k->ci;
		for (int o = 0; o < 4; o++) {
			const int gap = (int)((float)kt.k[o].lap * KT_N + (float)kt.k[o].ci - m);
			if (o != me && !kt.k[o].fin && gap > 0 && gap < bd)
				bd = gap, tgt = o;
		}
		if (tgt < 0) // ninguém na frente: o casco vai reto
			tgt = -1;
		kt.shell.x = k->x + cosf(k->ang) * 0.04f, kt.shell.y = k->y + sinf(k->ang) * 0.04f, kt.shell.life = 420, kt.shell.target = tgt;
		sfx_play(SFX_PICK);
	}
	k->item = 0;
}

static void kart_update(const RoomPad *p)
{
	if (kt.menu) {
		sfx_music(6);
		if (p->left || p->right) {
			kt.track = (kt.track + (p->left ? KT_TRACKS - 1 : 1)) % KT_TRACKS;
			sfx_play(SFX_PICK);
			kt_setup();
		} else if (p->up || p->down) {
			kt.pick = (kt.pick + (p->up ? KT_CHARS - 1 : 1)) % KT_CHARS;
			sfx_play(SFX_PICK);
			kt_setup();
		} else if (p->a && mg.t > 20) {
			kt.menu = 0;
			sfx_play(SFX_ITEM);
		}
		return;
	}
	kt.start++;
	if (kt.start == 1 || kt.start == 60 || kt.start == 120)
		sfx_play(SFX_BEEP);
	sfx_music(kt.start < 190 ? -1 : kt.track);
	if (kt.start < 190) // 3, 2, 1
		return;
	if (kt.start == 190)
		sfx_play(SFX_GO);
	for (int n = 0; n < 4; n++) {
		KKart *const k = &kt.k[n];
		float steer = 0.0f, gas = 0.0f, brake = 0.0f;
		const KChar *const ch = &kt_chars[kt.ch[n]];
		float maxv = KT_MAXV * k->skill * (n == 0 ? ch->spd : 1.0f + (ch->spd - 1.0f) * 0.5f) * (1.0f + 0.01f * (float)k->fruit);
		if (n > 0) // elástico: rival muito à frente alivia, muito atrás acelera um pouco
			maxv *= 1.0f - clampf(((float)k->lap * KT_N + (float)k->ci - ((float)kt.k[0].lap * KT_N + (float)kt.k[0].ci)) * 0.0012f, -0.05f, 0.05f);
		if (k->fin) { // terminou: segue devagar
			gas = 0.4f;
		} else if (n == 0) {
			steer = clampf(p->strafe + p->turn, -1.0f, 1.0f);
			const float acc = fabsf(p->gas) > 0.1f ? p->gas : p->move; // v56: RT acelera, LT freia (Cima/Baixo e analógico continuam)
			gas = acc > 0.3f ? 1.0f : 0.0f;
			brake = acc < -0.3f ? 1.0f : 0.0f;
			if (p->a && k->item && k->spin <= 0)
				kt_use_item(0);
		} else {
			const int la = (k->ci + 7) % KT_N;
			const float want = atan2f(kt.ty[la] - k->y, kt.tx[la] - k->x);
			float da = want - k->ang;
			while (da > PI_F)
				da -= 2.0f * PI_F;
			while (da < -PI_F)
				da += 2.0f * PI_F;
			steer = clampf(da * 2.2f, -1.0f, 1.0f);
			gas = 1.0f;
			if (fabsf(da) > 0.7f)
				gas = 0.5f;
			if (k->item && ++k->ai_item_t > 120 && mg_rnd() < 0.01f)
				kt_use_item(n), k->ai_item_t = 0;
		}
		float dist;
		k->ci = kt_near(k->x, k->y, k->ci, &dist);
		const bool off = dist > KT_HW + 0.012f;
		if (off)
			maxv *= 0.38f;
		if (k->boost > 0)
			maxv *= 1.6f, k->boost--;
		if (k->spin > 0) {
			k->spin--;
			k->ang += 0.25f;
			k->v *= 0.95f;
		} else {
			// derrapagem: virar forte por um tempo carrega; soltar dá mini-turbo
			if (n == 0 && !k->fin) {
				if (fabsf(steer) > 0.8f && k->v > KT_MAXV * 0.7f && gas > 0.0f)
					k->drift++;
				else if (fabsf(steer) < 0.3f && k->drift > 0) {
					if (k->drift > 90)
						k->boost = (int)(70.0f * ch->tb), sfx_play(SFX_BOOST);
					else if (k->drift > 40)
						k->boost = (int)(40.0f * ch->tb);
					k->drift = 0;
				} else if (fabsf(steer) <= 0.8f && fabsf(steer) >= 0.3f) {
					k->drift = k->drift > 2 ? k->drift - 2 : 0;
				}
			}
			const float grip = 0.040f * ch->grip * (0.35f + 0.65f * clampf(k->v / KT_MAXV, 0.0f, 1.0f)) * (k->drift > 0 ? 1.25f : 1.0f);
			k->ang += steer * grip * (k->v >= 0 ? 1.0f : -1.0f);
			if (gas > 0.0f)
				k->v += (maxv > k->v ? 0.00022f * ch->acc * (k->boost > 0 ? 3.0f : 1.0f) : 0.0f);
			if (brake > 0.0f)
				k->v -= 0.0004f;
			k->v -= k->v * 0.012f; // atrito
			if (k->v > maxv)
				k->v += (maxv - k->v) * 0.08f;
			k->v = clampf(k->v, -0.002f, KT_MAXV * 1.8f);
		}
		k->x += cosf(k->ang) * k->v;
		k->y += sinf(k->ang) * k->v;
		k->x = clampf(k->x, 0.02f, KT_WORLD_W - 0.02f);
		k->y = clampf(k->y, 0.02f, 0.98f);
		// voltas
		const int before = k->ci;
		float d2;
		k->ci = kt_near(k->x, k->y, k->ci, &d2);
		if (before > KT_N * 3 / 4 && k->ci < KT_N / 4)
			k->lap++;
		else if (before < KT_N / 4 && k->ci > KT_N * 3 / 4)
			k->lap--;
		if (k->lap >= KT_LAPS && !k->fin) {
			k->fin = kt.start * 4 + n + 1; // ordem de chegada
			kt.fin_n++;
			if (n == 0)
				sfx_play(SFX_FINISH);
		}
		// batidas entre karts
		for (int o = n + 1; o < 4; o++) {
			const float dx = kt.k[o].x - k->x, dy = kt.k[o].y - k->y, q = dx * dx + dy * dy;
			if (q < 0.0016f && q > 1e-8f) {
				const float l = sqrtf(q), push = (0.04f - l) * 0.5f;
				k->x -= dx / l * push, k->y -= dy / l * push;
				kt.k[o].x += dx / l * push, kt.k[o].y += dy / l * push;
				k->v *= 0.97f, kt.k[o].v *= 0.97f;
			}
		}
		// bananas
		for (int i = 0; i < KT_BAN; i++)
			if (kt.ban[i].life > 0 && (k->x - kt.ban[i].x) * (k->x - kt.ban[i].x) + (k->y - kt.ban[i].y) * (k->y - kt.ban[i].y) < 0.0009f) {
				kt.ban[i].life = 0;
				kt_hit(k);
				if (n == 0)
					sfx_play(SFX_DROP);
			}
		// caixas e frutas
		for (int i = 0; i < 4; i++)
			if (kt.box_t[i] <= 0 && !k->item && (k->x - kt.tx[kt_box_i[i]]) * (k->x - kt.tx[kt_box_i[i]]) + (k->y - kt.ty[kt_box_i[i]]) * (k->y - kt.ty[kt_box_i[i]]) < 0.0016f) {
				kt.box_t[i] = 300;
				const float r = mg_rnd();
				const int pos = kt_rank_of(n);
				k->item = pos >= 3 && r < 0.4f ? 3 : (r < 0.45f ? 1 : (r < 0.8f ? 2 : 3));
				if (n == 0)
					sfx_play(SFX_ITEM);
			}
		for (int i = 0; i < 12; i++) {
			const int j = kt_fruit_i[i];
			const float fx = kt.tx[j] + kt.nx[j] * ((i & 1) ? 0.03f : -0.03f), fy = kt.ty[j] + kt.ny[j] * ((i & 1) ? 0.03f : -0.03f);
			if (kt.fruit_t[i] <= 0 && (k->x - fx) * (k->x - fx) + (k->y - fy) * (k->y - fy) < 0.0012f) {
				kt.fruit_t[i] = 900;
				if (k->fruit < 10)
					k->fruit++;
				if (n == 0)
					sfx_play(SFX_FRUIT);
			}
		}
	}
	for (int i = 0; i < 4; i++)
		if (kt.box_t[i] > 0)
			kt.box_t[i]--;
	for (int i = 0; i < 12; i++)
		if (kt.fruit_t[i] > 0)
			kt.fruit_t[i]--;
	for (int i = 0; i < KT_BAN; i++)
		if (kt.ban[i].life > 0)
			kt.ban[i].life--;
	if (kt.shell.life > 0) { // casco: vai atrás do alvo
		kt.shell.life--;
		float tx = kt.shell.x + 1.0f, ty = kt.shell.y;
		if (kt.shell.target >= 0)
			tx = kt.k[kt.shell.target].x, ty = kt.k[kt.shell.target].y;
		const float dx = tx - kt.shell.x, dy = ty - kt.shell.y, l = sqrtf(dx * dx + dy * dy) + 1e-6f;
		kt.shell.x += dx / l * 0.011f, kt.shell.y += dy / l * 0.011f;
		if (kt.shell.target >= 0 && l < 0.03f) {
			kt_hit(&kt.k[kt.shell.target]);
			kt.shell.life = 0;
			sfx_play(SFX_DROP);
		}
	}
	kt_cam_update();
	// fim: o jogador cruzou a linha ou passaram 150 s
	if (kt.k[0].fin || kt.start > 190 + 150 * 60) {
		if (++kt.done_t > 90) {
			const int pos = kt_rank_of(0);
			const int secs = (kt.start - 190) / 60;
			mg.score = (5 - pos) * 100 + (240 - secs * 2 > 0 ? 240 - secs * 2 : 0);
			mg.score2 = pos;
			mg_end();
		}
	}
}

// ---- desenho 3D: câmera atrás do kart do jogador, pista projetada em perspectiva (estilo corrida clássica) ----
#define KT_VIEW 46
#define KT_CAMH 0.050f
static const struct { const char *name; uint32_t sky_t, sky_b, gr_a, gr_b, road_a, road_b, tree, curb, hill; int kind; } kt_pal[KT_TRACKS] = {
	{ "CIRCUITO VERDE", 0xFF2A6CD0, 0xFFB0DCFA, 0xFF3E9C3C, 0xFF368E36, 0xFF50525A, 0xFF484A52, 0xFF1F7A2A, 0xFFE03030, 0xFF5A8AB0, 0 },
	{ "DESERTO SOLAR", 0xFF3A8CD8, 0xFFFAE4B4, 0xFFD8B462, 0xFFCDA758, 0xFF6C5C4C, 0xFF645444, 0xFF3A8A3A, 0xFFE08020, 0xFFC09060, 1 },
	{ "MONTANHA NEVADA", 0xFF384C80, 0xFFD0DCF2, 0xFFF2F6FA, 0xFFE0E8F2, 0xFF5C6272, 0xFF545A6A, 0xFF2A6A4A, 0xFF3060E0, 0xFF8898B8, 2 },
	{ "PRAIA TROPICAL", 0xFF1E90E8, 0xFFBEEBFF, 0xFFF0D898, 0xFFE6CC86, 0xFF5A5A62, 0xFF52525A, 0xFF2E9A3E, 0xFF20B8C8, 0xFF3AA0A0, 3 },
	{ "CIDADE NEON", 0xFF0A0620, 0xFF5A1A78, 0xFF1A1830, 0xFF14122A, 0xFF2C2C3A, 0xFF242432, 0xFFFF40C8, 0xFF20E0F0, 0xFF2A2060, 4 },
	{ "VULCÃO", 0xFF2A0A0A, 0xFFE04820, 0xFF3A2824, 0xFF30201C, 0xFF48403E, 0xFF3E3634, 0xFF5A3A30, 0xFFFF7020, 0xFF4A2020, 5 },
};
static struct { float cx, cy, ca, sa, ang, x0, y0, x1, y1, hy, fx, hx; } kc;
typedef struct { float s, sx, sy; int type, idx; } KSpr;

static bool kt_proj(float wx, float wy, bool strict, float *sx, float *sy, float *s)
{
	const float dx = wx - kc.cx, dy = wy - kc.cy, r = -dx * kc.sa + dy * kc.ca;
	float f = dx * kc.ca + dy * kc.sa;
	if (strict && f < 0.09f)
		return false;
	if (f < 0.02f)
		f = 0.02f;
	*s = kc.fx / f;
	*sx = kc.hx + r * *s;
	*sy = kc.hy + KT_CAMH * *s;
	return true;
}

static int kt_clip_edge(const float *in, int n, float *out, int axis, float lim, bool keep_hi)
{
	int m = 0;
	for (int i = 0; i < n; i++) {
		const float *a = &in[i * 2], *b = &in[((i + 1) % n) * 2];
		const float da = keep_hi ? a[axis] - lim : lim - a[axis], db = keep_hi ? b[axis] - lim : lim - b[axis];
		if (da >= 0.0f) {
			out[m * 2] = a[0], out[m * 2 + 1] = a[1];
			m++;
		}
		if ((da >= 0.0f) != (db >= 0.0f)) {
			const float t = da / (da - db);
			out[m * 2] = a[0] + (b[0] - a[0]) * t, out[m * 2 + 1] = a[1] + (b[1] - a[1]) * t;
			m++;
		}
	}
	return m;
}

static void kt_poly(const float *p, int n, uint32_t col) // polígono convexo cortado na tela do Switch
{
	float a[48], b[48];
	memcpy(a, p, sizeof(float) * 2 * (size_t)n);
	n = kt_clip_edge(a, n, b, 0, kc.x0, true);
	if (n)
		n = kt_clip_edge(b, n, a, 0, kc.x1, false);
	if (n)
		n = kt_clip_edge(a, n, b, 1, kc.y0, true);
	if (n)
		n = kt_clip_edge(b, n, a, 1, kc.y1, false);
	if (n < 3)
		return;
	const uint32_t c[4] = { col, col, col, col };
	for (int k = 1; k + 1 < n; k += 2) {
		const int k2 = k + 2 < n ? k + 2 : k + 1;
		const float xy[8] = { a[0], a[1], a[k * 2], a[k * 2 + 1], a[(k + 1) * 2], a[(k + 1) * 2 + 1], a[k2 * 2], a[k2 * 2 + 1] };
		ui_quad4(NULL, xy, NULL, c);
	}
}

static void kt_rect(float x, float y, float w, float h, uint32_t col)
{
	const float x1 = fminf(x + w, kc.x1), y1 = fminf(y + h, kc.y1);
	x = fmaxf(x, kc.x0), y = fmaxf(y, kc.y0);
	if (x1 - x >= 0.5f && y1 - y >= 0.5f)
		ui_rect(x, y, x1 - x, y1 - y, col);
}

static void kt_tri(float x, float yb, float hw, float h, uint32_t col)
{
	const float p[6] = { x - hw, yb, x + hw, yb, x, yb - h };
	kt_poly(p, 3, col);
}

static void kt_band(int i, int j, float o0, float o1, uint32_t col, float fog, uint32_t haze) // faixa da pista entre dois pontos
{
	const float ax = kt.tx[i], ay = kt.ty[i], bx = kt.tx[j], by = kt.ty[j];
	const float fi = (ax - kc.cx) * kc.ca + (ay - kc.cy) * kc.sa, fj = (bx - kc.cx) * kc.ca + (by - kc.cy) * kc.sa;
	float t0 = 0.0f, t1 = 1.0f;
	if (fi < 0.05f && fj < 0.05f)
		return;
	if (fi < 0.05f)
		t0 = (0.05f - fi) / (fj - fi);
	else if (fj < 0.05f)
		t1 = (0.05f - fi) / (fj - fi);
	const float qx[2] = { ax + (bx - ax) * t0, ax + (bx - ax) * t1 }, qy[2] = { ay + (by - ay) * t0, ay + (by - ay) * t1 };
	const float nx[2] = { kt.nx[i] + (kt.nx[j] - kt.nx[i]) * t0, kt.nx[i] + (kt.nx[j] - kt.nx[i]) * t1 };
	const float ny[2] = { kt.ny[i] + (kt.ny[j] - kt.ny[i]) * t0, kt.ny[i] + (kt.ny[j] - kt.ny[i]) * t1 };
	const float off[4] = { o0, o0, o1, o1 };
	const int e[4] = { 0, 1, 1, 0 };
	float p[8], s;
	for (int v = 0; v < 4; v++)
		kt_proj(qx[e[v]] + nx[e[v]] * off[v], qy[e[v]] + ny[e[v]] * off[v], false, &p[v * 2], &p[v * 2 + 1], &s);
	kt_poly(p, 4, fog > 0.0f ? ui_mix(col, haze, fog) : col);
}

static float kt_wrap(float a)
{
	while (a > PI_F)
		a -= 2.0f * PI_F;
	while (a < -PI_F)
		a += 2.0f * PI_F;
	return a;
}

static void kt_sky(float x, float y, float sw, float sh)
{
	const int p = kt.track, kd = kt_pal[p].kind;
	ui_gradient(x, y, sw, kc.hy - y + 1, kt_pal[p].sky_t, kt_pal[p].sky_b);
	const float sx = kc.hx + kt_wrap(0.9f - kc.ang) * kc.fx, sy = y + sh * 0.10f;
	if (kd == 4) { // noite: estrelas piscando e lua
		for (int k = 0; k < 40; k++) {
			const float stx = kc.hx + kt_wrap((float)k * 2.399f - kc.ang * 0.5f) * kc.fx;
			kt_rect(stx, y + sh * (0.02f + 0.30f * (float)((k * 37) % 17) / 17.0f), 2, 2, (k + kt.start / 20) % 7 ? 0xFFFFFFFF : 0x70FFFFFF);
		}
		kt_rect(sx - 22, sy - 2, 44, 44, 0x40C0C8FF);
		kt_rect(sx - 15, sy + 5, 30, 30, 0xFFF4F0FF);
		kt_rect(sx - 4, sy + 9, 8, 8, 0xFFD8D4EC);
	} else if (kd == 5) { // vulcão: sol vermelho enorme
		kt_rect(sx - 44, sy - 10, 88, 88, 0x50FF6020);
		kt_rect(sx - 28, sy + 6, 56, 56, 0xFFFF9040);
	} else { // sol
		kt_rect(sx - 22, sy, 44, 44, 0x60FFF4C0);
		kt_rect(sx - 15, sy + 7, 30, 30, 0xFFFFF0B0);
	}
	if (kd != 4)
		for (int k = 0; k < 8; k++) { // nuvens (no vulcão: fumaça)
			const float cx = kc.hx + kt_wrap((float)k * 0.8f + 0.3f - kc.ang * 0.7f) * kc.fx, cy = y + sh * (0.07f + 0.05f * (float)(k % 3));
			const uint32_t cc = kd == 5 ? 0xB0401810 : 0xC0FFFFFF;
			kt_rect(cx - 40, cy + 8, 80, 12, cc);
			kt_rect(cx - 26, cy, 52, 12, cc);
		}
	if (kd == 3) { // mar no horizonte
		kt_rect(x, kc.hy - sh * 0.045f, sw, sh * 0.045f + 1, 0xFF28B0E0);
		kt_rect(x, kc.hy - sh * 0.045f, sw, 2, 0xFF9CEBFF);
	}
	for (int layer = 0; layer < 2; layer++)
		for (int k = 0; k < (kd == 4 ? 24 : 13); k++) {
			const float a = (float)k * 2.0f * PI_F / (float)(kd == 4 ? 24 : 13) + (layer ? 0.2f : 0.0f);
			const float mx = kc.hx + kt_wrap(a - kc.ang) * kc.fx;
			if (kd == 4) { // prédios com janelas
				const float bw = sw * 0.045f, bh = sh * (0.05f + 0.10f * (float)((k * 7 + layer * 5) % 5) / 4.0f) * (layer ? 0.8f : 1.2f);
				if (mx < x - bw || mx > x + sw + bw)
					continue;
				kt_rect(mx - bw, kc.hy - bh, bw * 2.0f, bh + 1.0f, layer ? 0xFF2A1A50 : 0xFF1A1038);
				if (!layer)
					for (int r = 0; r < 4; r++)
						for (int c = 0; c < 3; c++)
							if ((k + r * 3 + c * 5) % 3 == 0)
								kt_rect(mx - bw * 0.7f + (float)c * bw * 0.55f, kc.hy - bh + 4.0f + (float)r * bh * 0.22f, 4, 5, (k + r) & 1 ? 0xFFFFD060 : 0xFFFF60D0);
				continue;
			}
			const float mh = sh * (0.07f + 0.05f * (float)((k * 5 + layer * 3) % 4) / 3.0f) * (layer ? 0.8f : 1.2f) * (kd == 3 ? 0.45f : 1.0f), bw = sw * 0.13f;
			if (mx < x - bw || mx > x + sw + bw)
				continue;
			const uint32_t c = ui_mix(kt_pal[p].hill, kt_pal[p].sky_b, layer ? 0.55f : 0.25f);
			const uint32_t cap = kd == 5 ? 0xFFFF7A20 : 0xFFF4F8FF;
			for (int m = 0; m < 8; m++) {
				const float hw = bw * (1.0f - (float)m / 8.0f);
				const bool top = m >= 6 && (kd == 2 || (!layer && (kd == 0 || kd == 5)));
				kt_rect(mx - hw, kc.hy - (float)(m + 1) * mh / 8.0f, hw * 2.0f, mh / 8.0f + 1.0f, top ? cap : c);
			}
		}
}

static void kt_tree(float sx, float sy, float s, int kind, uint32_t col, int var)
{
	const float u = 0.001f * s;
	kt_rect(sx - 14 * u, sy - 2 * u, 28 * u, 3 * u, 0x40000000);
	if (kind == 3) { // palmeira
		kt_rect(sx - 4 * u, sy - 62 * u, 8 * u, 62 * u, 0xFF8A5A2A);
		kt_rect(sx - 4 * u, sy - 44 * u, 8 * u, 3 * u, 0xFF6A4220);
		kt_rect(sx - 4 * u, sy - 24 * u, 8 * u, 3 * u, 0xFF6A4220);
		kt_rect(sx - 12 * u, sy - 74 * u, 24 * u, 8 * u, col);
		kt_rect(sx - 36 * u, sy - 68 * u, 26 * u, 6 * u, col);
		kt_rect(sx + 10 * u, sy - 68 * u, 26 * u, 6 * u, col);
		kt_tri(sx - 34 * u, sy - 62 * u, 5 * u, -16 * u, ui_mix(col, 0xFF000000, 0.25f));
		kt_tri(sx + 34 * u, sy - 62 * u, 5 * u, -16 * u, ui_mix(col, 0xFF000000, 0.25f));
		kt_tri(sx, sy - 74 * u, 10 * u, 14 * u, ui_mix(col, 0xFFFFFFFF, 0.25f));
		kt_rect(sx - 6 * u, sy - 64 * u, 4 * u, 4 * u, 0xFF4A3018);
		kt_rect(sx + 2 * u, sy - 64 * u, 4 * u, 4 * u, 0xFF4A3018);
		return;
	}
	if (kind == 4) { // poste com letreiro neon
		const uint32_t g = (var >> 2) & 1 ? 0xFF20E0F0 : col;
		kt_rect(sx - 28 * u, sy - 98 * u, 56 * u, 36 * u, ui_alpha(g, 0x30));
		kt_rect(sx - 3 * u, sy - 80 * u, 6 * u, 80 * u, 0xFF30304A);
		kt_rect(sx - 22 * u, sy - 90 * u, 44 * u, 22 * u, 0xFF14122A);
		kt_rect(sx - 20 * u, sy - 88 * u, 40 * u, 18 * u, ui_alpha(g, 0x90));
		kt_rect(sx - 16 * u, sy - 84 * u, 32 * u, 10 * u, g);
		return;
	}
	if (kind == 5) { // rocha vulcânica com brasa
		kt_tri(sx, sy, 30 * u, 46 * u, col);
		kt_tri(sx + 6 * u, sy, 18 * u, 34 * u, ui_mix(col, 0xFF000000, 0.3f));
		kt_rect(sx - 2 * u, sy - 26 * u, 4 * u, 18 * u, 0xFFFF7020);
		if ((var >> 2) & 1)
			kt_rect(sx - 22 * u, sy - 4 * u, 44 * u, 5 * u, 0x80FF5010);
		return;
	}
	if (kind == 1) { // cacto
		kt_rect(sx - 6 * u, sy - 70 * u, 12 * u, 70 * u, col);
		kt_rect(sx - 6 * u, sy - 70 * u, 4 * u, 70 * u, ui_mix(col, 0xFFFFFFFF, 0.3f));
		kt_rect(sx - 22 * u, sy - 48 * u, 16 * u, 8 * u, col);
		kt_rect(sx - 22 * u, sy - 62 * u, 8 * u, 22 * u, col);
		if (var & 1) {
			kt_rect(sx + 6 * u, sy - 38 * u, 16 * u, 8 * u, col);
			kt_rect(sx + 14 * u, sy - 54 * u, 8 * u, 22 * u, col);
		}
		return;
	}
	kt_rect(sx - 5 * u, sy - 26 * u, 10 * u, 26 * u, 0xFF6A4220);
	kt_tri(sx, sy - 14 * u, 36 * u, 46 * u, col);
	kt_tri(sx, sy - 40 * u, 30 * u, 44 * u, ui_mix(col, 0xFFFFFFFF, 0.12f));
	kt_tri(sx, sy - 66 * u, 22 * u, 38 * u, ui_mix(col, 0xFFFFFFFF, 0.25f));
	if (kind == 2) {
		kt_tri(sx, sy - 82 * u, 13 * u, 22 * u, 0xFFF8FCFF);
		kt_tri(sx, sy - 54 * u, 16 * u, 14 * u, 0xFFF0F6FF);
	}
}

static void kt_kart_spr(float sx, float sy, float s, const KKart *k, int n)
{
	const float u = 0.001f * s, rel = k->ang - kc.ang, cr = fabsf(cosf(rel)), sr = sinf(rel);
	const float w = 42.0f * u * (0.55f + 0.45f * cr), lean = sr * 12.0f * u;
	const KChar *const ch = &kt_chars[kt.ch[n]];
	uint32_t col = ch->col;
	if (k->spin > 0 && ((k->spin / 3) & 1))
		col = ui_mix(col, 0xFFFFFFFF, 0.6f);
	const uint32_t dark = ui_mix(col, 0xFF000000, 0.45f), light = ui_mix(col, 0xFFFFFFFF, 0.45f);
	kt_rect(sx - w * 0.65f, sy - 5 * u, w * 1.3f, 9 * u, 0x60000000);
	if (k->boost > 0) { // chamas do escapamento
		const float fl = 12.0f * u + 5.0f * u * sinf((float)k->boost * 1.7f);
		kt_tri(sx - 9 * u, sy - 6 * u, 4 * u, -fl, 0xFFFFC030);
		kt_tri(sx + 9 * u, sy - 6 * u, 4 * u, -fl, 0xFFFFC030);
		kt_tri(sx - 9 * u, sy - 6 * u, 2 * u, -fl * 0.6f, 0xFFFFFFFF);
		kt_tri(sx + 9 * u, sy - 6 * u, 2 * u, -fl * 0.6f, 0xFFFFFFFF);
	}
	kt_rect(sx - w * 0.60f, sy - 18 * u, 11 * u, 18 * u, 0xFF161616); // rodas traseiras
	kt_rect(sx + w * 0.60f - 11 * u, sy - 18 * u, 11 * u, 18 * u, 0xFF161616);
	kt_rect(sx - w * 0.60f + 2 * u, sy - 16 * u, 3 * u, 14 * u, 0xFF404040);
	kt_rect(sx + w * 0.60f - 9 * u, sy - 16 * u, 3 * u, 14 * u, 0xFF404040);
	kt_rect(sx - w * 0.46f, sy - 24 * u, w * 0.92f, 17 * u, dark); // carroceria
	kt_rect(sx - w * 0.46f, sy - 27 * u, w * 0.92f, 12 * u, col);
	kt_rect(sx - w * 0.46f, sy - 27 * u, w * 0.92f, 3 * u, light);
	kt_rect(sx - 4 * u, sy - 20 * u, 8 * u, 6 * u, 0xFF202020); // placa/escape
	kt_rect(sx - w * 0.52f, sy - 38 * u, w * 1.04f, 5 * u, dark); // aerofólio
	kt_rect(sx - w * 0.52f, sy - 38 * u, w * 1.04f, 2 * u, light);
	kt_rect(sx - w * 0.40f, sy - 34 * u, 4 * u, 9 * u, 0xFF303030);
	kt_rect(sx + w * 0.40f - 4 * u, sy - 34 * u, 4 * u, 9 * u, 0xFF303030);
	kt_rect(sx - 8 * u + lean, sy - 42 * u, 16 * u, 16 * u, ch->suit); // tronco
	kt_rect(sx - 7 * u + lean, sy - 56 * u, 14 * u, 14 * u, col); // capacete
	kt_rect(sx - 7 * u + lean, sy - 56 * u, 14 * u, 4 * u, light);
	kt_rect(sx - 5 * u + lean * 1.2f, sy - 50 * u, 10 * u, 5 * u, 0xFF101820);
	switch (ch->hat) { // detalhe do capacete de cada personagem
	case 1: kt_rect(sx - 9 * u + lean, sy - 52 * u, 18 * u, 3 * u, dark); break; // boné com aba
	case 2: kt_rect(sx - 9 * u + lean, sy - 62 * u, 4 * u, 7 * u, col); kt_rect(sx + 5 * u + lean, sy - 62 * u, 4 * u, 7 * u, col); break; // orelhas
	case 3: for (int c = -1; c <= 1; c++) kt_tri(sx + (float)c * 5 * u + lean, sy - 56 * u, 2 * u, 8 * u, 0xFFFFD020); break; // coroa
	case 4: kt_rect(sx + 7 * u + lean, sy - 54 * u, 6 * u, 11 * u, light); break; // rabo de cavalo
	case 5: kt_rect(sx - 2 * u + lean, sy - 56 * u, 4 * u, 14 * u, 0xFFFFFFFF); break; // faixa
	default: break;
	}
	if (k->drift > 40) {
		const uint32_t sp = k->drift > 90 ? 0xFFFF6030 : 0xFF40B0FF;
		kt_rect(sx - w * 0.6f - 6 * u, sy - 6 * u, 6 * u, 6 * u, sp);
		kt_rect(sx + w * 0.6f, sy - 6 * u, 6 * u, 6 * u, sp);
	}
	if (n > 0 && u > 0.9f && sx > kc.x0 + 20 && sx < kc.x1 - 20 && sy - 70 * u > kc.y0 + 4)
		ui_text_center(sx, sy - 70 * u, 1, 0xFFFFFFFF, ch->name);
}

static void kt_pickup_spr(int type, float sx, float sy, float s, int i)
{
	const float u = 0.001f * s, t = (float)kt.start;
	if (type == 1) { // caixa de item
		const float bob = 4.0f * u * sinf(t * 0.08f + (float)i), w = 30.0f * u * (0.5f + 0.5f * fabsf(cosf(t * 0.04f + (float)i)));
		kt_rect(sx - 14 * u, sy - 3 * u, 28 * u, 5 * u, 0x50000000);
		kt_rect(sx - w * 0.5f - 2 * u, sy - 40 * u - bob, w + 4 * u, 34 * u, 0xFFFFD020);
		kt_rect(sx - w * 0.5f, sy - 38 * u - bob, w, 30 * u, 0xFF2060E0);
		kt_rect(sx - w * 0.5f, sy - 38 * u - bob, w, 5 * u, 0xFF70A0FF);
		if (u > 0.8f && sx > kc.x0 + 12 && sx < kc.x1 - 12 && sy - 30 * u > kc.y0)
			ui_text_center(sx, sy - 30 * u - bob, u > 1.8f ? 2 : 1, 0xFFFFFFFF, "?");
	} else if (type == 2) { // fruta
		const float bob = 3.0f * u * sinf(t * 0.1f + (float)i);
		kt_rect(sx - 9 * u, sy - 2 * u, 18 * u, 4 * u, 0x40000000);
		kt_rect(sx - 8 * u, sy - 26 * u - bob, 16 * u, 18 * u, 0xFFFF8A1C);
		kt_rect(sx - 10 * u, sy - 23 * u - bob, 20 * u, 12 * u, 0xFFFF8A1C);
		kt_rect(sx - 6 * u, sy - 24 * u - bob, 5 * u, 5 * u, 0xFFFFD090);
		kt_rect(sx - 1 * u, sy - 32 * u - bob, 9 * u, 6 * u, 0xFF40C040);
	} else if (type == 3) { // banana
		kt_rect(sx - 10 * u, sy - 3 * u, 20 * u, 5 * u, 0x40000000);
		kt_rect(sx - 8 * u, sy - 14 * u, 16 * u, 11 * u, 0xFFFFE030);
		kt_rect(sx - 4 * u, sy - 24 * u, 8 * u, 12 * u, 0xFFFFE030);
		kt_rect(sx - 2 * u, sy - 28 * u, 5 * u, 5 * u, 0xFF806010);
		kt_rect(sx - 8 * u, sy - 14 * u, 16 * u, 2 * u, 0xFFFFF4A0);
	} else { // casco
		kt_rect(sx - 11 * u, sy - 3 * u, 22 * u, 5 * u, 0x50000000);
		kt_rect(sx - 11 * u, sy - 24 * u, 22 * u, 18 * u, 0xFFE02828);
		kt_rect(sx - 8 * u, sy - 28 * u, 16 * u, 24 * u, 0xFFE02828);
		kt_rect(sx - 8 * u, sy - 20 * u, 16 * u, 5 * u, 0xFFF4F4F4);
		kt_rect(sx - 5 * u, sy - 26 * u, 5 * u, 5 * u, 0xFFFF9090);
	}
}

static void kt_gate(float sx, float sy, float s) // pórtico de largada
{
	const float u = 0.001f * s, hs = 0.105f * s, top = 95.0f * u;
	kt_rect(sx - hs - 6 * u, sy - top, 12 * u, top, 0xFFE8E8E8);
	kt_rect(sx + hs - 6 * u, sy - top, 12 * u, top, 0xFFE8E8E8);
	kt_rect(sx - hs - 6 * u, sy - top - 4 * u, 2.0f * hs + 12 * u, 22 * u, 0xFF181818);
	for (int c = 0; c < 12; c++)
		kt_rect(sx - hs + (float)c * hs / 6.0f, sy - top - 2 * u + (float)(c & 1) * 9 * u, hs / 6.0f, 9 * u, 0xFFF4F4F4);
	for (int c = 0; c < 12; c++)
		kt_rect(sx - hs + (float)c * hs / 6.0f, sy - top - 2 * u + (float)((c + 1) & 1) * 9 * u, hs / 6.0f, 9 * u, 0xFF181818);
}

static void kt_icon(float cx, float cy, float u, int item)
{
	if (item == 1) { // turbo: cogumelo
		kt_rect(cx - 16 * u, cy - 10 * u, 32 * u, 14 * u, 0xFFE03030);
		kt_rect(cx - 10 * u, cy - 16 * u, 20 * u, 8 * u, 0xFFE03030);
		kt_rect(cx - 6 * u, cy - 14 * u, 8 * u, 6 * u, 0xFFFFFFFF);
		kt_rect(cx - 8 * u, cy + 4 * u, 16 * u, 12 * u, 0xFFF4E4C0);
	} else if (item == 2) { // banana
		kt_rect(cx - 10 * u, cy - 4 * u, 20 * u, 14 * u, 0xFFFFE030);
		kt_rect(cx - 6 * u, cy - 14 * u, 10 * u, 12 * u, 0xFFFFE030);
		kt_rect(cx - 3 * u, cy - 18 * u, 6 * u, 6 * u, 0xFF806010);
	} else if (item == 3) { // casco teleguiado
		kt_rect(cx - 14 * u, cy - 10 * u, 28 * u, 22 * u, 0xFFE02828);
		kt_rect(cx - 10 * u, cy - 14 * u, 20 * u, 30 * u, 0xFFE02828);
		kt_rect(cx - 10 * u, cy - 4 * u, 20 * u, 6 * u, 0xFFF4F4F4);
	}
}

static void kart_draw(float x, float y, float sw, float sh)
{
	char s[64];
	const KKart *const me = &kt.k[0];
	const int pal = kt.track;
	const float back = 0.10f + 0.045f * clampf(me->v / KT_MAXV, 0.0f, 1.6f);
	kc.x0 = x, kc.y0 = y, kc.x1 = x + sw, kc.y1 = y + sh;
	kc.hx = x + sw * 0.5f, kc.hy = y + sh * 0.40f, kc.fx = sw * 0.50f;
	kc.ang = kt.cam, kc.ca = cosf(kt.cam), kc.sa = sinf(kt.cam);
	kc.cx = me->x - kc.ca * back, kc.cy = me->y - kc.sa * back;
	const uint32_t haze = kt_pal[pal].sky_b;
	kt_sky(x, y, sw, sh);
	ui_gradient(x, kc.hy, sw, y + sh - kc.hy, ui_mix(kt_pal[pal].gr_a, haze, 0.6f), kt_pal[pal].gr_a);
	const int c0 = me->ci;
	for (int d = KT_VIEW; d >= -4; d--) { // da pista mais longe para a mais perto
		const int i = (c0 + d + KT_N) % KT_N, j = (i + 1) % KT_N;
		const float fog = d > 0 ? 0.85f * (float)(d * d) / (float)(KT_VIEW * KT_VIEW) : 0.0f;
		const bool alt = (i / 2) & 1;
		kt_band(i, j, KT_HW + 0.016f, 0.34f, (i / 3) & 1 ? kt_pal[pal].gr_a : kt_pal[pal].gr_b, fog, haze);
		kt_band(i, j, -0.34f, -KT_HW - 0.016f, (i / 3) & 1 ? kt_pal[pal].gr_a : kt_pal[pal].gr_b, fog, haze);
		kt_band(i, j, KT_HW, KT_HW + 0.016f, alt ? kt_pal[pal].curb : 0xFFF2F2F2, fog, haze);
		kt_band(i, j, -KT_HW - 0.016f, -KT_HW, alt ? kt_pal[pal].curb : 0xFFF2F2F2, fog, haze);
		kt_band(i, j, -KT_HW, KT_HW, alt ? kt_pal[pal].road_a : kt_pal[pal].road_b, fog, haze);
		if ((i % 4) < 2)
			kt_band(i, j, -0.004f, 0.004f, 0xFFE8E8D8, fog, haze);
		if (i < 2)
			for (int c = 0; c < 8; c++)
				kt_band(i, j, -KT_HW + KT_HW * 0.25f * (float)c, -KT_HW + KT_HW * 0.25f * (float)(c + 1), ((c + i) & 1) ? 0xFF101010 : 0xFFF4F4F4, fog, haze);
	}
	// objetos (árvores, caixas, frutas, bananas, karts, casco): do mais longe ao mais perto
	KSpr sp[96];
	int ns = 0;
	float px, py, ps;
	for (int d = 0; d <= KT_VIEW && ns < 80; d++) {
		const int i = (c0 + d) % KT_N;
		if (i % 4 == 1 || i % 4 == 3) {
			const float off = (i % 4 == 1 ? -1.0f : 1.0f) * (KT_HW + 0.10f + 0.04f * (float)((i * 7) % 3));
			if (kt_proj(kt.tx[i] + kt.nx[i] * off, kt.ty[i] + kt.ny[i] * off, true, &px, &py, &ps))
				sp[ns++] = (KSpr){ ps, px, py, 5, i };
		}
		if (i == 0 && kt_proj(kt.tx[0], kt.ty[0], true, &px, &py, &ps))
			sp[ns++] = (KSpr){ ps, px, py, 6, 0 };
	}
	for (int i = 0; i < 4; i++)
		if (kt.box_t[i] <= 0 && kt_proj(kt.tx[kt_box_i[i]], kt.ty[kt_box_i[i]], true, &px, &py, &ps))
			sp[ns++] = (KSpr){ ps, px, py, 1, i };
	for (int i = 0; i < 12; i++) {
		const int j = kt_fruit_i[i];
		const float o = (i & 1) ? 0.03f : -0.03f;
		if (kt.fruit_t[i] <= 0 && kt_proj(kt.tx[j] + kt.nx[j] * o, kt.ty[j] + kt.ny[j] * o, true, &px, &py, &ps))
			sp[ns++] = (KSpr){ ps, px, py, 2, i };
	}
	for (int i = 0; i < KT_BAN; i++)
		if (kt.ban[i].life > 0 && kt_proj(kt.ban[i].x, kt.ban[i].y, true, &px, &py, &ps))
			sp[ns++] = (KSpr){ ps, px, py, 3, i };
	if (kt.shell.life > 0 && kt_proj(kt.shell.x, kt.shell.y, true, &px, &py, &ps))
		sp[ns++] = (KSpr){ ps, px, py, 4, 0 };
	for (int n = 0; n < 4; n++)
		if (kt_proj(kt.k[n].x, kt.k[n].y, true, &px, &py, &ps))
			sp[ns++] = (KSpr){ ps, px, py, 0, n };
	for (int a = 1; a < ns; a++) { // ordena por escala (longe primeiro)
		const KSpr t = sp[a];
		int b = a - 1;
		while (b >= 0 && sp[b].s > t.s)
			sp[b + 1] = sp[b], b--;
		sp[b + 1] = t;
	}
	for (int a = 0; a < ns; a++) {
		const KSpr *const q = &sp[a];
		if (q->type == 0)
			kt_kart_spr(q->sx, q->sy, q->s, &kt.k[q->idx], q->idx);
		else if (q->type == 5)
			kt_tree(q->sx, q->sy, q->s, kt_pal[pal].kind, kt_pal[pal].tree, q->idx);
		else if (q->type == 6)
			kt_gate(q->sx, q->sy, q->s);
		else
			kt_pickup_spr(q->type, q->sx, q->sy, q->s, q->idx);
	}
	// painel
	const int lap = me->lap < 0 ? 1 : (me->lap >= KT_LAPS ? KT_LAPS : me->lap + 1);
	ui_rect(x + 8, y + 8, 250, 62, 0xA0000000);
	snprintf(s, sizeof s, "%dº", kt_rank_of(0));
	ui_text(x + 16, y + 14, 5, 0xFFFFE030, s);
	snprintf(s, sizeof s, "VOLTA %d/%d", lap, KT_LAPS);
	ui_text(x + 110, y + 16, 2, 0xFFFFFFFF, s);
	for (int i = 0; i < 10; i++) // frutas coletadas (10 = SUPER)
		ui_rect(x + 110 + (float)i * 14, y + 44, 11, 11, i < me->fruit ? (me->fruit >= 10 ? 0xFFFFE030 : 0xFFFF8A1C) : 0xFF302010);
	const int secs = kt.start > 190 ? (kt.start - 190) / 60 : 0;
	snprintf(s, sizeof s, "%d:%02d", secs / 60, secs % 60);
	ui_rect(x + sw - 98, y + 8, 90, 28, 0xA0000000);
	ui_text(x + sw - 90, y + 14, 2, 0xFFFFFFFF, s);
	// minimapa
	const float mw = 100.0f, mx = x + sw - mw - 10, my = y + 44, ms = mw / KT_WORLD_W;
	ui_rect(mx - 4, my - 4, mw + 8, ms + 8, 0x80000000);
	for (int i = 0; i < KT_N; i += 2)
		ui_rect(mx + kt.tx[i] * ms - 1, my + kt.ty[i] * ms - 1, 3, 3, 0xFFB0B8C8);
	for (int n = 3; n >= 0; n--)
		ui_rect(mx + kt.k[n].x * ms - 3, my + kt.k[n].y * ms - 3, n == 0 ? 7 : 5, n == 0 ? 7 : 5, kt_chars[kt.ch[n]].col);
	// velocímetro e item
	const float vf = clampf(me->v / (KT_MAXV * 1.6f), 0.0f, 1.0f);
	ui_rect(x + 12, y + sh - 30, 134, 16, 0xA0000000);
	ui_rect(x + 15, y + sh - 27, 128.0f * vf, 10, vf > 0.8f ? 0xFFFF6030 : 0xFF40E060);
	snprintf(s, sizeof s, "%d km/h", (int)(me->v / KT_MAXV * 120.0f));
	ui_text(x + 14, y + sh - 50, 1, 0xFFFFFFFF, s);
	ui_rect(x + sw - 76, y + sh - 76, 64, 64, 0xB0000000);
	ui_rect(x + sw - 73, y + sh - 73, 58, 58, 0xFF202838);
	if (me->item)
		kt_icon(x + sw - 44, y + sh - 44, 1.2f, me->item);
	else
		ui_text_center(x + sw - 44, y + sh - 48, 1, 0xFF607080, "item");
	// sentido errado
	{
		const int a = (me->ci + 1) % KT_N;
		if (!me->fin && me->v > 0.001f && (kt.tx[a] - kt.tx[me->ci]) * cosf(me->ang) + (kt.ty[a] - kt.ty[me->ci]) * sinf(me->ang) < -0.008f && (kt.start / 20) % 2)
			ui_text_center(x + sw * 0.5f, y + sh * 0.2f, 3, 0xFFFF4040, "SENTIDO ERRADO!");
	}
	if (kt.menu) {
		const float px = x + sw * 0.08f, py = y + sh * 0.04f, pw = sw * 0.84f, ph = sh * 0.80f;
		const KChar *const ch = &kt_chars[kt.pick];
		ui_rect(px, py, pw, ph, 0xE8101420);
		ui_rect(px, py, pw, 4, ch->col);
		ui_text_center(px + pw * 0.5f, py + 12, 4, 0xFFFFE030, "KART RACE");
		snprintf(s, sizeof s, "<  %s  >   %d/%d", kt_pal[pal].name, kt.track + 1, KT_TRACKS);
		ui_text_center(px + pw * 0.5f, py + ph * 0.17f, 3, 0xFF7FE0FF, s);
		KKart pv;
		memset(&pv, 0, sizeof pv);
		pv.ang = kc.ang;
		kt_rect(px + pw * 0.07f, py + ph * 0.28f, pw * 0.36f, ph * 0.38f, 0x40000000);
		kt_kart_spr(px + pw * 0.25f, py + ph * 0.62f, 2000.0f, &pv, 0);
		ui_text(px + pw * 0.48f, py + ph * 0.28f, 4, ch->col, ch->name);
		ui_text(px + pw * 0.48f, py + ph * 0.41f, 1, 0xFFC0C8D8, ch->desc);
		static const char *const lab[4] = { "VELOCIDADE", "ARRANQUE", "CURVA", "MINI-TURBO" };
		const float val[4] = { (ch->spd - 0.90f) / 0.20f, (ch->acc - 0.70f) / 0.70f, (ch->grip - 0.80f) / 0.50f, (ch->tb - 0.90f) / 0.70f };
		for (int i = 0; i < 4; i++) {
			const float by = py + ph * (0.49f + 0.065f * (float)i), v = clampf(val[i], 0.08f, 1.0f);
			ui_text(px + pw * 0.48f, by, 1, 0xFFFFFFFF, lab[i]);
			ui_rect(px + pw * 0.66f, by, pw * 0.28f, 10, 0xFF202838);
			ui_rect(px + pw * 0.66f, by, pw * 0.28f * v, 10, ui_mix(0xFFFF8A1C, 0xFF40E060, v));
		}
		const float tw = pw / (float)KT_CHARS, ty = py + ph * 0.76f;
		for (int i = 0; i < KT_CHARS; i++) {
			const float tx = px + tw * (float)i + 4;
			ui_rect(tx, ty, tw - 8, 26, i == kt.pick ? 0xFFFFFFFF : 0xFF303848);
			ui_rect(tx + 2, ty + 2, tw - 12, 22, i == kt.pick ? kt_chars[i].col : ui_mix(kt_chars[i].col, 0xFF000000, 0.55f));
			ui_text_center(tx + (tw - 8) * 0.5f, ty + 9, 1, 0xFFFFFFFF, kt_chars[i].name);
		}
		snprintf(s, sizeof s, "%d voltas  -  3 rivais  -  caixas e frutas", KT_LAPS);
		ui_text_center(px + pw * 0.5f, py + ph * 0.855f, 1, 0xFFC0C8D8, s);
		ui_text_center(px + pw * 0.5f, py + ph * 0.91f, 2, 0xFF40E060, "A  largar");
	} else if (kt.start < 190) {
		const int n = 3 - kt.start / 60;
		snprintf(s, sizeof s, "%d", n > 0 ? n : 1);
		ui_text_center(x + sw * 0.5f, y + sh * 0.30f, 8, 0xFFFFE030, s);
	} else if (kt.start < 250) {
		ui_text_center(x + sw * 0.5f, y + sh * 0.30f, 6, 0xFF40E060, "VAI!");
	}
	if (me->fin) { // classificação
		const float qx = x + sw * 0.5f - 110, qy = y + sh * 0.06f;
		ui_rect(qx, qy, 220, 92, 0xB0000000);
		for (int pos = 1; pos <= 4; pos++)
			for (int n = 0; n < 4; n++)
				if (kt_rank_of(n) == pos) {
					const float ry = qy + 6 + (float)(pos - 1) * 21;
					ui_rect(qx + 8, ry + 2, 12, 12, kt_chars[kt.ch[n]].col);
					snprintf(s, sizeof s, "%dº  %s%s", pos, kt_chars[kt.ch[n]].name, n == 0 ? "  (você)" : "");
					ui_text(qx + 28, ry, 2, n == 0 ? 0xFFFFE030 : 0xFFFFFFFF, s);
				}
	}
	if (me->fin && !mg.over) {
		snprintf(s, sizeof s, "%dº LUGAR!", kt_rank_of(0));
		ui_text_center(x + sw * 0.5f, y + sh * 0.30f, 5, 0xFFFFE030, s);
	}
}
