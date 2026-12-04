// v45: GARAGEM com um carro quebrado, montado peça por peça (estilo My Summer Car).
// As peças são compradas na aba "AutoPeças" do PC (anexo), chegam em caixas na garagem e são instaladas com A olhando para o carro.
// Rádio de lei: toca-fitas/rádio FM no painel; instalado, D-pad Direita senta no carro e usa o modo rádio (o mesmo das rádios do quarto).
// Incluído só pelo room.c (depois de room_deco.h). Constantes GX0/GRZ/GD_ZA/GD_ZB estão em room_annex.h.
#ifndef ROOM_GARAGE_H
#define ROOM_GARAGE_H

#define CX (-8.7f) // centro do carro (frente para o oeste, -x)
#define CZ 0.0f
#define CAR_PATH "game:/xplayer_garagem.dat"

enum { P_MOTOR, P_CAMBIO, P_RADIADOR, P_BATERIA, P_ESCAPE, P_TANQUE, P_RDE, P_RDD, P_RTE, P_RTD, P_CAPO, P_PE, P_PD, P_VIDRO, P_FAROIS,
	P_BANCOS, P_VOLANTE, P_RADIO, CAR_N };

static const struct { const char *name; int price; unsigned need; } cpart[CAR_N] = {
	{ "Motor 1.0 (bloco e cabeçote)", 700, 0 },
	{ "Câmbio de 4 marchas", 350, 1u << P_MOTOR },
	{ "Radiador", 150, 1u << P_MOTOR },
	{ "Bateria 60Ah", 120, 0 },
	{ "Escapamento completo", 180, 1u << P_CAMBIO },
	{ "Tanque de combustível", 110, 0 },
	{ "Roda dianteira esquerda", 90, 0 },
	{ "Roda dianteira direita", 90, 0 },
	{ "Roda traseira esquerda", 90, 0 },
	{ "Roda traseira direita", 90, 0 },
	{ "Capô", 160, (1u << P_MOTOR) | (1u << P_RADIADOR) | (1u << P_BATERIA) },
	{ "Porta esquerda", 140, 0 },
	{ "Porta direita", 140, 0 },
	{ "Para-brisa", 130, 0 },
	{ "Faróis", 100, 1u << P_BATERIA },
	{ "Bancos", 200, 0 },
	{ "Volante", 80, 0 },
	{ "Rádio de lei (FM + toca-fitas)", 250, (1u << P_BATERIA) | (1u << P_VOLANTE) },
};
#define CAR_ALL ((1u << CAR_N) - 1u)
#define CAR_ETA (20 * 60) // entrega: 20 s

static unsigned car_own, car_arr, car_fit; // comprada / chegou na garagem / instalada
static int car_eta[CAR_N];
static bool car_run, car_paid, car_unlock; // car_unlock: liberado pelo painel ADM
#define GARAGE_LEVEL 7
static int car_work = -1, car_work_t, car_aim, car_msg_t;
// v48: direção. Pose do carro (centro, rumo na convenção da câmera: frente = (sin, cos)); o carro de fábrica olha para -x.
#define CAR_YAW0 (-0.5f * PI_F)
static bool car_drive, car_brake;
static float car_px = CX, car_pz = CZ, car_yaw = CAR_YAW0, car_v, car_steer, car_roll, car_gate; // car_gate: portão 0 fechado a 1 aberto
static char car_msg[96];
// v49: mundo aberto (world.h, incluído depois deste arquivo; world_on é declarada em room.c)
#define WORLD_XMIN (-200.0f) // v61: mapa ampliado (era -56). Limite oeste; depois ficam só os prédios de fundo
#define WORLD_XMAX (-12.4f) // a pé: o portão da garagem fica em x = -11,6
#define WORLD_ZMAX 200.0f
#define W_TREE0 (-15) // v62: árvores da rua 1 por todo o mapa (z -197..199)
#define W_TREE1 30 // v61: era 64
static bool world_car_blocked(float x, float z);
static void world_draw_extra(void);
static bool world_draw_inside(void);

static void car_say(const char *t)
{
	snprintf(car_msg, sizeof car_msg, "%s", t);
	car_msg_t = 240;
}

static void car_save(void)
{
	FILE *const f = fopen(CAR_PATH, "w");
	if (!f)
		return;
	fprintf(f, "GARAGEM1 %u %u %u %d %d\n", car_own, car_arr, car_fit, car_run, car_paid);
	for (int i = 0; i < CAR_N; i++)
		fprintf(f, "%d ", car_eta[i]);
	fprintf(f, "%d", car_unlock);
	fclose(f);
}

static void car_load(void)
{
	car_own = car_arr = car_fit = 0;
	car_run = car_paid = car_unlock = false;
	car_work = -1;
	car_aim = 0;
	car_msg_t = 0;
	car_drive = false;
	car_px = CX, car_pz = CZ, car_yaw = CAR_YAW0, car_v = car_steer = 0.0f;
	memset(car_eta, 0, sizeof car_eta);
	FILE *const f = fopen(CAR_PATH, "r");
	if (!f)
		return;
	int run = 0, paid = 0;
	if (fscanf(f, "GARAGEM1 %u %u %u %d %d", &car_own, &car_arr, &car_fit, &run, &paid) == 5) {
		car_run = run != 0;
		car_paid = paid != 0;
		for (int i = 0; i < CAR_N; i++)
			if (fscanf(f, "%d", &car_eta[i]) != 1)
				car_eta[i] = 0;
		int un = 0;
		if (fscanf(f, "%d", &un) == 1)
			car_unlock = un != 0;
	} else {
		car_own = car_arr = car_fit = 0;
	}
	fclose(f);
	car_own &= CAR_ALL, car_arr &= car_own, car_fit &= car_arr;
	if (car_fit != CAR_ALL)
		car_run = false;
	car_gate = car_fit == CAR_ALL ? 1.0f : 0.0f;
}

static bool gate_hand; // v56: portão aberto à mão (A olhando para ele)
static void world_enter(void);
static bool world_car_exit(void);

static void car_tick(void)
{
	if (car_msg_t > 0)
		car_msg_t--;
	const float want = (car_fit == CAR_ALL || gate_hand) ? 1.0f : 0.0f; // portão abre sozinho quando o carro fica pronto
	if (car_gate != want) {
		car_gate += car_gate < want ? 0.008f : -0.02f;
		car_gate = clampf(car_gate, 0.0f, 1.0f);
	}
	for (int i = 0; i < CAR_N; i++) {
		if ((car_own >> i & 1) && !(car_arr >> i & 1) && --car_eta[i] <= 0) {
			car_arr |= 1u << i;
			char t[96];
			snprintf(t, sizeof t, "Chegou na garagem: %s", cpart[i].name);
			shop_say(t);
			car_save();
		}
	}
}

static bool garage_open(void) { return car_unlock || shop_level() >= GARAGE_LEVEL; }

// ---- Catálogo da aba AutoPeças do PC ----
int car_count(void) { return CAR_N; }

void car_info(int i, char *name, int n, int *price, char *state, int sn)
{
	snprintf(name, (size_t)n, "%s", cpart[i].name);
	*price = car_own >> i & 1 ? 0 : cpart[i].price;
	if (car_fit >> i & 1)
		snprintf(state, (size_t)sn, "Instalada no carro.");
	else if (car_arr >> i & 1)
		snprintf(state, (size_t)sn, "Na caixa da garagem. Instale no carro.");
	else if (car_own >> i & 1)
		snprintf(state, (size_t)sn, "Entrega em %d s.", car_eta[i] / 60 + 1);
	else if (cpart[i].need) {
		int k = 0;
		for (int j = 0; j < CAR_N && k < 2; j++)
			if (cpart[i].need >> j & 1)
				k = k + 1, snprintf(state, (size_t)sn, k == 1 ? "Instalar depois: %s" : "%s", cpart[j].name);
	} else {
		state[0] = 0;
	}
}

bool car_buy(int i)
{
	if (i < 0 || i >= CAR_N || (car_own >> i & 1))
		return false;
	if (!garage_open()) {
		shop_say("Garagem trancada: chegue ao nível 7.");
		return false;
	}
	if (!shop_spend(cpart[i].price))
		return false;
	car_own |= 1u << i;
	car_eta[i] = CAR_ETA;
	shop_say("Pedido feito! A caixa chega na garagem (anexo, porta do fundo).");
	car_save();
	return true;
}

// ---- Montagem ----
static bool car_can(int i) { return (car_arr >> i & 1) && !(car_fit >> i & 1) && (car_fit & cpart[i].need) == cpart[i].need; }

static int car_next(void)
{
	for (int i = 0; i < CAR_N; i++)
		if (car_can(i))
			return i;
	return -1;
}

#define GCAR_BOX_X0 (-10.65f)
#define GCAR_BOX_X1 (-6.75f)
static const float gar_solid[6][4] = { { GCAR_BOX_X0, GCAR_BOX_X1, -0.92f, 0.92f }, { -7.0f, -6.0f, -2.2f, -1.6f }, { -11.6f, -10.8f, -2.2f, -1.95f }, // v62: caixas junto ao portão encolhidas: o corredor até o portão estava fechado
	{ -10.5f, -8.2f, 1.9f, 2.3f }, { -6.6f, -5.9f, 1.55f, 2.3f }, { -11.5f, -10.8f, 1.95f, 2.2f } };

static bool garage_blocked(float x, float z)
{
	if (x > AX0)
		return false;
	for (int i = 0; i < 6; i++)
		if (x > gar_solid[i][0] - PLAYER_R && x < gar_solid[i][1] + PLAYER_R && z > gar_solid[i][2] - PLAYER_R && z < gar_solid[i][3] + PLAYER_R)
			return true;
	return false;
}

// Câmera do rádio do carro (dentro da cabine, olhando o painel).
static void begin_rseq_at(float x, float z, float yaw, float pitch, float crouch, bool car);

static int garage_update(const RoomPad *p)
{
	car_aim = 0;
	if (rm.x > AX0 || held_item >= 0 || aim_item >= 0)
		return 0;
	{ // v56: sair da garagem a pé pelo portão (A abre/fecha; com ele aberto é só andar até lá)
		const float gx = rm.x - GX0;
		if (gx < 1.6f && fabsf(rm.z) < 1.9f && sinf(rm.yaw) < -0.5f) {
			if (car_gate >= 0.95f && gx < 0.75f) {
				world_enter();
				rm.x = GX0 - 1.3f, rm.z = 0.0f, rm.yaw = -0.5f * PI_F, rm.pitch = 0.0f;
				return 1;
			}
			if (p->a) {
				gate_hand = !gate_hand;
				car_say(gate_hand ? "Portão abrindo..." : "Portão fechando.");
				sfx_play(SFX_PICK);
				return 1;
			}
		}
	}
	const float dx = CX - rm.x, dz = CZ - rm.z, d = sqrtf(dx * dx + dz * dz);
	if (d > 3.2f || d < 0.01f || (sinf(rm.yaw) * dx + cosf(rm.yaw) * dz) / d < 0.55f)
		return 0;
	car_aim = 1;
	if (p->left && car_run && car_fit == CAR_ALL) {
		if (car_gate < 0.95f) {
			car_say("Espere o portão abrir.");
			return 0;
		}
		car_drive = true;
		car_aim = 0;
		car_px = CX, car_pz = CZ, car_yaw = CAR_YAW0, car_v = car_steer = 0.0f;
		rm.pitch = -0.10f;
		sfx_play(SFX_DROP);
		return 1;
	}
	if (p->right && (car_fit >> P_RADIO & 1)) {
		car_aim = 0;
		begin_rseq_at(CX + 0.15f, CZ - 0.12f, -0.5f * PI_F, -0.30f, 0.50f, true);
		return 1;
	}
	if (p->a) {
		const int n = car_next();
		if (n >= 0) {
			car_work = n;
			car_work_t = 0;
			sfx_play(SFX_NEEDLE);
			return 1;
		}
		if (car_fit == CAR_ALL) {
			car_run = !car_run;
			sfx_play(car_run ? SFX_TV_ON : SFX_TV_OFF);
			if (car_run && !car_paid) {
				car_paid = true;
				shop_earn(1500);
				shop_say("Carro pronto e rodando! Prêmio: R$ 1500");
			}
			car_save();
		} else if (car_arr & ~car_fit) {
			car_say("Falta instalar outra peça antes (veja a lista).");
		} else {
			car_say("Sem peças na caixa. Compre no PC do anexo (aba AutoPeças).");
		}
	}
	return 0;
}

// Instalando: o jogador só assiste (um instante de chave de roda).
static bool garage_work(void)
{
	rm.vf = rm.vs = 0.0f;
	car_work_t++;
	if (car_work_t % 14 == 7)
		sfx_play(SFX_PICK);
	if (car_work_t >= 70) {
		car_fit |= 1u << car_work;
		char t[96];
		snprintf(t, sizeof t, "Instalado: %s", cpart[car_work].name);
		car_say(t);
		sfx_play(SFX_DROP);
		if (car_fit == CAR_ALL) {
			sfx_play(SFX_TV_ON);
			shop_say("Carro pronto! O portão da garagem está abrindo. A liga o motor.");
		}
		car_work = -1;
		car_save();
	}
	return false;
}

// Dirigindo: câmera no banco do motorista. Analógico para frente/trás acelera e dá ré; girar = volante; D-pad Dir = rádio; B desce (dentro da garagem).
static bool garage_drive(const RoomPad *p)
{
	rm.vf = rm.vs = 0.0f;
	car_aim = 0;
	if (p->right) {
		begin_rseq_at(rm.x, rm.z, car_yaw + 0.38f, -0.34f, 0.5f, true);
		return false;
	}
	const float acc = clampf(fabsf(p->gas) > 0.1f ? p->gas : p->move, -1.0f, 1.0f); // v56: RT acelera, LT freia/ré
	car_brake = (acc < -0.1f && car_v > 0.01f) || p->menu;
	if (p->menu && fabsf(car_v) < 0.02f && car_px > GX0 + 1.8f && car_px < AX0 - 0.5f) { // desce e estaciona
		car_drive = false;
		car_px = CX, car_pz = CZ, car_yaw = CAR_YAW0, car_v = car_steer = 0.0f;
		rm.x = CX + 0.1f, rm.z = CZ - 1.5f, rm.yaw = 0.0f, rm.pitch = 0.0f, rm.crouch = 0.0f;
		car_say("Carro estacionado.");
		sfx_play(SFX_DROP);
		return false;
	}
	if (p->menu && fabsf(car_v) < 0.02f && car_px < GX0 - 1.0f) { // v56: desce do carro na rua
		world_car_exit();
		return false;
	}
	if (p->menu)
		car_v *= 0.93f;
	car_v += acc > 0 ? acc * 0.0042f : acc * 0.0055f;
	car_v *= acc == 0.0f ? 0.986f : 0.995f;
	car_v = clampf(car_v, -0.05f, 0.26f);
	const float st = clampf(p->turn + p->strafe, -1.0f, 1.0f);
	car_steer += (st - car_steer) * 0.15f;
	car_yaw += car_steer * 0.028f * clampf(car_v / 0.06f, -1.0f, 1.0f);
	if (car_yaw > PI_F)
		car_yaw -= 2.0f * PI_F;
	else if (car_yaw < -PI_F)
		car_yaw += 2.0f * PI_F;
	if (car_px > GX0 - 1.2f)
		car_yaw = clampf(car_yaw, CAR_YAW0 - 0.3f, CAR_YAW0 + 0.3f); // na garagem o carro não vira de lado
	float nx = car_px + sinf(car_yaw) * car_v, nz = car_pz + cosf(car_yaw) * car_v;
	const float xmax = fabsf(nz) <= 0.8f ? AX0 - 1.95f : (fabsf(nz) <= 1.7f ? GX0 - 2.0f : -16.2f); // garagem > entrada de carros > rua
	nx = clampf(nx, WORLD_XMIN + 1.2f, xmax);
	nz = clampf(nz, -WORLD_ZMAX, WORLD_ZMAX);
	if (world_car_blocked(nx, nz)) { // v49: bateu em casa, árvore ou poste
		nx = car_px, nz = car_pz;
		car_v *= -0.25f;
	}
	if (nx > GX0 - 1.2f)
		nz = clampf(nz, -0.7f, 0.7f);
	car_px = nx, car_pz = nz;
	car_roll += car_v * 3.2f;
	const float c = -sinf(car_yaw), s = cosf(car_yaw); // local -> mundo
	rm.x = car_px + c * 0.30f + s * -0.40f;
	rm.z = car_pz - s * 0.30f + c * -0.40f;
	rm.yaw = car_yaw;
	rm.pitch = clampf(rm.pitch + p->look * 0.02f, -0.55f, 0.35f);
	rm.crouch = 0.5f;
	rm.bob += 0.35f + fabsf(car_v) * 2.0f; // trepidação do motor
	rm.bob_amp += (0.30f + fabsf(car_v) * 3.0f - rm.bob_amp) * 0.1f;
	return false;
}

// ---------------------------------------------------------------------------------------------------------------
// Desenho: salão da garagem
static bool gdoor_visible(void)
{
	if (fabsf(rm.ex - AX0) < 0.5f)
		return true;
	const float tx = rm.w * 0.5f / rm.focal, ty = rm.h * 0.5f / rm.focal;
	int behind = 0, left = 0, right = 0, up = 0, down = 0;
	for (int i = 0; i < 4; i++) {
		const float dx = AX0 - rm.ex, dy = (i & 1 ? DOOR_H : 0.0f) - rm.ey, dz = (i & 2 ? GD_ZB : GD_ZA) - rm.ez;
		const float x = dx * rm.cy - dz * rm.sy, zf = dx * rm.sy + dz * rm.cy;
		const float y = dy * rm.cp - zf * rm.sp, z = dy * rm.sp + zf * rm.cp;
		behind += z < NEAR_Z;
		left += x < -z * tx;
		right += x > z * tx;
		down += y < -z * ty;
		up += y > z * ty;
	}
	if (behind > 0) // v56: com um canto atrás da câmera o teste de lados erra: considera visível
		return true;
	return left < 4 && right < 4 && down < 4 && up < 4;
}

static void gwall(V3 o, V3 u, float len)
{
	band(o, u, 0, len, 0.0f, RH, 0xFF74767C, 0xFF5E6066, 2, 3); // concreto
	band(o, u, 0, len, 0.0f, 1.05f, 0xFF50525A, 0xFF3C3E44, 2, 2);
	band(o, u, 0, len, 1.05f, 1.09f, 0xFF2A2B30, 0xFF2A2B30, 1, 1);
	band(o, u, 0, len, 0.0f, 0.10f, 0xFFD8B020, 0xFF9A7A10, 1, 1); // faixa amarela
	for (float s = 0.9f; s < len - 0.2f; s += 1.2f)
		band(o, u, s, s + 0.012f, 0.1f, RH, 0xFF3A3C42, 0xFF3A3C42, 1, 1);
	band(o, u, 0, len, RH - 0.06f, RH, 0xFF202226, 0xFF202226, 1, 1);
}

static void draw_wall_gdoor(void)
{
	const V3 u = { 0, 0, 1 };
	draw_wall((V3){ AX0, 0, -RZ }, u, GD_ZA + RZ);
	draw_wall((V3){ AX0, 0, GD_ZB }, u, RZ - GD_ZB);
	const V3 o = { AX0, 0, GD_ZA };
	const float w = GD_ZB - GD_ZA;
	if (!garage_open()) { // porta de aço trancada, com faixas e luz vermelha
		const float x = AX0 + 0.012f;
		quad((V3){ x, DOOR_H, GD_ZB }, (V3){ x, DOOR_H, GD_ZA }, (V3){ x, 0, GD_ZA }, (V3){ x, 0, GD_ZB }, 0xFF6A6E76, 1.0f);
		for (int i = 0; i < 5; i++)
			qx(GD_ZA + 0.02f + w * 0.2f * (float)i, GD_ZA + 0.02f + w * 0.2f * (float)i + 0.07f, 0.1f, DOOR_H - 0.1f, x + 0.002f, 1, i & 1 ? 0xFF4A4E56 : 0xFF7A7E86, 1.0f);
		qx(GD_ZA + 0.3f, GD_ZB - 0.3f, 1.0f, 1.3f, x + 0.003f, 1, 0xFFD8B020, 1.0f);
		box(x - 0.02f, 1.55f, GD_ZA + w * 0.5f - 0.05f, x + 0.02f, 1.65f, GD_ZA + w * 0.5f + 0.05f, 0xFFFF2020, 1);
	}
	band(o, u, 0, w, DOOR_H, RH - 0.14f, 0xFF23252A, 0xFF181A1D, 1, 2);
	band(o, u, 0, w, RH - 0.1f, RH, 0xFF161719, 0xFF0A0A0B, 2, 1);
	eband(o, u, 0, w, RH - 0.13f, RH - 0.1f, 0xFF9CFF48, 0xFF6ACB1B);
}

static V3 gdw(float z, float y, float layer, float sg) { return (V3){ AX0 + sg * 0.004f * layer, y, z }; }

static void draw_gdoorway(float sg)
{
	const float za = GD_ZA, zb = GD_ZB, h = DOOR_H, f = 0.07f;
	const uint32_t c = 0xFF08080A;
	quad(gdw(zb + f, h + f, 1, sg), gdw(za - f, h + f, 1, sg), gdw(za - f, h, 1, sg), gdw(zb + f, h, 1, sg), c, 1.0f);
	quad(gdw(za, h, 1, sg), gdw(za - f, h, 1, sg), gdw(za - f, 0, 1, sg), gdw(za, 0, 1, sg), c, 1.0f);
	quad(gdw(zb + f, h, 1, sg), gdw(zb, h, 1, sg), gdw(zb, 0, 1, sg), gdw(zb + f, 0, 1, sg), c, 1.0f);
	quad((V3){ AX0 - 0.1f, 0.003f, zb }, (V3){ AX0 + 0.1f, 0.003f, zb }, (V3){ AX0 + 0.1f, 0.003f, za }, (V3){ AX0 - 0.1f, 0.003f, za }, 0xFF6C7078, 1.0f);
}

static void draw_wall_gdoor_g(void) // paredes da garagem em volta do vão (z entre RZ e GRZ e o resto no estilo garagem)
{
	const V3 u = { 0, 0, 1 };
	gwall((V3){ AX0, 0, -GRZ }, u, GD_ZA + GRZ);
	gwall((V3){ AX0, 0, GD_ZB }, u, GRZ - GD_ZB);
	band((V3){ AX0, 0, GD_ZA }, u, 0, GD_ZB - GD_ZA, DOOR_H, RH, 0xFF50525A, 0xFF3C3E44, 1, 1);
}

static void draw_gdoorway_a(void) { draw_gdoorway(-1.0f); }

static void draw_garage_shell(void)
{
	surf((V3){ GX0, 0, GRZ }, (V3){ AX0, 0, GRZ }, (V3){ AX0, 0, -GRZ }, (V3){ GX0, 0, -GRZ }, 0xFF45474C, 0xFF3A3C41, 6, 6, 1.0f); // piso de concreto
	disc((V3){ CX - 1.1f, 0.004f, CZ + 0.1f }, (V3){ 0.5f, 0, 0 }, (V3){ 0, 0, 0.4f }, 0xFF1A1A1D, 1.0f); // mancha de óleo
	disc((V3){ CX + 0.6f, 0.004f, CZ - 0.3f }, (V3){ 0.3f, 0, 0 }, (V3){ 0, 0, 0.22f }, 0xFF202024, 1.0f);
	surf((V3){ GX0, RH, -GRZ }, (V3){ AX0, RH, -GRZ }, (V3){ AX0, RH, GRZ }, (V3){ GX0, RH, GRZ }, 0xFF2A2C31, 0xFF2A2C31, 4, 4, 1.0f);
	gwall((V3){ GX0, 0, GRZ }, (V3){ 1, 0, 0 }, AX0 - GX0); // norte
	gwall((V3){ GX0, 0, -GRZ }, (V3){ 1, 0, 0 }, AX0 - GX0); // sul
	const V3 u = { 0, 0, 1 }, o = { GX0, 0, -GRZ };
	(void)o;
	gwall((V3){ GX0, 0, -GRZ }, u, GRZ - 1.5f); // oeste: vão do portão de enrolar (3 m x 2,5 m)
	gwall((V3){ GX0, 0, 1.5f }, u, GRZ - 1.5f);
	band((V3){ GX0, 0, -1.5f }, u, 0, 3.0f, 2.56f, RH, 0xFF74767C, 0xFF5E6066, 1, 2);
	const float up = 2.5f * car_gate; // o portão sobe e enrola no alto
	for (int i = 0; i < 10; i++) { // aço corrugado
		const float h0 = 0.25f * (float)i + up;
		if (h0 + 0.23f <= 2.52f)
			band((V3){ GX0 + 0.01f, 0, -1.5f }, u, 0, 3.0f, h0, h0 + 0.23f, (i & 1) ? 0xFFA3A9B1 : 0xFF8F959D, (i & 1) ? 0xFF858B93 : 0xFF737982, 1, 1);
	}
	box(GX0 - 0.02f, 2.46f, -1.55f, GX0 + 0.2f, 2.62f, 1.55f, 0xFF30323A, 1); // tambor do portão
	box(GX0 - 0.02f, 0.0f, -1.58f, GX0 + 0.06f, 2.5f, -1.5f, 0xFF30323A, 1); // trilhos
	box(GX0 - 0.02f, 0.0f, 1.5f, GX0 + 0.06f, 2.5f, 1.58f, 0xFF30323A, 1);
	// parede leste (lado da garagem), com o vão
	draw_wall_gdoor_g();
	draw_gdoorway(1.0f);
	// faixa de segurança em volta da vaga e ralo
	{
		const float x0 = -10.95f, x1 = -6.4f, z0 = -1.2f, z1 = 1.2f, w = 0.05f;
		const uint32_t c = 0xFFD8B020;
		quad((V3){ x0, 0.005f, z0 }, (V3){ x1, 0.005f, z0 }, (V3){ x1, 0.005f, z0 + w }, (V3){ x0, 0.005f, z0 + w }, c, 1.0f);
		quad((V3){ x0, 0.005f, z1 - w }, (V3){ x1, 0.005f, z1 - w }, (V3){ x1, 0.005f, z1 }, (V3){ x0, 0.005f, z1 }, c, 1.0f);
		quad((V3){ x0, 0.005f, z0 }, (V3){ x0 + w, 0.005f, z0 }, (V3){ x0 + w, 0.005f, z1 }, (V3){ x0, 0.005f, z1 }, c, 1.0f);
		quad((V3){ x1 - w, 0.005f, z0 }, (V3){ x1, 0.005f, z0 }, (V3){ x1, 0.005f, z1 }, (V3){ x1 - w, 0.005f, z1 }, c, 1.0f);
	}
	disc((V3){ -8.7f, 0.005f, -1.6f }, (V3){ 0.16f, 0, 0 }, (V3){ 0, 0, 0.16f }, 0xFF121214, 1.0f);
	// fluorescentes no teto
	for (int k = 0; k < 2; k++) {
		const float z = -0.9f + 1.8f * (float)k;
		box(-10.2f, RH - 0.06f, z - 0.09f, -6.6f, RH - 0.02f, z + 0.09f, 0xFF3A3C42, 1);
		quad((V3){ -10.1f, RH - 0.061f, z - 0.06f }, (V3){ -6.7f, RH - 0.061f, z - 0.06f }, (V3){ -6.7f, RH - 0.061f, z + 0.06f }, (V3){ -10.1f, RH - 0.061f, z + 0.06f }, 0xFFF4FFF8, -1.0f);
	}
	// lâmpada pendurada
	box(CX - 0.01f, RH - 0.8f, CZ - 0.01f, CX + 0.01f, RH, CZ + 0.01f, 0xFF111111, 1);
	tube_y(CX, CZ, 0.22f, 0.07f, RH - 1.0f, RH - 0.8f, 0xFF3A3D45, 10, 1.0f);
	disc((V3){ CX, RH - 1.001f, CZ }, (V3){ 0.07f, 0, 0 }, (V3){ 0, 0, 0.07f }, 0xFFFFF0C0, -1.0f);
}

// ---- peças soltas (decoração) ----
static void obj_tools(void)
{
	box(-7.0f, 0.0f, -2.2f, -6.0f, 0.95f, -1.6f, 0xFFB02020, 1); // caixa de ferramentas vermelha
	for (int i = 0; i < 4; i++)
		qx(-2.15f, -1.65f, 0.1f + 0.2f * (float)i, 0.26f + 0.2f * (float)i, -6.0f + 0.001f, 1, 0xFF8A1818, 1.0f);
	box(-6.9f, 0.95f, -2.1f, -6.1f, 0.97f, -1.7f, 0xFF3A3D45, 1);
	box(-6.7f, 0.97f, -2.0f, -6.62f, 1.0f, -1.85f, 0xFFB4B8C2, 1);
}

static void obj_tires(void)
{
	for (int i = 0; i < 3; i++) {
		tube_y(-11.2f, -1.8f, 0.31f, 0.31f, 0.2f * (float)i, 0.2f * (float)i + 0.19f, 0xFF161618, 12, 1.0f);
		tube_y(-11.2f, -1.8f, 0.17f, 0.17f, 0.2f * (float)i + 0.01f, 0.2f * (float)i + 0.19f, 0xFF050506, 10, 1.0f);
	}
	box(-11.55f, 0.0f, -1.45f, -11.3f, 0.35f, -1.2f, 0xFFC8C020, 1); // galão de óleo
}

static void obj_shelf_g(void)
{
	box(-10.4f, 0.0f, 2.1f, -8.2f, 1.6f, 2.3f, 0xFF30323A, 1);
	for (int s = 0; s < 4; s++)
		box(-10.4f, 0.1f + 0.45f * (float)s, 1.95f, -8.2f, 0.14f + 0.45f * (float)s, 2.3f, 0xFF4A4D56, 1);
	for (int s = 0; s < 3; s++)
		for (int k = 0; k < 6; k++)
			box(-10.3f + 0.35f * (float)k, 0.14f + 0.45f * (float)s, 2.0f, -10.1f + 0.35f * (float)k, 0.34f + 0.45f * (float)s, 2.2f,
				k % 3 == 0 ? 0xFFD0A020 : (k % 3 == 1 ? 0xFF2060C0 : 0xFFA02020), 1);
}

static void obj_pallet(void)
{
	box(-6.6f, 0.0f, 1.55f, -5.9f, 0.1f, 2.25f, 0xFF8A6A3A, 1);
	int n = 0;
	for (int i = 0; i < CAR_N; i++)
		if ((car_arr >> i & 1) && !(car_fit >> i & 1))
			n++;
	static const uint32_t col[4] = { 0xFFB08450, 0xFFA07842, 0xFFC09A62, 0xFF94703C };
	for (int i = 0; i < n && i < 8; i++) {
		const float x = -6.55f + 0.34f * (float)(i % 2), z = 1.6f + 0.34f * (float)((i / 2) % 2), y = 0.1f + 0.22f * (float)(i / 4);
		box(x, y, z, x + 0.3f, y + 0.2f, z + 0.3f, col[i & 3], 1);
		box(x + 0.12f, y + 0.2f, z, x + 0.18f, y + 0.202f, z + 0.3f, 0xFFE8D8A0, 1);
	}
}

static void obj_pegboard(void) // quadro de ferramentas na parede sul
{
	const float z = -GRZ + 0.02f;
	box(-10.0f, 0.9f, z - 0.02f, -7.0f, 1.9f, z, 0xFF9A7A4A, 1);
	box(-10.04f, 0.88f, z - 0.03f, -6.96f, 0.92f, z + 0.01f, 0xFF2A2B30, 1);
	box(-10.04f, 1.88f, z - 0.03f, -6.96f, 1.92f, z + 0.01f, 0xFF2A2B30, 1);
	for (int i = 0; i < 6; i++) { // chaves, martelo e alicates pendurados
		const float x = -9.8f + 0.5f * (float)i;
		box(x, 1.25f, z + 0.005f, x + 0.04f, 1.75f, z + 0.03f, i & 1 ? 0xFFB4B8C2 : 0xFF8A8E98, 1);
		box(x - 0.03f, 1.7f, z + 0.005f, x + 0.07f, 1.78f, z + 0.03f, i % 3 == 0 ? 0xFFC02020 : 0xFF2060C0, 1);
	}
	box(-9.9f, 1.0f, z + 0.005f, -9.4f, 1.1f, z + 0.03f, 0xFF4A4D56, 1);
	box(-8.2f, 0.98f, z + 0.005f, -7.6f, 1.12f, z + 0.04f, 0xFFD0A020, 1);
}

static void obj_barrel(void)
{
	tube_y(-11.15f, 1.85f, 0.28f, 0.28f, 0.0f, 0.85f, 0xFF2058B8, 14, 1.0f);
	tube_y(-11.15f, 1.85f, 0.285f, 0.285f, 0.25f, 0.29f, 0xFF18407C, 14, 1.0f);
	tube_y(-11.15f, 1.85f, 0.285f, 0.285f, 0.56f, 0.60f, 0xFF18407C, 14, 1.0f);
	disc((V3){ -11.15f, 0.851f, 1.85f }, (V3){ 0.2f, 0, 0 }, (V3){ 0, 0, 0.2f }, 0xFF30343C, 1.0f);
}

static void obj_poster_g(void) // bandeira quadriculada na parede sul
{
	const float z = -GRZ + 0.015f, x0 = -6.9f, y0 = 1.2f;
	box(x0 - 0.04f, y0 - 0.04f, z - 0.02f, x0 + 0.84f, y0 + 0.64f, z - 0.005f, 0xFF18181C, 1);
	for (int i = 0; i < 6; i++)
		for (int j = 0; j < 4; j++)
			box(x0 + 0.14f * (float)i, y0 + 0.15f * (float)j, z - 0.005f, x0 + 0.14f * (float)i + 0.14f, y0 + 0.15f * (float)j + 0.15f, z, ((i + j) & 1) ? 0xFF101012 : 0xFFF0F0F0, 1);
}

// ---------------------------------------------------------------------------------------------------------------
// O carro
static float X(float r) { return CX + r; }
static float Z(float r) { return CZ + r; }

static void car_wheel(float rx, float rz, bool fitted)
{
	const float wx = X(rx), wz = Z(rz), out = rz < 0 ? -1.0f : 1.0f;
	if (!fitted) { // sem roda: cavalete e disco de freio
		box(wx - 0.05f, 0.0f, Z(rz * 0.7f) - 0.05f, wx + 0.05f, 0.31f, Z(rz * 0.7f) + 0.05f, 0xFFD8B020, 1);
		float d[12][2];
		for (int i = 0; i < 12; i++)
			d[i][0] = wx + 0.15f * cosf((float)i * PI_F / 6.0f), d[i][1] = 0.31f + 0.15f * sinf((float)i * PI_F / 6.0f);
		const float a = wz - 0.025f, b = wz + 0.025f;
		ext(1, a, b, d, 12, 0xFF6A5A4A);
		return;
	}
	float p[14][2];
	for (int i = 0; i < 14; i++)
		p[i][0] = wx + 0.31f * cosf((float)i * 2.0f * PI_F / 14.0f), p[i][1] = 0.31f + 0.31f * sinf((float)i * 2.0f * PI_F / 14.0f);
	ext(1, wz - 0.11f, wz + 0.11f, p, 14, 0xFF18181A);
	for (int i = 0; i < 14; i++)
		p[i][0] = wx + 0.19f * cosf((float)i * 2.0f * PI_F / 14.0f), p[i][1] = 0.31f + 0.19f * sinf((float)i * 2.0f * PI_F / 14.0f);
	const float o0 = out < 0 ? wz - 0.125f : wz + 0.11f;
	ext(1, o0, o0 + 0.015f, p, 14, 0xFFB8BCC4);
	for (int i = 0; i < 14; i++)
		p[i][0] = wx + 0.05f * cosf((float)i * 2.0f * PI_F / 14.0f), p[i][1] = 0.31f + 0.05f * sinf((float)i * 2.0f * PI_F / 14.0f);
	ext(1, o0 + 0.015f, o0 + 0.025f, p, 14, 0xFF3A3C42);
	const float zf = out < 0 ? o0 - 0.003f : o0 + 0.028f; // raios que giram com o carro
	for (int k = 0; k < 4; k++) {
		const float an = car_roll + (float)k * 0.5f * PI_F;
		ribbon(v3(wx, 0.31f, zf), v3(wx + 0.18f * cosf(an), 0.31f + 0.18f * sinf(an), zf), 0.022f, 0xFF6A6E78, 1.0f);
	}
}

static void car_glass(V3 a, V3 b, V3 c, V3 d) { quad(a, b, c, d, car_drive ? 0x30587A9A : 0xB0587A9A, 1.0f); } // por dentro o vidro é quase transparente

// v56: sem z-buffer, o que é do interior do carro (painel, bancos, volante, rádio) sai ANTES da lataria quando a câmera está fora,
// senão aparece por cima das portas e do teto ("ver por dentro"). Dentro do carro, sai depois, como antes.
static void car_interior(void)
{
	box(X(-0.60f), 0.36f, Z(-0.7f), X(-0.52f), 0.98f, Z(0.7f), 0xFF2A2A2D, 1); // parede corta-fogo
	box(X(-0.52f), 0.84f, Z(-0.7f), X(-0.20f), 0.98f, Z(0.7f), 0xFF1C1C1E, 1); // painel
	quad(v3(X(-0.30f), 1.333f, Z(-0.78f)), v3(X(1.25f), 1.333f, Z(-0.78f)), v3(X(1.25f), 1.333f, Z(0.78f)), v3(X(-0.30f), 1.333f, Z(0.78f)), 0xFF6A6A70, 1.0f);
	box(X(-0.205f), 0.88f, Z(-0.60f), X(-0.20f), 0.95f, Z(-0.22f), 0xFF050506, 1); // quadro de instrumentos
	qx(Z(-0.58f), Z(-0.24f), 0.89f, 0.94f, X(-0.20f) + 0.001f, 1, car_run ? 0xFF40FF70 : 0xFF202428, car_run ? -1.0f : 1.0f);
	if (car_fit >> P_BANCOS & 1)
		for (int s = 0; s < 2; s++) {
			const float a = s ? 0.15f : -0.65f, b = s ? 0.65f : -0.15f;
			box(X(0.12f), 0.36f, Z(a), X(0.62f), 0.50f, Z(b), 0xFF30303A, 1);
			box(X(0.55f), 0.50f, Z(a), X(0.66f), 1.05f, Z(b), 0xFF3A3A46, 1);
			box(X(0.50f), 0.95f, Z(a + 0.1f), X(0.56f), 1.12f, Z(b - 0.1f), 0xFF30303A, 1);
		}
	if (car_fit >> P_VOLANTE & 1) {
		const V3 hub = v3(X(-0.14f), 0.99f, Z(-0.40f));
		for (int i = 0; i < 12; i++) {
			const float a0 = (float)i * PI_F / 6.0f + car_steer * 1.2f, a1 = (float)(i + 1) * PI_F / 6.0f + car_steer * 1.2f;
			ribbon(v3(hub.x, hub.y + 0.17f * sinf(a0), hub.z + 0.17f * cosf(a0)), v3(hub.x, hub.y + 0.17f * sinf(a1), hub.z + 0.17f * cosf(a1)), 0.03f, 0xFF18181A, 1.0f);
		}
		ribbon(v3(hub.x, hub.y - 0.17f * sinf(car_steer * 1.2f), hub.z - 0.17f * cosf(car_steer * 1.2f)), v3(hub.x, hub.y + 0.17f * sinf(car_steer * 1.2f), hub.z + 0.17f * cosf(car_steer * 1.2f)), 0.02f, 0xFF18181A, 1.0f);
		box(hub.x - 0.02f, hub.y - 0.03f, hub.z - 0.03f, hub.x + 0.02f, hub.y + 0.03f, hub.z + 0.03f, 0xFFB8BCC4, 1);
		ribbon(v3(X(-0.30f), 0.88f, Z(-0.40f)), hub, 0.04f, 0xFF202024, 1.0f);
	}
	if (car_fit >> P_RADIO & 1) { // rádio de lei: painel cromado, visor, fita e botões
		const float fx = X(-0.20f) + 0.002f;
		qx(Z(-0.19f), Z(0.19f), 0.855f, 0.965f, fx, 1, 0xFFB8BCC4, 1.0f);
		qx(Z(-0.17f), Z(0.17f), 0.860f, 0.960f, fx + 0.001f, 1, 0xFF18181C, 1.0f);
		const bool on = rm.ron;
		qx(Z(-0.15f), Z(0.01f), 0.915f, 0.950f, fx + 0.002f, 1, on ? 0xFF2CA8D8 : 0xFF0C1218, on ? -1.0f : 1.0f); // visor
		const float tz = Z(-0.15f + 0.16f * clampf(rm.rtune, 0.0f, 1.0f));
		qx(tz - 0.004f, tz + 0.004f, 0.917f, 0.948f, fx + 0.003f, 1, 0xFFFF3A3A, -1.0f); // agulha da sintonia
		qx(Z(-0.15f), Z(0.01f), 0.870f, 0.885f, fx + 0.002f, 1, 0xFF05060A, 1.0f); // boca da fita
		for (int k = 0; k < 2; k++)
			box(fx, 0.895f, Z(0.05f + 0.07f * (float)k), fx + 0.02f, 0.945f, Z(0.10f + 0.07f * (float)k), 0xFFD7D7D7, 1); // botões giratórios
		for (int k = 0; k < 5; k++)
			qx(Z(0.03f + 0.028f * (float)k), Z(0.05f + 0.028f * (float)k), 0.866f, 0.882f, fx + 0.002f, 1, 0xFF4A4D56, 1.0f);
		qx(Z(0.15f), Z(0.16f), 0.93f, 0.95f, fx + 0.002f, 1, on ? 0xFFFF4040 : 0xFF501818, on ? -1.0f : 1.0f);
	}
}

// Rodas: com a câmera fora, as do lado oposto saem antes da lataria (ficam escondidas atrás dela) e as do lado perto, depois.
static void car_wheels(int pass) // 0: todas; 1: as longe da câmera; 2: as perto
{
	static const float pos[4][2] = { { -1.15f, -0.72f }, { -1.15f, 0.72f }, { 1.05f, -0.72f }, { 1.05f, 0.72f } };
	static const int bit[4] = { P_RDE, P_RDD, P_RTE, P_RTD };
	const float dc = (CX - rm.ex) * (CX - rm.ex) + (CZ - rm.ez) * (CZ - rm.ez);
	for (int i = 0; i < 4; i++) {
		const float dx = X(pos[i][0]) - rm.ex, dz = Z(pos[i][1]) - rm.ez;
		const bool far = dx * dx + dz * dz > dc;
		if (pass == 0 || (pass == 1) == far)
			car_wheel(pos[i][0], pos[i][1], car_fit >> bit[i] & 1);
	}
}

static void obj_car(void)
{
	const uint32_t body = 0xFF3E7C7A, rust = 0xFF7A4A2A, dark = 0xFF1E1E20;
	const bool in_car = rm.ex > X(-0.55f) && rm.ex < X(1.3f) && rm.ez > Z(-0.76f) && rm.ez < Z(0.76f) && rm.ey < 1.38f;
	// chassi e piso
	box(X(-1.7f), 0.22f, Z(-0.55f), X(1.75f), 0.30f, Z(-0.45f), dark, 1);
	box(X(-1.7f), 0.22f, Z(0.45f), X(1.75f), 0.30f, Z(0.55f), dark, 1);
	box(X(-1.78f), 0.30f, Z(-0.78f), X(1.78f), 0.35f, Z(0.78f), 0xFF2A2A2D, 1);
	quad(v3(X(-0.5f), 0.352f, Z(-0.74f)), v3(X(1.5f), 0.352f, Z(-0.74f)), v3(X(1.5f), 0.352f, Z(0.74f)), v3(X(-0.5f), 0.352f, Z(0.74f)), 0xFF4A3A32, 1.0f);
	if (!in_car) {
		car_interior();
		car_wheels(1);
	}
	// laterais: para-lamas, soleiras, traseira
	for (int s = 0; s < 2; s++) {
		const float a = s ? 0.74f : -0.82f, b = s ? 0.82f : -0.74f;
		box(X(-1.7f), 0.62f, Z(a), X(-0.62f), 0.88f, Z(b), body, 1);
		box(X(-1.7f), 0.36f, Z(a), X(-1.58f), 0.62f, Z(b), body, 1);
		box(X(-0.74f), 0.36f, Z(a), X(-0.62f), 0.62f, Z(b), body, 1);
		box(X(-0.62f), 0.36f, Z(a), X(1.5f), 0.50f, Z(b), rust, 1);
		box(X(0.58f), 0.50f, Z(a), X(1.8f), 0.96f, Z(b), body, 1);
		box(X(0.58f), 0.36f, Z(a), X(0.68f), 0.50f, Z(b), body, 1);
		box(X(1.4f), 0.36f, Z(a), X(1.8f), 0.50f, Z(b), body, 1);
		box(X(-1.58f), 0.36f, Z(s ? 0.66f : -0.70f), X(-0.74f), 0.62f, Z(s ? 0.70f : -0.66f), 0xFF2A2A2D, 1); // parede do vão do motor
		// colunas
		box(X(-0.50f), 0.98f, Z(a), X(-0.40f), 1.36f, Z(b), body, 1);
		box(X(0.55f), 0.96f, Z(a), X(0.64f), 1.36f, Z(b), body, 1);
		box(X(1.20f), 0.96f, Z(a), X(1.30f), 1.36f, Z(b), body, 1);
	}
	box(X(-1.8f), 0.36f, Z(-0.8f), X(-1.7f), 0.50f, Z(0.8f), 0xFF50545A, 1); // frente baixa
	box(X(1.74f), 0.36f, Z(-0.8f), X(1.8f), 0.98f, Z(0.8f), body, 1); // traseira
	box(X(-0.35f), 1.34f, Z(-0.8f), X(1.25f), 1.39f, Z(0.8f), body, 1); // teto
	box(X(0.7f), 1.385f, Z(-0.6f), X(1.2f), 1.395f, Z(-0.1f), rust, 1); // mancha de ferrugem
	car_glass(v3(X(1.25f), 1.34f, Z(-0.76f)), v3(X(1.25f), 1.34f, Z(0.76f)), v3(X(1.73f), 0.98f, Z(0.76f)), v3(X(1.73f), 0.98f, Z(-0.76f))); // vidro traseiro
	ribbon(v3(X(1.35f), 1.28f, Z(-0.2f)), v3(X(1.55f), 1.05f, Z(0.3f)), 0.01f, 0xFFE0E8F0, 1.0f); // trinca
	// para-choques cromados, placas e sombra
	disc(v3(CX, 0.006f, CZ), v3(1.95f, 0, 0), v3(0, 0, 0.98f), 0x70000000, 1.0f);
	box(X(-1.93f), 0.36f, Z(-0.84f), X(-1.80f), 0.52f, Z(0.84f), 0xFF9A9EA8, 1);
	box(X(1.80f), 0.36f, Z(-0.84f), X(1.93f), 0.52f, Z(0.84f), 0xFF9A9EA8, 1);
	box(X(-1.945f), 0.40f, Z(-0.2f), X(-1.93f), 0.49f, Z(0.2f), 0xFFF0F0E0, 1);
	box(X(1.93f), 0.40f, Z(-0.2f), X(1.945f), 0.49f, Z(0.2f), 0xFFF0D020, 1);
	// luzes traseiras
	for (int s = 0; s < 2; s++)
		box(X(1.80f), 0.72f, Z(s ? 0.52f : -0.74f), X(1.83f), 0.86f, Z(s ? 0.74f : -0.52f), car_brake && car_drive ? 0xFFFF7070 : (car_run ? 0xFFFF3030 : 0xFF6A1818), 1);
	// ferrugem
	box(X(0.8f), 0.50f, Z(-0.825f), X(1.2f), 0.60f, Z(-0.80f), rust, 1);
	box(X(-1.4f), 0.80f, Z(0.80f), X(-1.05f), 0.88f, Z(0.825f), rust, 1);

	// ---- peças ----
	const bool hood = car_fit >> P_CAPO & 1; // com o capô fechado o motor não é desenhado (evita erro de ordem de desenho)
	if ((car_fit >> P_MOTOR & 1) && !hood) {
		box(X(-1.50f), 0.40f, Z(-0.30f), X(-0.80f), 0.72f, Z(0.30f), 0xFF4A4C52, 1);
		box(X(-1.45f), 0.72f, Z(-0.26f), X(-0.85f), 0.76f, Z(0.26f), 0xFFC02020, 1);
		box(X(-1.40f), 0.76f, Z(-0.20f), X(-1.00f), 0.785f, Z(0.20f), 0xFF8A8D94, 1);
		for (int i = 0; i < 4; i++)
			ribbon(v3(X(-1.35f + 0.13f * (float)i), 0.76f, Z(-0.2f)), v3(X(-1.32f + 0.13f * (float)i), 0.72f, Z(-0.30f)), 0.012f, 0xFF101010, 1.0f);
		box(X(-1.56f), 0.5f, Z(-0.1f), X(-1.50f), 0.62f, Z(0.1f), 0xFF2A2A2E, 1); // polia
	}
	if ((car_fit >> P_CAMBIO & 1) && !hood) {
		box(X(-0.80f), 0.38f, Z(-0.2f), X(-0.60f), 0.64f, Z(0.2f), 0xFF6A6D74, 1);
		box(X(-0.60f), 0.38f, Z(-0.12f), X(0.0f), 0.50f, Z(0.12f), 0xFF5A5D64, 1);
		ribbon(v3(X(-0.1f), 0.5f, Z(0.0f)), v3(X(-0.08f), 0.72f, Z(0.02f)), 0.025f, 0xFF202024, 1.0f); // alavanca
	}
	if (car_fit >> P_RADIADOR & 1) {
		box(X(-1.70f), 0.50f, Z(-0.45f), X(-1.62f), 0.80f, Z(0.45f), 0xFF1E1E20, 1);
		for (int i = 0; i < 8; i++)
			qx(Z(-0.43f + 0.11f * (float)i), Z(-0.37f + 0.11f * (float)i), 0.52f, 0.78f, X(-1.70f) - 0.001f, -1, 0xFF8C9098, 1.0f);
	}
	if ((car_fit >> P_BATERIA & 1) && !hood) {
		box(X(-1.25f), 0.62f, Z(-0.64f), X(-0.90f), 0.80f, Z(-0.44f), 0xFF1B3A8C, 1);
		box(X(-1.20f), 0.80f, Z(-0.60f), X(-1.14f), 0.83f, Z(-0.54f), 0xFFC02020, 1);
		box(X(-1.04f), 0.80f, Z(-0.60f), X(-0.98f), 0.83f, Z(-0.54f), 0xFF101010, 1);
	}
	if (car_fit >> P_ESCAPE & 1) {
		box(X(-0.5f), 0.26f, Z(0.28f), X(1.0f), 0.32f, Z(0.36f), 0xFF3A3C42, 1);
		box(X(1.0f), 0.22f, Z(0.15f), X(1.7f), 0.40f, Z(0.5f), 0xFF5A5C62, 1);
		box(X(1.7f), 0.28f, Z(0.28f), X(1.86f), 0.34f, Z(0.36f), 0xFFB8BCC4, 1);
		if (car_run)
			for (int i = 0; i < 3; i++) {
				const float t = fmodf((float)rm.frame * 0.02f + 0.33f * (float)i, 1.0f);
				disc(v3(X(1.9f + 0.5f * t), 0.3f + 0.25f * t, Z(0.32f)), v3(0.05f + 0.1f * t, 0, 0), v3(0, 0, 0.05f + 0.1f * t), ((uint32_t)(150.0f * (1.0f - t)) << 24) | 0x00B0B0B0u, 1.0f);
			}
	}
	if (car_fit >> P_TANQUE & 1) {
		box(X(0.65f), 0.24f, Z(-0.4f), X(1.25f), 0.34f, Z(0.4f), 0xFF3A3D45, 1);
		box(X(0.75f), 0.235f, Z(-0.42f), X(0.80f), 0.345f, Z(0.42f), 0xFF8A8D94, 1);
	}
	if (car_fit >> P_CAPO & 1) {
		quad(v3(X(-1.78f), 0.80f, Z(-0.80f)), v3(X(-1.78f), 0.80f, Z(0.80f)), v3(X(-0.55f), 0.90f, Z(0.80f)), v3(X(-0.55f), 0.90f, Z(-0.80f)), body, 1.0f);
		box(X(-1.82f), 0.62f, Z(-0.80f), X(-1.70f), 0.82f, Z(0.80f), body, 1);
		quad(v3(X(-1.78f), 0.80f, Z(-0.80f)), v3(X(-0.55f), 0.90f, Z(-0.80f)), v3(X(-0.55f), 0.88f, Z(-0.80f)), v3(X(-1.78f), 0.78f, Z(-0.80f)), 0xFF2A5654, 1.0f);
		box(X(-1.83f), 0.64f, Z(-0.3f), X(-1.82f), 0.74f, Z(0.3f), 0xFF202024, 1); // grade
	}
	for (int s = 0; s < 2; s++) {
		if (!(car_fit >> (s ? P_PD : P_PE) & 1))
			continue;
		const float a = s ? 0.78f : -0.84f, b = s ? 0.84f : -0.78f, zg = s ? 0.84f : -0.84f;
		box(X(-0.50f), 0.50f, Z(a), X(0.54f), 1.02f, Z(b), body, 1);
		car_glass(v3(X(-0.44f), 1.33f, Z(zg)), v3(X(0.48f), 1.33f, Z(zg)), v3(X(0.48f), 1.03f, Z(zg)), v3(X(-0.44f), 1.03f, Z(zg)));
		box(X(0.30f), 0.86f, Z(s ? 0.84f : -0.87f), X(0.44f), 0.90f, Z(s ? 0.87f : -0.84f), 0xFFC8CCD4, 1);
		box(X(-0.46f), 0.98f, Z(s ? 0.84f : -1.0f), X(-0.36f), 1.08f, Z(s ? 1.0f : -0.84f), 0xFF1E1E20, 1); // retrovisor
		box(X(0.0f), 0.52f, Z(s ? 0.84f : -0.845f), X(0.01f), 1.0f, Z(s ? 0.845f : -0.84f), 0xFF245250, 1); // fresta da porta
	}
	if (car_fit >> P_VIDRO & 1)
		car_glass(v3(X(-0.60f), 1.0f, Z(-0.76f)), v3(X(-0.60f), 1.0f, Z(0.76f)), v3(X(-0.32f), 1.34f, Z(0.76f)), v3(X(-0.32f), 1.34f, Z(-0.76f)));
	if (car_fit >> P_FAROIS & 1)
		for (int s = 0; s < 2; s++) {
			const float a = s ? 0.46f : -0.72f, b = s ? 0.72f : -0.46f;
			box(X(-1.84f), 0.55f, Z(a), X(-1.70f), 0.72f, Z(b), car_run ? 0xFFFFFBD0 : 0xFFC8C4A8, 1);
			if (car_run)
				quad(v3(X(-1.84f), 0.01f, Z(a)), v3(X(-1.84f), 0.01f, Z(b)), v3(X(-5.2f), 0.01f, Z(b + 0.9f)), v3(X(-5.2f), 0.01f, Z(a - 0.9f)), 0x28FFF0A0, -1.0f);
		}
	if (in_car) {
		car_interior();
		car_wheels(0);
	} else {
		car_wheels(2);
	}
}

static void obj_car_posed(void)
{
	if (car_px == CX && car_pz == CZ && car_yaw == CAR_YAW0) {
		obj_car();
		return;
	}
	xf.c = -sinf(car_yaw), xf.s = cosf(car_yaw);
	xf.hx = CX, xf.hz = CZ, xf.x = car_px, xf.z = car_pz, xf.dy = 0.0f;
	xf.ex = rm.ex, xf.ey = rm.ey, xf.ez = rm.ez;
	const float dx = rm.ex - car_px, dz = rm.ez - car_pz;
	rm.ex = xf.hx + xf.c * dx - xf.s * dz;
	rm.ez = xf.hz + xf.s * dx + xf.c * dz;
	xf.on = true;
	obj_car();
	xf.on = false;
	rm.ex = xf.ex, rm.ey = xf.ey, rm.ez = xf.ez;
}

// v58: FACHADA DA NOSSA CASA (garagem vista da rua): moldura do portão, pilares, cornija, lampiões, número, caixa de correio,
// degrau e jardim. Só decoração; a colisão do mundo não muda (tudo fora da faixa por onde se anda/dirige).
// v62: CASA por fora. Sobrado com a garagem embaixo, alas de cada lado com janelas e porta, andar de cima e telhado de duas águas.
// Só decoração vista da rua (x > -12,4 não é acessível a pé); desenhada ANTES das casas/árvores para ficar atrás delas.
static void hf_win(float z0, float z1, float y0, float y1, bool shut)
{
	const float X = GX0;
	const uint32_t trim = 0xFFF4F0E6, glass = night ? 0xFFFFE890 : 0xFF86AEDA;
	box(X - 0.17f, y0 - 0.1f, z0 - 0.1f, X - 0.12f, y1 + 0.1f, z1 + 0.1f, trim, 1);
	qx(z0, z1, y0, y1, X - 0.172f, -1, glass, night ? -1.0f : 1.0f);
	box(X - 0.19f, y0, (z0 + z1) * 0.5f - 0.025f, X - 0.17f, y1, (z0 + z1) * 0.5f + 0.025f, trim, 1);
	box(X - 0.3f, y0 - 0.14f, z0 - 0.15f, X - 0.12f, y0 - 0.06f, z1 + 0.15f, 0xFF8A8478, 1);
	if (shut) {
		box(X - 0.19f, y0 - 0.1f, z0 - 0.45f, X - 0.12f, y1 + 0.1f, z0 - 0.12f, 0xFF3A6A4A, 1);
		box(X - 0.19f, y0 - 0.1f, z1 + 0.12f, X - 0.12f, y1 + 0.1f, z1 + 0.45f, 0xFF3A6A4A, 1);
	}
}
static void house_front_draw(void)
{
	if (rm.ex > GX0)
		return;
	const float X = GX0, ZW = GRZ + 4.4f, H2 = 5.2f;
	const uint32_t wall = 0xFFE6D8B8, wall2 = 0xFFD2C4A4, trim = 0xFFF4F0E6, base = 0xFF8A8478, roofc = 0xFF9A3A2A, roofd = 0xFF7A2E22, wood = 0xFF6A4026;
	box(X - 0.12f, 0.0f, -ZW, X, 2.8f, -GRZ - 0.12f, wall, 1); // alas do térreo
	box(X - 0.12f, 0.0f, GRZ + 0.12f, X, 2.8f, ZW, wall, 1);
	box(X - 0.12f, 2.8f, -ZW, X, H2, ZW, wall, 1); // andar de cima, por cima da garagem
	box(X, 0.0f, -ZW - 0.12f, X + 6.5f, H2, -ZW, wall2, 1); // laterais
	box(X, 0.0f, ZW, X + 6.5f, H2, ZW + 0.12f, wall2, 1);
	box(X - 0.16f, 0.0f, -ZW, X - 0.12f, 0.45f, -GRZ - 0.12f, base, 1); // rodapé de pedra
	box(X - 0.16f, 0.0f, GRZ + 0.12f, X - 0.12f, 0.45f, ZW, base, 1);
	box(X - 0.2f, 0.0f, -ZW - 0.12f, X, H2, -ZW + 0.2f, trim, 1); // cantoneiras
	box(X - 0.2f, 0.0f, ZW - 0.2f, X, H2, ZW + 0.12f, trim, 1);
	box(X - 0.18f, 2.74f, -ZW - 0.1f, X, 2.88f, ZW + 0.1f, trim, 1); // friso entre os andares
	// telhado de duas águas (cumeeira paralela à rua)
	const float xe = X - 0.8f, ye = 5.0f, xr = X + 3.4f, yr = 6.9f, xb = X + 7.6f, zr = ZW + 0.5f;
	quad((V3){ xe, ye, -zr + 0.3f }, (V3){ xr, yr, -zr + 0.3f }, (V3){ xb, ye, -zr + 0.3f }, (V3){ xb, ye, -zr + 0.3f }, wall, 1.0f); // empenas
	quad((V3){ xe, ye, zr - 0.3f }, (V3){ xr, yr, zr - 0.3f }, (V3){ xb, ye, zr - 0.3f }, (V3){ xb, ye, zr - 0.3f }, wall, 1.0f);
	quad((V3){ xr, yr, -zr }, (V3){ xb, ye, -zr }, (V3){ xb, ye, zr }, (V3){ xr, yr, zr }, roofd, 1.0f);
	box(X + 4.3f, 6.0f, -4.6f, X + 4.9f, 8.0f, -4.1f, 0xFF8A4A3A, 1); // chaminé
	quad((V3){ xe, ye, -zr }, (V3){ xr, yr, -zr }, (V3){ xr, yr, zr }, (V3){ xe, ye, zr }, roofc, 1.0f);
	box(xe - 0.05f, 4.92f, -zr, xe + 0.1f, 5.1f, zr, trim, 1); // beiral
	hf_win(-5.6f, -3.9f, 0.8f, 2.1f, true); // térreo: janela e porta com janela
	hf_win(5.0f, 6.1f, 0.8f, 2.1f, true);
	box(X - 0.2f, 0.0f, 2.9f, X - 0.12f, 2.25f, 4.2f, trim, 1); // batente da porta
	box(X - 0.23f, 0.0f, 3.05f, X - 0.2f, 2.1f, 4.05f, wood, 1);
	box(X - 0.27f, 1.0f, 3.9f, X - 0.23f, 1.12f, 4.0f, 0xFFD8B020, 1);
	box(X - 1.0f, 2.35f, 2.7f, X - 0.12f, 2.45f, 4.4f, roofc, 1); // marquise
	box(X - 0.98f, 0.0f, 2.72f, X - 0.92f, 2.35f, 2.8f, trim, 1);
	box(X - 0.98f, 0.0f, 4.3f, X - 0.92f, 2.35f, 4.38f, trim, 1);
	box(X - 1.0f, 0.0f, 2.7f, X - 0.12f, 0.1f, 4.4f, 0xFF8E9096, 1); // degrau
	box(X - 1.5f, 0.0f, 2.9f, X - 1.0f, 0.05f, 4.2f, 0xFF8E9096, 1);
	hf_win(-5.4f, -3.9f, 3.4f, 4.6f, true); // andar de cima
	hf_win(-0.8f, 0.8f, 3.4f, 4.6f, false);
	hf_win(3.9f, 5.4f, 3.4f, 4.6f, true);
	box(X - 0.45f, 3.0f, -0.95f, X - 0.12f, 3.2f, 0.95f, 0xFF7A6A58, 1); // jardineira
	box(X - 0.42f, 3.2f, -0.9f, X - 0.14f, 3.45f, 0.9f, 0xFF2F7A34, 1);
}

static void garage_facade(void)
{
	if (rm.ex > GX0)
		return;
	const float xf = GX0 - 0.01f;
	const uint32_t pil = 0xFFCFCBC0, trim = 0xFF3A3C44;
	box(GX0 - 0.14f, 0.0f, -GRZ - 0.12f, GX0 + 0.02f, RH + 0.1f, -GRZ + 0.25f, pil, 1); // pilares de canto
	box(GX0 - 0.14f, 0.0f, GRZ - 0.25f, GX0 + 0.02f, RH + 0.1f, GRZ + 0.12f, pil, 1);
	box(GX0 - 0.1f, 0.0f, -1.72f, GX0 + 0.02f, 2.62f, -1.5f, pil, 1); // batentes do portão
	box(GX0 - 0.1f, 0.0f, 1.5f, GX0 + 0.02f, 2.62f, 1.72f, pil, 1);
	box(GX0 - 0.16f, 2.62f, -GRZ - 0.14f, GX0 + 0.02f, 2.78f, GRZ + 0.14f, trim, 1); // viga sobre o portão
	box(GX0 - 0.26f, RH + 0.1f, -GRZ - 0.2f, GX0 + 0.04f, RH + 0.28f, GRZ + 0.2f, 0xFF8A3A2A, 1); // cornija/beiral
	qx(-GRZ + 0.3f, -1.72f, 0.0f, 0.4f, xf, -1, 0xFF8A8478, 1.0f); // rodapé de pedra
	qx(1.72f, GRZ - 0.3f, 0.0f, 0.4f, xf, -1, 0xFF8A8478, 1.0f);
	for (int k = -1; k <= 1; k += 2) { // lampiões ao lado do portão
		const float z = (float)k * 1.95f;
		box(GX0 - 0.16f, 1.95f, z - 0.1f, GX0 - 0.02f, 2.3f, z + 0.1f, trim, 1);
		qx(z - 0.07f, z + 0.07f, 2.0f, 2.25f, GX0 - 0.165f, -1, night ? 0xFFFFE890 : 0xFFD8D8C8, night ? -1.0f : 1.0f);
	}
	qx(-0.2f, 0.2f, 2.0f, 2.3f, xf, -1, 0xFFF4F4F0, 1.0f); // plaquinha do número
	qx(-0.12f, -0.06f, 2.06f, 2.24f, xf - 0.003f, -1, 0xFF20222A, 1.0f);
	qx(0.0f, 0.12f, 2.06f, 2.24f, xf - 0.003f, -1, 0xFF20222A, 1.0f);
	box(GX0 - 0.7f, 0.0f, -1.6f, GX0 - 0.02f, 0.06f, 1.6f, 0xFF8E9096, 1); // rampa/soleira de concreto
	for (int k = -1; k <= 1; k += 2) { // canteiros e arbustos ao lado da entrada de carros
		const float z0 = k > 0 ? 2.0f : -2.55f;
		box(GX0 - 3.2f, 0.0f, z0, GX0 - 0.2f, 0.28f, z0 + 0.55f, 0xFF7A6A58, 1);
		box(GX0 - 3.1f, 0.28f, z0 + 0.05f, GX0 - 0.3f, 0.6f, z0 + 0.5f, 0xFF2F7A34, 1);
		for (int i = 0; i < 4; i++)
			box(GX0 - 2.9f + 0.7f * (float)i, 0.6f, z0 + 0.2f, GX0 - 2.8f + 0.7f * (float)i, 0.68f, z0 + 0.3f, (i & 1) ? 0xFFE04A5A : 0xFFF0D040, 1);
	}
	box(-14.1f, 0.0f, 2.75f, -14.0f, 0.9f, 2.85f, 0xFF4A3A2A, 1); // caixa de correio
	box(-14.25f, 0.9f, 2.65f, -13.85f, 1.15f, 3.0f, 0xFF3A70D0, 1);
}

static void garage_draw_world(void)
{
	// v56: vista de fora (rua ou lados), os móveis e o carro saem ANTES das paredes e do teto, que os cobrem; só não vale
	// olhando para dentro pelo portão aberto.
	const bool out = rm.ex < AX0 && (rm.ex < GX0 || fabsf(rm.ez) > GRZ) && !(rm.ex < GX0 && fabsf(rm.ez) < GRZ + 1.0f && car_gate > 0.02f);
	if (!out)
		draw_garage_shell();
	dq_begin();
	Furniture f[9] = { { car_px, car_pz, obj_car_posed }, { -6.5f, -1.9f, obj_tools }, { -11.2f, -1.8f, obj_tires }, { -9.3f, 2.2f, obj_shelf_g }, { -6.2f, 1.9f, obj_pallet },
		{ -8.5f, -2.3f, obj_pegboard }, { -11.15f, 1.85f, obj_barrel }, { -6.2f, -2.3f, obj_poster_g } };
	float d[9];
	const int n = 8;
	for (int i = 0; i < n; i++)
		d[i] = (f[i].x - rm.ex) * (f[i].x - rm.ex) + (f[i].z - rm.ez) * (f[i].z - rm.ez);
	for (int i = 0; i < n; i++) {
		int far = i;
		for (int j = i + 1; j < n; j++)
			if (d[j] > d[far])
				far = j;
		const float td = d[i];
		const Furniture tf = f[i];
		d[i] = d[far];
		f[i] = f[far];
		d[far] = td;
		f[far] = tf;
		f[i].draw();
	}
	dq_flush();
	if (out)
		draw_garage_shell();
	garage_facade();
}

static void draw_outdoors(void);
static void draw_garage(void)
{
	if (world_draw_inside()) // v49: dentro de uma casa só o interior é desenhado
		return;
	if (car_gate > 0.02f || world_on)
		draw_outdoors();
	garage_draw_world();
}

// ---- v48: a rua do lado de fora do portão (amostra do mundo aberto) ----
// v62: árvore i (W_TREE0..W_TREE1-1) e poste i (-9..16) da rua 1; posição para ordenar por distância
static bool tree_pos(int i, float *x, float *z)
{
	*z = -62.0f + 9.0f * (float)i + 3.0f * hash01((uint32_t)(i * 13 + 2)), *x = (i & 1) ? -14.2f : -24.6f;
	return true;
}
static void tree_draw(int i)
{
	float x, z;
	tree_pos(i, &x, &z);
	tube_y(x, z, 0.14f, 0.1f, 0.0f, 1.8f, 0xFF5A4030, 6, 1.0f);
	tube_y(x, z, 1.25f, 0.1f, 1.5f, 4.2f, (i % 3) ? 0xFF3C7A3A : 0xFF4C8A32, 8, 1.0f);
}
static void lamp_draw(int i)
{
	const float z = -56.0f + 16.0f * (float)i, x = -15.3f;
	box(x - 0.05f, 0.0f, z - 0.05f, x + 0.05f, 5.0f, z + 0.05f, 0xFF30323A, 1);
	box(x - 0.9f, 4.95f, z - 0.06f, x, 5.05f, z + 0.06f, 0xFF30323A, 1);
	disc((V3){ x - 0.9f, 4.93f, z }, (V3){ 0.25f, 0, 0 }, (V3){ 0, 0, 0.25f }, night ? 0xFFFFE8A0 : 0xFFD8D8D0, -1.0f);
}

static void draw_outdoors(void)
{
	uint32_t st, sb, gr;
	if (raining)
		st = 0xFF59616C, sb = 0xFF9CA6B0, gr = 0xFF47523F;
	else if (night)
		st = 0xFF050918, sb = 0xFF22386A, gr = 0xFF0B120B;
	else
		st = 0xFF4A9AE8, sb = 0xFFDCF0FF, gr = 0xFF6F9A4C;
	const float W = -224.0f, H = 210.0f, XE = 70.0f; // XE: céu e grama continuam atrás da casa (v62g) // v61: céu e grama do mapa ampliado
	surf((V3){ W, 60, -H }, (V3){ W, 60, H }, (V3){ W, 0, H }, (V3){ W, 0, -H }, st, sb, 6, 3, -1.0f); // céu
	surf((V3){ W, 60, H }, (V3){ XE, 60, H }, (V3){ XE, 0, H }, (V3){ W, 0, H }, st, sb, 4, 3, -1.0f);
	surf((V3){ XE, 60, -H }, (V3){ W, 60, -H }, (V3){ W, 0, -H }, (V3){ XE, 0, -H }, st, sb, 4, 3, -1.0f);
	surf((V3){ XE, 0, -H }, (V3){ W, 0, -H }, (V3){ W, 0, H }, (V3){ XE, 0, H }, shade(gr, 0.8f), gr, 8, 8, -1.0f); // grama
	surf((V3){ W, 60, -H }, (V3){ XE, 60, -H }, (V3){ XE, 60, H }, (V3){ W, 60, H }, st, st, 4, 4, -1.0f); // v62: teto do céu (antes aparecia fundo preto olhando para cima)
	surf((V3){ XE, 60, -H }, (V3){ XE, 60, H }, (V3){ XE, 0, H }, (V3){ XE, 0, -H }, st, sb, 6, 3, -1.0f); // céu a leste, atrás da casa
	disc((V3){ -223.0f, 40.0f, 20.0f }, (V3){ 0, 0, 3.0f }, (V3){ 0, 3.0f, 0 }, night ? 0xFFF2F5FF : 0xFFFFF0A0, -1.0f);
	// entrada de carros, rua e calçadas
	const uint32_t conc = night ? 0xFF3A3C40 : 0xFFA0A29C, asf = night ? 0xFF16171B : 0xFF3A3D44, sid = night ? 0xFF4A4C50 : 0xFFB8B4A8;
	quad((V3){ GX0, 0.003f, -1.9f }, (V3){ -15.6f, 0.003f, -1.9f }, (V3){ -15.6f, 0.003f, 1.9f }, (V3){ GX0, 0.003f, 1.9f }, conc, -1.0f);
	quad((V3){ -15.6f, 0.002f, -H }, (V3){ -22.6f, 0.002f, -H }, (V3){ -22.6f, 0.002f, H }, (V3){ -15.6f, 0.002f, H }, asf, -1.0f);
	quad((V3){ -15.0f, 0.004f, -H }, (V3){ -15.6f, 0.004f, -H }, (V3){ -15.6f, 0.004f, H }, (V3){ -15.0f, 0.004f, H }, sid, -1.0f);
	quad((V3){ -22.6f, 0.004f, -H }, (V3){ -23.4f, 0.004f, -H }, (V3){ -23.4f, 0.004f, H }, (V3){ -22.6f, 0.004f, H }, sid, -1.0f);
	for (float z = -206.0f; z < 206.0f; z += 6.0f) // faixa tracejada
		quad((V3){ -19.05f, 0.005f, z }, (V3){ -19.15f, 0.005f, z }, (V3){ -19.15f, 0.005f, z + 2.6f }, (V3){ -19.05f, 0.005f, z + 2.6f }, 0xFFE8D060, -1.0f);
	// prédios do outro lado (de longe para perto)
	static const uint32_t pal[5] = { 0xFF8A6E5A, 0xFF6E7A8A, 0xFFA09484, 0xFF7A6A7E, 0xFF6A8478 };
	for (int i = 0; i < 40; i++) {
		const float z = -210.0f + 10.5f * (float)i, hh = 6.0f + 9.0f * hash01((uint32_t)(i * 7 + 3)), x1 = -202.0f - 3.0f * hash01((uint32_t)(i * 5 + 1));
		box(-222.0f, 0.0f, z, x1, hh, z + 9.0f, pal[i % 5], 1);
		for (int r = 0; r < (int)(hh / 2.2f); r++)
			for (int c = 0; c < 3; c++) {
				const bool lit = hash01((uint32_t)(i * 31 + r * 5 + c)) > 0.45f;
				qx(z + 1.0f + 2.6f * (float)c, z + 2.4f + 2.6f * (float)c, 1.2f + 2.2f * (float)r, 2.4f + 2.2f * (float)r, x1 + 0.02f, 1,
					night ? (lit ? 0xFFFFD878 : 0xFF10141E) : 0xFF86AEDA, night && lit ? -1.0f : 1.0f);
			}
	}
	world_draw_extra(); // v49: casas e rua 2 (antes das árvores, que ficam na frente)
	// árvores e postes da rua 1: desenhados dentro de world_draw_extra, na mesma ordem de distância das casas (v62)
}

// ---- tela: lista de peças, progresso, avisos ----
static void garage_hud(float w, float h)
{
	char t[128];
	if (car_drive && !rm.rmode) {
		ui_rect(w - 230, h - 120, 200, 80, 0xB0000000);
		snprintf(t, sizeof t, "%d", (int)(fabsf(car_v) * 216.0f));
		ui_text_center(w - 130, h - 112, 3, 0xFFFFFFFF, t);
		ui_text_center(w - 130, h - 64, 1, 0xFF9AA4B4, car_v < -0.005f ? "KM/H  RE" : "KM/H");
		ui_rect(30, h - 120, 560, 80, 0xB0000000);
		ui_text(46, h - 108, 1, 0xFFFFE070, rm.ron ? "RADIO LIGADO" : "RADIO DESLIGADO (D-pad Dir abre o radio)");
		if (rm.ron) {
			ui_text(46, h - 84, 1, 0xFFFFFFFF, rm.rname);
			ui_text(46, h - 62, 1, 0xFF9AA4B4, rm.rinfo);
		}
		ui_text_center(w * 0.5f, 24, 1, 0xFFE8FFD0, "RT: acelera    LT: freia e re    Girar: volante    D-pad Dir: radio    B: descer");
		return;
	}
	if (rm.rmode)
		return;
	if (!garage_open() && rm.x > AX0 && rm.x < AX0 + 1.3f && rm.z > GD_ZA - 0.4f && rm.z < GD_ZB + 0.4f && sinf(rm.yaw) < -0.5f && !rm.paused) {
		ui_rect(w * 0.5f - 250, h * 0.62f, 500, 40, 0xB0000000);
		snprintf(t, sizeof t, "GARAGEM TRANCADA - libera no nível %d (você: nível %d)", GARAGE_LEVEL, shop_level());
		ui_text_center(w * 0.5f, h * 0.62f + 14, 1, 0xFFFF8070, t);
	}
	if (car_work >= 0) {
		ui_rect(w * 0.5f - 230, h * 0.60f, 460, 70, 0xC0000000);
		snprintf(t, sizeof t, "Instalando: %s", cpart[car_work].name);
		ui_text_center(w * 0.5f, h * 0.60f + 12, 1, 0xFFFFE070, t);
		ui_rect(w * 0.5f - 200, h * 0.60f + 40, 400, 14, 0xFF202830);
		ui_rect(w * 0.5f - 200, h * 0.60f + 40, 400.0f * (float)car_work_t / 70.0f, 14, 0xFF7BE02A);
		return;
	}
	if (car_msg_t > 0 && rm.x < AX0 + 0.6f)
		ui_text_center(w * 0.5f, h * 0.2f + 36, 1, 0xFFFFE070, car_msg);
	if (!car_aim || rm.paused)
		return;
	const int n = car_next();
	const float px = 24, py = h * 0.16f, pw = 330, ph = 40 + 20.0f * CAR_N;
	ui_rect(px, py, pw, ph, 0xB0000000);
	ui_rect(px, py, pw, 2, 0xFFFFD35A);
	int fit = 0;
	for (int i = 0; i < CAR_N; i++)
		fit += car_fit >> i & 1;
	snprintf(t, sizeof t, "CARRO  %d/%d peças", fit, CAR_N);
	ui_text(px + 12, py + 12, 1, 0xFFFFD35A, t);
	for (int i = 0; i < CAR_N; i++) {
		const bool f = car_fit >> i & 1, a = car_arr >> i & 1, o = car_own >> i & 1;
		snprintf(t, sizeof t, "%s %s", f ? "[x]" : (a ? "[c]" : (o ? "[~]" : "[ ]")), cpart[i].name);
		ui_text(px + 12, py + 36 + 20.0f * (float)i, 1, f ? 0xFF8BEA6A : (a ? 0xFFFFE070 : (o ? 0xFF9CC8FF : 0xFFB8C0CC)), t);
	}
	ui_text(px + 12, py + ph + 4, 1, 0xFF9AA4B4, "[c] na caixa   [~] a caminho   [ ] falta comprar");
	const float by = h * 0.62f;
	ui_rect(w * 0.5f - 230, by, 460, 40, 0xB0000000);
	ui_rect(w * 0.5f - 230, by, 460, 2, 0xFF6ACB1B);
	if (n >= 0)
		snprintf(t, sizeof t, "A  Instalar: %s", cpart[n].name);
	else if (car_fit == CAR_ALL)
		snprintf(t, sizeof t, "A  %s o motor%s", car_run ? "Desligar" : "Ligar", car_run ? "   D-pad Esq  Dirigir" : "");
	else
		snprintf(t, sizeof t, "Compre peças no PC do anexo (aba AutoPeças)");
	ui_text_center(w * 0.5f, by + 14, 1, 0xFFE8FFD0, t);
	if (car_fit >> P_RADIO & 1)
		ui_text_center(w * 0.5f, by + 50, 1, 0xFFB8C0CC, "D-pad Dir  Ouvir o rádio do carro");
}

// ---- v46: painel ADM (mod menu) do menu inicial. cmd: ver app.c ----
void room_admin(int cmd)
{
	shop_load();
	car_load();
	switch (cmd) {
	case 0: shop_earn(1000); break;
	case 1: shop_earn(10000); break;
	case 2: shop_admin_level(shop_level() + 1); break;
	case 3: shop_admin_level(9); break;
	case 4: shop_admin_level(1); break;
	case 5: car_unlock = !car_unlock; break;
	case 6:
		car_own = car_arr = CAR_ALL;
		break;
	case 7:
		car_own = car_arr = car_fit = CAR_ALL;
		break;
	case 8:
		car_own = car_arr = car_fit = 0;
		car_run = car_paid = false;
		break;
	case 9: // teleporta para a garagem (o app já chamou room_open)
		rm.x = -6.0f, rm.z = 0.45f, rm.yaw = -0.5f * PI_F;
		break;
	case 10: // teleporta para o anexo
		rm.x = -4.7f, rm.z = 0.0f, rm.yaw = -0.5f * PI_F;
		break;
	}
	car_save();
}

void room_admin_status(char *out, int n)
{
	shop_load();
	car_load();
	int fit = 0, arr = 0;
	for (int i = 0; i < CAR_N; i++)
		fit += car_fit >> i & 1, arr += car_arr >> i & 1;
	snprintf(out, (size_t)n, "R$ %d   Nível %d   Garagem: %s   Peças: %d na caixa, %d/%d instaladas", shop_money(), shop_level(),
		garage_open() ? "liberada" : "trancada", arr, fit, CAR_N);
}

#endif
