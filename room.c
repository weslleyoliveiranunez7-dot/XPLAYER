#include "stb_image.h"
#include "xsdk/gpu.h"
#include "room.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "games.h"
#include "sfx.h"
#include "shop.h"
#include "ui.h"
#include "xsdk/log.h"

// Mundo em metros: X leste, Y cima, Z norte. O quarto é um caixote convexo, então a ordem do pintor
// (piso, teto, paredes, depois o que fica sobre elas) basta: não precisa de buffer de profundidade.
#define RX 2.2f // meia largura
#define RZ 1.8f // meia profundidade
#define RH 2.6f // pé-direito
#define AX0 (-5.4f) // parede oeste do anexo (v24)
#define DOOR_ZA (-0.95f) // vão da porta na parede oeste
#define DOOR_ZB (-0.05f)
#define DOOR_H 2.06f
#define EYE 1.62f
#define NEAR_Z 0.08f
#define PI_F 3.14159265f
#define MOVE_SPEED 0.040f // m por passo (2,4 m/s; a lógica roda a 60 passos por segundo)
#define TURN_SPEED 0.047f
#define LOOK_STEP 0.038f
#define MOVE_ACCEL 0.17f // quanto da diferença entra a cada passo ao arrancar
#define MOVE_BRAKE 0.24f // idem ao parar
#define LOOK_ACCEL 0.30f
#define WALL_MARGIN 0.40f
#define MAX_POLY 28
#define PLAYER_R 0.28f

typedef struct {
	float x, y, z;
} V3;
typedef struct {
	float x, y, z; // espaço da câmera
	float c[4]; // rgba 0..1 (pode passar de 1: realce)
} PV;

static struct {
	bool open, paused, hints, tv_near, tv_req, tv_bars, playing, disc_on, started;
	int sel;
	bool editing; // menu "Decorar quarto"
	int gmode; // guitarra: G_IDLE, G_TAKE (pegando e afinando), G_PLAY (jogo de ritmo), G_PUT (verificando e guardando)
	float gt, gstrum; // quadros da animação; balanço ao palhetar
	uint32_t gheld; // trastes apertados (bits 0 a 4) durante o jogo
	bool gaim, gready; // olhando para a guitarra; pronta para o jogo
	int rmode; // rádio: R_NONE, R_IN (indo até ela), R_VIEW (ouvindo), R_OUT (voltando)
	float rt, crouch, rhand, rtouch_t; // quadros da animação; câmera abaixada; mão no botão; tempo desde o último toque
	float ox, oz, oyaw, opitch; // onde o jogador estava
	bool raim, ropened;
	int rtouch, rlast, rvol, ridx, rcount; // botão tocado agora (0 nenhum, 1 volume, 2 sintonia) e o último
	float rtune;
	bool ron, rsearch;
	char rname[56], rinfo[64];
	bool needle, cue, tv_on, aim_platter; // agulha no disco; esperando a música; TV ligada
	const XsdkTexture *tv_img;
	float head_x, head_y, head_z; // cabeça do braço (a mão segue)
	int seq; // SEQ_NONE, SEQ_TAKE ou SEQ_RETURN
	float seq_t; // quadros desde o começo da sequência
	int32_t on_album; // disco que está na vitrola (a capa fica em pé ao lado); -1 nenhum
	int32_t next_album; // pegar este depois de devolver; -1 nenhum
	int32_t aim; // capa da estante sob a mira; -1 nenhuma
	bool aim_return; // mirando a vitrola ou o vão: A devolve
	int32_t placed; // disco que acabou de assentar; -1 nenhum
	uint32_t page; // a estante mostra 64 discos por vez
	float progress;
	float seq_x0, seq_z0, seq_yaw0, seq_pitch0;
	uint32_t frame;
	float x, z, yaw, pitch, bob, spin, arm;
	float w, h, focal, ex, ey, ez, sy, cy, sp, cp;
	int sit;     // 0 em pé, 1 sentando, 2 sentado, 3 levantando
	float sit_k; // 0 em pé, 1 sentado
	float sit_x, sit_z, sit_x0, sit_z0, sit_yaw, sit_pitch; // volta ao lugar de antes
	bool caim;   // mirando a cadeira
	bool laim;   // mirando o abajur / despertador
	int oaim;    // oficina: 0 nada, 1 PC, 2 bancada, 3 caixa
	// v38: velocidades suavizadas (para frente, de lado, giro, olhar) e o passo da última vez que valeram
	float vf, vs, vturn, vlook, bob_amp;
	uint32_t walk_frame, look_frame;
} rm;

static uint32_t lib_count;
static bool juke_req, toy_arcade;
static int weather, rain_t, flash_t, sleep_t, pet_t, life_aim; // weather: 0 automático, 1 chuva, 2 sem chuva
static bool raining;
static float cat_x, cat_z, cat_tx, cat_tz;
static int pet_kind, pet_state, pet_timer, pet_hunger, pet_wait, bowl_food, pet_face = 1, pet_dip; // v36: rotina do bichinho
static int pet_out_wait; // v37: contagem até o bichinho querer sair de casa
static bool pet_gone;  // v37: o bichinho está fora de casa (não aparece, não dá carinho)
static int ration, gshape, rskin; // ração, formato da guitarra e vinil raro em uso
static struct { float x, z; int kind; bool used; } mess[3]; // xixi e cocô no chão
#define BOWL_X 0.46f
#define BOWL_Z -1.68f
static void store_load(void);
static void pet_reset(void);
static int gskin; // cor da guitarra
static const uint32_t gskins[5][3] = { { 0xFFC2261C, 0xFF7A140E, 0xFF8E1A12 }, { 0xFF2060D0, 0xFF103070, 0xFF184090 },
	{ 0xFF202226, 0xFF0A0A0C, 0xFF141416 }, { 0xFF50B018, 0xFF2A6008, 0xFF387810 }, { 0xFFE0B040, 0xFF806018, 0xFFA87C24 } };
static RoomAlbumFn lib_get;

enum { SEQ_NONE, SEQ_TAKE, SEQ_RETURN, SEQ_CUE };
enum { G_IDLE, G_TAKE, G_PLAY, G_PUT };
enum { R_NONE, R_IN, R_VIEW, R_OUT };
enum { SURF_DESK, SURF_NIGHT, SURF_SHELF, SURFS }; // móveis onde dá para apoiar objetos
static void draw_items(int surface);
#define CUE_CAM 30.0f
#define CUE_GRAB 22.0f // mão chega ao braço
#define CUE_MOVE 90.0f // braço levanta, gira e desce com a mão
#define CUE_END (CUE_GRAB + CUE_MOVE + 20.0f)
#define SHELF_SLOTS 64u
#define SHELF_X -1.848f
#define SEQ_CAM 55.0f // câmera vai até a vitrola
#define TAKE_PLACED 185.0f
#define TAKE_END 215.0f
#define RET_IN 160.0f // a capa entrou no vão
#define RET_END 185.0f

static float sstep(float t) { t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); return t * t * (3.0f - 2.0f * t); }

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

static float ease(float v, float target)
{
	v += (target - v) * (fabsf(target) > fabsf(v) ? MOVE_ACCEL : MOVE_BRAKE);
	return fabsf(v - target) < 0.0005f ? target : v;
}

// Girar e olhar com aceleração curta. scale < 1 deixa a mira mais fina perto dos discos.
static void player_look(const RoomPad *p, float scale)
{
	if (rm.frame - rm.look_frame > 1u) // voltou de um menu ou animação: começa parado
		rm.vturn = rm.vlook = 0.0f;
	rm.look_frame = rm.frame;
	rm.vturn += (p->turn * scale - rm.vturn) * LOOK_ACCEL;
	rm.vlook += (p->look * scale - rm.vlook) * LOOK_ACCEL;
	rm.yaw += rm.vturn * TURN_SPEED;
	rm.pitch = clampf(rm.pitch + rm.vlook * LOOK_STEP, -1.1f, 0.6f);
	if (rm.yaw > PI_F)
		rm.yaw -= 2.0f * PI_F;
	else if (rm.yaw < -PI_F)
		rm.yaw += 2.0f * PI_F;
}

// Decoração escolhida pelo jogador.
#define THEMES 5
#define POSTER_SETS 6 // 5 arrumações e "sem pôsteres"
static int theme, poster_set, light_mode;

// Dia e noite. O relógio do console está em UTC; o fuso vem de game:/relogio.txt (padrão -3, Brasília).
enum { DAY_AUTO, DAY_DAY, DAY_NIGHT };
static int day_mode, clock_min = -1, clock_zone = -3;
static bool lamp_off, night, sky_loaded;

static void sky_save(void)
{
	FILE *const f = fopen("game:/xplayer_luz.dat", "w");
	if (f) {
		fprintf(f, "%d %d\n", day_mode, lamp_off ? 1 : 0);
		fclose(f);
	}
}

static void sky_update(void)
{
	if (!sky_loaded) {
		sky_loaded = true;
		FILE *f = fopen("game:/xplayer_luz.dat", "r");
		if (f) {
			int m = 0, off = 0;
			if (fscanf(f, "%d %d", &m, &off) == 2 && m >= DAY_AUTO && m <= DAY_NIGHT)
				day_mode = m, lamp_off = off != 0;
			fclose(f);
		}
		f = fopen("game:/relogio.txt", "r");
		if (f) {
			int z = 0;
			if (fscanf(f, "%d", &z) == 1 && z >= -12 && z <= 14)
				clock_zone = z;
			fclose(f);
		}
	}
	const time_t t = time(NULL);
	clock_min = t > 0 ? (int)((((long long)t + clock_zone * 3600) % 86400) / 60) : -1;
	night = day_mode == DAY_NIGHT || (day_mode == DAY_AUTO && clock_min >= 0 && (clock_min < 6 * 60 || clock_min >= 18 * 60));
}
#define LIGHTS 4
static const char *const light_name[LIGHTS] = { "Luz: normal", "Luz: forte", "Luz: baixa", "Luz: apagada" };
static const float light_rgb[LIGHTS][3] = { { 1.0f, 1.0f, 1.0f }, { 1.45f, 1.4f, 1.3f }, { 0.65f, 0.55f, 0.45f }, { 0.28f, 0.3f, 0.46f } };

static void unpack(uint32_t c, float o[4])
{
	o[0] = (float)((c >> 16) & 255u) / 255.0f;
	o[1] = (float)((c >> 8) & 255u) / 255.0f;
	o[2] = (float)(c & 255u) / 255.0f;
	o[3] = (float)((c >> 24) & 255u) / 255.0f;
	// Troca o verde do quarto pela cor do tema, mantendo claro e escuro.
	const float r = o[0], g = o[1], b = o[2];
	if (theme && g > 0.25f && g > r * 1.15f && g > b * 1.6f) {
		const float t[4][3] = { { b, r, g }, { g, b, b }, { r, b, g }, { g, r, b * 0.5f } };
		for (int k = 0; k < 3; k++)
			o[k] = t[theme - 1][k];
	}
}

static uint32_t pack(const float c[4])
{
	const uint32_t r = (uint32_t)(clampf(c[0], 0, 1) * 255.0f + 0.5f);
	const uint32_t g = (uint32_t)(clampf(c[1], 0, 1) * 255.0f + 0.5f);
	const uint32_t b = (uint32_t)(clampf(c[2], 0, 1) * 255.0f + 0.5f);
	const uint32_t a = (uint32_t)(clampf(c[3], 0, 1) * 255.0f + 0.5f);
	return a << 24 | r << 16 | g << 8 | b;
}

static float hash01(uint32_t k)
{
	k ^= k >> 16;
	k *= 0x45d9f3bu;
	k ^= k >> 16;
	k *= 0x45d9f3bu;
	k ^= k >> 16;
	return (float)(k & 0xFFFFu) / 65535.0f;
}

// e^x aproximado para x <= 0 (só para a luz falsa): 8 multiplicações em vez de expf por vértice.
static inline float fexp(float x)
{
	if (x < -24.0f)
		return 0.0f;
	float y = 1.0f + x * (1.0f / 256.0f);
	for (int i = 0; i < 8; i++)
		y *= y;
	return y;
}

// Luz falsa: a janela (norte) e a lâmpada do teto iluminam; longe delas escurece. Dá o clima sépia.
static float light(V3 p)
{
	const float wx = p.x - 0.6f, wy = p.y - 1.5f, wz = p.z - RZ;
	const float lx = p.x, ly = p.y - RH, lz = p.z;
	const float dw = wx * wx + wy * wy + wz * wz;
	const float dl = lx * lx + ly * ly + lz * lz;
	const float ax = p.x + 3.8f, aq = ax * ax + ly * ly + lz * lz; // lâmpada do anexo
	return 0.78f + 0.55f * fexp(-dw * (1.0f / 7.0f)) + 0.35f * fexp(-dl * 0.2f) + 0.40f * fexp(-aq * 0.2f) + 0.45f * fexp(-((p.x + 8.7f) * (p.x + 8.7f) + ly * ly + lz * lz) * 0.15f); // v45: lâmpada da garagem
}

// lit < 0: emissivo (sem luz falsa).
// Objeto móvel sendo desenhado: roda em torno de (hx, hz) e leva para (x, y, z). ex/ey/ez é a câmera de verdade.
static struct {
	bool on;
	float c, s, hx, hz, x, dy, z, ex, ey, ez;
} xf;

static PV to_cam(V3 p, const float col[4], float lit)
{
	if (xf.on) {
		const float lx = p.x - xf.hx, lz = p.z - xf.hz;
		p.x = xf.x + xf.c * lx + xf.s * lz;
		p.z = xf.z - xf.s * lx + xf.c * lz;
		p.y += xf.dy;
	}
	const float dx = p.x - (xf.on ? xf.ex : rm.ex), dy = p.y - (xf.on ? xf.ey : rm.ey), dz = p.z - (xf.on ? xf.ez : rm.ez);
	const float x = dx * rm.cy - dz * rm.sy;
	const float zf = dx * rm.sy + dz * rm.cy;
	PV v;
	v.x = x;
	v.y = dy * rm.cp - zf * rm.sp;
	v.z = dy * rm.sp + zf * rm.cp;
	const float k = lit < 0 ? 1.0f : lit * light(p);
	float amb[3] = { 1.0f, 1.0f, 1.0f };
	if (night && lit >= 0) { // luar; com o abajur aceso, claridade quente perto dele
		amb[0] = 0.30f, amb[1] = 0.34f, amb[2] = 0.52f;
		if (!lamp_off) {
			const float ax = p.x - 0.975f, ay = p.y - 0.9f, az = p.z + 1.56f, g = fexp(-(ax * ax + ay * ay + az * az) * 0.4f);
			amb[0] += 0.14f + 0.95f * g, amb[1] += 0.08f + 0.65f * g, amb[2] += 0.02f + 0.30f * g;
		}
	}
	if (p.x < AX0 + 0.05f) // v45: a garagem tem a própria luz (não escurece com a noite)
		amb[0] = amb[1] = amb[2] = 1.0f;
	for (int i = 0; i < 3; i++) // o que brilha sozinho (lit < 0) não muda com a luz
		v.c[i] = lit < 0 ? col[i] : fminf(col[i] * k * light_rgb[light_mode][i] * amb[i], 1.0f);
	v.c[3] = col[3];
	return v;
}

// v44: sem z-buffer (a GPU do console não tem superfície de profundidade neste app), então os polígonos dos OBJETOS
// (móveis e decoração) são guardados e desenhados do mais longe ao mais perto, polígono por polígono, e não mais objeto por objeto.
// Polígonos no mesmo plano e sobrepostos na tela (detalhes colados numa face, pôster, tela) formam um grupo e saem juntos, na ordem de chamada.
// Chave do grupo = ponto mais distante (assim o tampo da mesa sai antes da caneca em cima dele). O quarto em si (piso/paredes) não passa por aqui.
typedef struct {
	float nx, ny, nz, nd; // plano em espaço de câmera, normal virada para a câmera (0,0,0 = degenerado)
	float cam[MAX_POLY * 3], bb[4]; // vértices em espaço de câmera e caixa na tela
	int grp, m;
	const XsdkTexture *tex;
	float xy[MAX_POLY * 2], col[MAX_POLY * 4], uv[8];
	uint32_t cc[4];
} DQ;
enum { DQ_MAX = 2600, DQ_BACK = 64, DQ_WIN = 96 };
static DQ dq_pool[DQ_MAX];
static int dq_ord[DQ_MAX];
static float dq_gz[DQ_MAX], dq_gb[DQ_MAX][4]; // por grupo: z mais distante e caixa na tela
static int dq_n;
static bool dq_on;

static void dq_out(const DQ *e)
{
	if (e->tex)
		ui_quad4(e->tex, e->xy, e->uv, e->cc);
	else
		ui_fan(e->xy, e->col, e->m);
}

static void dq_push(const XsdkTexture *tex, int m, const float *cam, const float *xy, const float *col, const float *uv, const uint32_t *cc)
{
	static DQ tmp;
	DQ *e = dq_n < DQ_MAX ? &dq_pool[dq_n] : &tmp;
	e->m = m;
	e->tex = tex;
	memcpy(e->xy, xy, sizeof(float) * 2 * (size_t)m);
	memcpy(e->cam, cam, sizeof(float) * 3 * (size_t)m);
	if (col)
		memcpy(e->col, col, sizeof(float) * 4 * (size_t)m);
	if (uv)
		memcpy(e->uv, uv, sizeof e->uv);
	if (cc)
		memcpy(e->cc, cc, sizeof e->cc);
	if (dq_n >= DQ_MAX) { // fila cheia: desenha direto (raro)
		dq_out(e);
		return;
	}
	float nx = 0, ny = 0, nz = 0, zmax = cam[2], bx0 = 1e9f, by0 = 1e9f, bx1 = -1e9f, by1 = -1e9f;
	for (int i = 0; i < m; i++) {
		const float *a = cam + 3 * i, *b = cam + 3 * ((i + 1) % m);
		nx += (a[1] - b[1]) * (a[2] + b[2]);
		ny += (a[2] - b[2]) * (a[0] + b[0]);
		nz += (a[0] - b[0]) * (a[1] + b[1]);
		zmax = fmaxf(zmax, a[2]);
		bx0 = fminf(bx0, xy[2 * i]), bx1 = fmaxf(bx1, xy[2 * i]);
		by0 = fminf(by0, xy[2 * i + 1]), by1 = fmaxf(by1, xy[2 * i + 1]);
	}
	const float len = sqrtf(nx * nx + ny * ny + nz * nz);
	e->nx = e->ny = e->nz = e->nd = 0;
	int grp = dq_n;
	if (len > 1e-9f) {
		e->nx = nx / len, e->ny = ny / len, e->nz = nz / len;
		e->nd = e->nx * cam[0] + e->ny * cam[1] + e->nz * cam[2];
		if (e->nd > 0)
			e->nx = -e->nx, e->ny = -e->ny, e->nz = -e->nz, e->nd = -e->nd;
		for (int k = dq_n - 1; k >= 0 && k >= dq_n - DQ_BACK; k--) {
			const DQ *c = &dq_pool[k];
			if (c->nx == 0 && c->ny == 0 && c->nz == 0)
				continue;
			if (fabsf(e->nx * c->nx + e->ny * c->ny + e->nz * c->nz) < 0.9995f)
				continue;
			const float *gb = dq_gb[c->grp];
			if (bx1 < gb[0] || bx0 > gb[2] || by1 < gb[1] || by0 > gb[3])
				continue;
			bool same = true;
			for (int i = 0; i < m && same; i++)
				same = fabsf(c->nx * cam[3 * i] + c->ny * cam[3 * i + 1] + c->nz * cam[3 * i + 2] - c->nd) < 0.012f;
			if (same) {
				grp = c->grp;
				break;
			}
		}
	}
	e->bb[0] = bx0, e->bb[1] = by0, e->bb[2] = bx1, e->bb[3] = by1;
	e->grp = grp;
	if (grp == dq_n) {
		dq_gz[grp] = zmax;
		dq_gb[grp][0] = bx0, dq_gb[grp][1] = by0, dq_gb[grp][2] = bx1, dq_gb[grp][3] = by1;
	} else {
		dq_gz[grp] = fmaxf(dq_gz[grp], zmax);
		dq_gb[grp][0] = fminf(dq_gb[grp][0], bx0), dq_gb[grp][1] = fminf(dq_gb[grp][1], by0);
		dq_gb[grp][2] = fmaxf(dq_gb[grp][2], bx1), dq_gb[grp][3] = fmaxf(dq_gb[grp][3], by1);
	}
	dq_n++;
}

static int dq_cmp(const void *pa, const void *pb)
{
	const int a = *(const int *)pa, b = *(const int *)pb;
	const int ga = dq_pool[a].grp, gb = dq_pool[b].grp;
	if (dq_gz[ga] != dq_gz[gb])
		return dq_gz[ga] > dq_gz[gb] ? -1 : 1;
	if (ga != gb)
		return ga < gb ? -1 : 1;
	return a < b ? -1 : 1;
}

// 1: todos os vértices de p do lado da câmera do plano de q; -1: todos atrás; 0: misto, no plano ou plano inválido.
static int dq_side(const DQ *q, const DQ *p)
{
	if (q->nx == 0 && q->ny == 0 && q->nz == 0)
		return 0;
	int pos = 0, neg = 0;
	for (int i = 0; i < p->m; i++) {
		const float d = q->nx * p->cam[3 * i] + q->ny * p->cam[3 * i + 1] + q->nz * p->cam[3 * i + 2] - q->nd;
		pos += d > 0.002f;
		neg += d < -0.002f;
	}
	return neg == 0 && pos > 0 ? 1 : pos == 0 && neg > 0 ? -1 : 0;
}

// -1: p deve sair ANTES de q; 1: p deve sair DEPOIS de q; 0: tanto faz (não se sobrepõem na tela ou não dá para decidir).
static int dq_rel(const DQ *p, const DQ *q)
{
	if (p->bb[2] < q->bb[0] || p->bb[0] > q->bb[2] || p->bb[3] < q->bb[1] || p->bb[1] > q->bb[3])
		return 0;
	const int a = dq_side(q, p), b = dq_side(p, q); // p em relação a q; q em relação a p
	const bool before = a < 0 || b > 0, after = a > 0 || b < 0; // p atrás de q / q na frente de p
	return before && !after ? -1 : after && !before ? 1 : 0;
}

static void dq_begin(void)
{
	dq_n = 0;
	dq_on = true;
}

static void dq_flush(void)
{
	dq_on = false;
	for (int i = 0; i < dq_n; i++)
		dq_ord[i] = i;
	qsort(dq_ord, (size_t)dq_n, sizeof dq_ord[0], dq_cmp);
	// Refino: o ponto mais distante erra em camadas empilhadas (lençol menor sob edredom maior). Cada polígono sobe na fila
	// até antes dos que ele cobre de fato (teste de plano), sem passar por quem precisa sair antes dele nem por quem é do seu grupo.
	for (int i = 1; i < dq_n; i++) {
		const int pi = dq_ord[i];
		int t = i;
		for (int j = i - 1; j >= 0 && i - j <= DQ_WIN; j--) {
			const DQ *q = &dq_pool[dq_ord[j]];
			if (q->grp == dq_pool[pi].grp)
				break;
			const int r = dq_rel(&dq_pool[pi], q);
			if (r > 0)
				break;
			if (r < 0)
				t = j;
		}
		if (t < i) {
			memmove(&dq_ord[t + 1], &dq_ord[t], sizeof dq_ord[0] * (size_t)(i - t));
			dq_ord[t] = pi;
		}
	}
	for (int i = 0; i < dq_n; i++)
		dq_out(&dq_pool[dq_ord[i]]);
	dq_n = 0;
}

// Corta no plano próximo, projeta, esfuma com a distância e manda para a GPU em leque de triângulos.
static void emit(const PV *in, int n)
{
	PV o[MAX_POLY];
	int m = 0;
	for (int i = 0; i < n; i++) {
		const PV *a = &in[i];
		const PV *b = &in[(i + 1) % n];
		const bool ia = a->z >= NEAR_Z, ib = b->z >= NEAR_Z;
		if (ia)
			o[m++] = *a;
		if (ia != ib) {
			const float t = (NEAR_Z - a->z) / (b->z - a->z);
			PV q;
			q.x = a->x + (b->x - a->x) * t;
			q.y = a->y + (b->y - a->y) * t;
			q.z = NEAR_Z;
			for (int k = 0; k < 4; k++)
				q.c[k] = a->c[k] + (b->c[k] - a->c[k]) * t;
			o[m++] = q;
		}
	}
	if (m < 3)
		return;
	float xy[MAX_POLY * 2];
	float col[MAX_POLY * 4];
	float cam[MAX_POLY * 3];
	float minx = 1e9f, maxx = -1e9f, miny = 1e9f, maxy = -1e9f;
	for (int i = 0; i < m; i++) {
		const float inv = rm.focal / o[i].z;
		cam[3 * i] = o[i].x, cam[3 * i + 1] = o[i].y, cam[3 * i + 2] = o[i].z;
		xy[2 * i] = rm.w * 0.5f + o[i].x * inv;
		xy[2 * i + 1] = rm.h * 0.5f - o[i].y * inv;
		minx = fminf(minx, xy[2 * i]);
		maxx = fmaxf(maxx, xy[2 * i]);
		miny = fminf(miny, xy[2 * i + 1]);
		maxy = fmaxf(maxy, xy[2 * i + 1]);
		const float f = clampf(1.14f - 0.12f * o[i].z, 0.45f, 1.0f);
		for (int k = 0; k < 3; k++) {
			static const float fog[3] = { 0.045f, 0.032f, 0.024f };
			col[4 * i + k] = clampf(o[i].c[k] * f + fog[k] * (1 - f), 0.0f, 1.0f);
		}
		col[4 * i + 3] = clampf(o[i].c[3], 0.0f, 1.0f);
	}
	if (maxx < 0 || minx > rm.w || maxy < 0 || miny > rm.h)
		return;
	float area = 0;
	for (int i = 0; i < m; i++) {
		const int j = (i + 1) % m;
		area += xy[2 * i] * xy[2 * j + 1] - xy[2 * j] * xy[2 * i + 1];
	}
	if (fabsf(area) < 0.4f)
		return;
	if (area < 0) { // mesma orientação dos retângulos da UI
		for (int i = 0, j = m - 1; i < j; i++, j--) {
			const float tx = xy[2 * i], ty = xy[2 * i + 1];
			xy[2 * i] = xy[2 * j];
			xy[2 * i + 1] = xy[2 * j + 1];
			xy[2 * j] = tx;
			xy[2 * j + 1] = ty;
			for (int k = 0; k < 4; k++) {
				const float tc = col[4 * i + k];
				col[4 * i + k] = col[4 * j + k];
				col[4 * j + k] = tc;
			}
		}
	}
	if (dq_on)
		dq_push(NULL, m, cam, xy, col, NULL, NULL);
	else
		ui_fan(xy, col, m); // cores em float direto para os vértices, sem empacotar e desempacotar
}

static void poly(const V3 *p, int n, uint32_t color, float lit)
{
	float c[4];
	unpack(color, c);
	PV v[MAX_POLY];
	for (int i = 0; i < n && i < MAX_POLY - 1; i++)
		v[i] = to_cam(p[i], c, lit);
	emit(v, n < MAX_POLY - 1 ? n : MAX_POLY - 1);
}

static void quad(V3 a, V3 b, V3 c, V3 d, uint32_t color, float lit)
{
	const V3 p[4] = { a, b, c, d };
	poly(p, 4, color, lit);
}

// Paralelogramo a,b,c,d (a->b = u, a->d = v) em n x m células; cor `top` em v=0 e `bot` em v=1.
static void surf(V3 a, V3 b, V3 c, V3 d, uint32_t top, uint32_t bot, int n, int m, float lit)
{
	(void)c;
	float ct[4], cb[4];
	unpack(top, ct);
	unpack(bot, cb);
	for (int j = 0; j < m; j++) {
		for (int i = 0; i < n; i++) {
			PV v[4];
			for (int k = 0; k < 4; k++) {
				const float s = (float)(i + (k == 1 || k == 2)) / (float)n;
				const float t = (float)(j + (k >= 2)) / (float)m;
				const V3 p = { a.x + (b.x - a.x) * s + (d.x - a.x) * t, a.y + (b.y - a.y) * s + (d.y - a.y) * t,
					a.z + (b.z - a.z) * s + (d.z - a.z) * t };
				float col[4];
				for (int q = 0; q < 4; q++)
					col[q] = ct[q] + (cb[q] - ct[q]) * t;
				v[k] = to_cam(p, col, lit);
			}
			emit(v, 4);
		}
	}
}

static void disc(V3 c, V3 e1, V3 e2, uint32_t color, float lit)
{
	V3 p[20];
	for (int i = 0; i < 20; i++) {
		const float t = (float)i * (2.0f * PI_F / 20.0f);
		const float co = cosf(t), si = sinf(t);
		p[i] = (V3){ c.x + e1.x * co + e2.x * si, c.y + e1.y * co + e2.y * si, c.z + e1.z * co + e2.z * si };
	}
	poly(p, 20, color, lit);
}

// ---------------------------------------------------------------------------------------------------------------
// A cena

static V3 wp(V3 o, V3 u, float s, float h) { return (V3){ o.x + u.x * s, h, o.z + u.z * s }; }

// Faixa de parede entre s0..s1 (ao longo da parede) e h0..h1 (altura).
static void band(V3 o, V3 u, float s0, float s1, float h0, float h1, uint32_t top, uint32_t bot, int n, int m)
{
	surf(wp(o, u, s0, h1), wp(o, u, s1, h1), wp(o, u, s1, h0), wp(o, u, s0, h0), top, bot, n, m, 1.0f);
}

static void eband(V3 o, V3 u, float s0, float s1, float h0, float h1, uint32_t top, uint32_t bot)
{
	surf(wp(o, u, s0, h1), wp(o, u, s1, h1), wp(o, u, s1, h0), wp(o, u, s0, h0), top, bot, 1, 1, -1.0f);
}

static bool deco_paper(V3 o, V3 u, float len);
static void draw_wall(V3 o, V3 u, float len)
{
	// Lambri preto lustroso com painéis.
	const int panels = len < 0.55f ? 1 : (int)(len / 0.55f);
	const float pw = len / (float)panels;
	for (int i = 0; i < panels; i++) {
		const float s0 = (float)i * pw;
		band(o, u, s0, s0 + pw, 0.15f, 0.95f, 0xFF1A1B1F, 0xFF0C0C0E, 2, 2);
		band(o, u, s0 + 0.07f, s0 + pw - 0.07f, 0.24f, 0.86f, 0xFF2A2C32, 0xFF15161A, 2, 2);
		band(o, u, s0 + 0.07f, s0 + pw - 0.07f, 0.83f, 0.86f, 0xFF4A4D56, 0xFF33353B, 2, 1);
		band(o, u, s0, s0 + 0.014f, 0.15f, 0.95f, 0xFF050506, 0xFF050506, 1, 1);
	}
	// Corrimão cromado e faixa verde Xbox.
	band(o, u, 0, len, 0.95f, 1.03f, 0xFFA9ADB6, 0xFF4E5058, 4, 1);
	eband(o, u, 0, len, 1.03f, 1.045f, 0xFF7BE02A, 0xFF5CB818);
	// Parede de cima: grafite com listras finas.
	const int stripes = deco_paper(o, u, len) ? 0 : (int)(len / 0.2f);
	const float sw = len / (float)(stripes ? stripes : 1);
	for (int i = 0; i < stripes; i++) {
		const float s0 = (float)i * sw;
		band(o, u, s0, s0 + sw, 1.045f, RH - 0.14f, (i & 1) ? 0xFF2C2E34 : 0xFF23252A, (i & 1) ? 0xFF1E2024 : 0xFF181A1D, 1, 3);
		band(o, u, s0, s0 + 0.008f, 1.045f, RH - 0.14f, 0xFF0F1012, 0xFF0F1012, 1, 1);
	}
	// Sanca preta com LED verde e brilho na parede.
	band(o, u, 0, len, RH - 0.1f, RH, 0xFF161719, 0xFF0A0A0B, 2, 1);
	eband(o, u, 0, len, RH - 0.13f, RH - 0.1f, 0xFF9CFF48, 0xFF6ACB1B);
	eband(o, u, 0, len, RH - 0.55f, RH - 0.13f, 0x3C6ACB1B, 0x006ACB1B);
	// Rodapé com LED verde.
	band(o, u, 0, len, 0.0f, 0.13f, 0xFF0E0E10, 0xFF050506, 4, 1);
	eband(o, u, 0, len, 0.13f, 0.15f, 0xFF7BE02A, 0xFF4FA812);
	eband(o, u, 0, len, 0.15f, 0.33f, 0x006ACB1B, 0x286ACB1B);
}

static void draw_floor(void)
{
	surf((V3){ -RX, 0, RZ }, (V3){ RX, 0, RZ }, (V3){ RX, 0, -RZ }, (V3){ -RX, 0, -RZ }, 0xFF050404, 0xFF050404, 6, 5, 1.0f);
	const int rows = 24;
	const float pw = 2.0f * RZ / (float)rows;
	for (int k = 0; k < rows; k++) {
		const float z0 = -RZ + (float)k * pw + 0.006f, z1 = z0 + pw - 0.012f;
		const float sx = -RX + 0.7f + hash01((uint32_t)k + 100u) * (2.0f * RX - 1.4f);
		for (int seg = 0; seg < 2; seg++) {
			const float x0 = seg ? sx + 0.005f : -RX, x1 = seg ? RX : sx - 0.005f;
			const float t = hash01((uint32_t)k * 2u + (uint32_t)seg);
			float ca[4], cb[4], c[4];
			unpack(0xFF2A2420, ca);
			unpack(0xFF4A3E36, cb);
			for (int q = 0; q < 4; q++)
				c[q] = ca[q] + (cb[q] - ca[q]) * t;
			const uint32_t base = pack(c);
			c[0] *= 0.86f;
			c[1] *= 0.86f;
			c[2] *= 0.86f;
			const int n = (int)((x1 - x0) / 0.9f) + 1;
			surf((V3){ x0, 0.001f, z1 }, (V3){ x1, 0.001f, z1 }, (V3){ x1, 0.001f, z0 }, (V3){ x0, 0.001f, z0 }, base, pack(c), n, 1, 1.0f);
		}
	}
	// Manchas de luz da janela no piso (4 vidraças).
	const float wx0 = -0.1f, wx1 = 1.3f, wy0 = 1.0f, wy1 = 2.1f, xm = 0.6f, ym = 1.55f, g = 0.025f;
	const float xs[4] = { wx0, xm - g, xm + g, wx1 }, ys[4] = { wy0, ym - g, ym + g, wy1 };
	for (int j = 0; j < 2; j++) {
		for (int i = 0; i < 2; i++) {
			V3 p[4];
			const float px[4] = { xs[2 * i], xs[2 * i + 1], xs[2 * i + 1], xs[2 * i] };
			const float py[4] = { ys[2 * j + 1], ys[2 * j + 1], ys[2 * j], ys[2 * j] };
			for (int k = 0; k < 4; k++)
				p[k] = (V3){ px[k] - 0.35f * py[k], 0.004f, RZ - 0.55f * py[k] };
			poly(p, 4, 0x5090BCFF, -1.0f);
		}
	}
}

static void draw_ceiling(void)
{
	surf((V3){ -RX, RH, -RZ }, (V3){ RX, RH, -RZ }, (V3){ RX, RH, RZ }, (V3){ -RX, RH, RZ }, 0xFF202226, 0xFF202226, 8, 6, 1.0f);
	disc((V3){ 0, RH - 0.004f, 0 }, (V3){ 1.3f, 0, 0 }, (V3){ 0, 0, 1.3f }, 0x206ACB1B, -1.0f);
	disc((V3){ 0, RH - 0.006f, 0 }, (V3){ 0.7f, 0, 0 }, (V3){ 0, 0, 0.7f }, 0x286ACB1B, -1.0f);
	disc((V3){ 0, RH - 0.01f, 0 }, (V3){ 0.34f, 0, 0 }, (V3){ 0, 0, 0.34f }, 0xFF7BE02A, -1.0f);
	disc((V3){ 0, RH - 0.02f, 0 }, (V3){ 0.27f, 0, 0 }, (V3){ 0, 0, 0.27f }, 0xFF0B0B0C, 1.0f);
	disc((V3){ 0, RH - 0.03f, 0 }, (V3){ 0.13f, 0, 0 }, (V3){ 0, 0, 0.13f }, 0xFFC8FF8A, -1.0f);
}

static V3 nw(float x, float y, float layer) { return (V3){ x, y, RZ - 0.004f * layer }; }

static void draw_window(void)
{
	const float x0 = -0.1f, x1 = 1.3f, y0 = 1.0f, y1 = 2.1f, xm = 0.6f, ym = 1.55f;
	quad(nw(x0 - 0.09f, y1 + 0.09f, 1), nw(x1 + 0.09f, y1 + 0.09f, 1), nw(x1 + 0.09f, y0 - 0.09f, 1), nw(x0 - 0.09f, y0 - 0.09f, 1), 0xFF0C0C0E, 1.0f);
	// Noite: céu escuro, lua, estrelas e a cidade com janelinhas acesas.
	surf(nw(x0, y1, 2), nw(x1, y1, 2), nw(x1, y0, 2), nw(x0, y0, 2), night ? 0xFF050918 : 0xFF4A9AE8, night ? 0xFF22386A : 0xFFBFE6FF, 2, 6, -1.0f);
	disc(nw(1.0f, 1.82f, 3), (V3){ 0.2f, 0, 0 }, (V3){ 0, 0.2f, 0 }, night ? 0x30B8D0FF : 0x50FFE070, -1.0f); // lua ou sol
	disc(nw(1.0f, 1.82f, 3), (V3){ 0.085f, 0, 0 }, (V3){ 0, 0.085f, 0 }, night ? 0xFFF2F5FF : 0xFFFFE040, -1.0f);
	for (int i = 0; night && i < 14; i++) {
		const float sx = x0 + 0.06f + hash01((uint32_t)i + 7u) * (x1 - x0 - 0.12f), sy = 1.55f + hash01((uint32_t)i + 40u) * 0.5f;
		disc(nw(sx, sy, 3), (V3){ 0.008f, 0, 0 }, (V3){ 0, 0.008f, 0 }, 0xFFE6ECFF, -1.0f);
	}
	static const float bx[6] = { -0.05f, 0.15f, 0.34f, 0.7f, 0.93f, 1.12f };
	static const float bw[6] = { 0.17f, 0.17f, 0.3f, 0.2f, 0.17f, 0.18f };
	static const float bh[6] = { 0.2f, 0.34f, 0.18f, 0.4f, 0.24f, 0.3f };
	for (int i = 0; i < 6; i++) {
		quad(nw(bx[i], y0 + bh[i], 4), nw(bx[i] + bw[i], y0 + bh[i], 4), nw(bx[i] + bw[i], y0, 4), nw(bx[i], y0, 4), night ? 0xFF070B16 : 0xFF6A7488, -1.0f);
		for (int k = 0; k < 7; k++) {
			const float wx = bx[i] + 0.03f + hash01((uint32_t)(i * 9 + k)) * (bw[i] - 0.07f), wy = y0 + 0.04f + hash01((uint32_t)(i * 13 + k + 50)) * (bh[i] - 0.08f);
			if (night && hash01((uint32_t)(i * 31 + k + 90)) > 0.45f)
				quad(nw(wx, wy + 0.016f, 5), nw(wx + 0.016f, wy + 0.016f, 5), nw(wx + 0.016f, wy, 5), nw(wx, wy, 5), 0xFFFFD36A, -1.0f);
		}
	}
	const uint32_t wood = 0xFF1B1B20;
	quad(nw(xm - 0.022f, y1, 6), nw(xm + 0.022f, y1, 6), nw(xm + 0.022f, y0, 6), nw(xm - 0.022f, y0, 6), wood, 1.0f);
	quad(nw(x0, ym + 0.022f, 6), nw(x1, ym + 0.022f, 6), nw(x1, ym - 0.022f, 6), nw(x0, ym - 0.022f, 6), wood, 1.0f);
	quad(nw(x0, y1, 6), nw(x1, y1, 6), nw(x1, y1 - 0.05f, 6), nw(x0, y1 - 0.05f, 6), wood, 1.0f);
	quad(nw(x0, y0 + 0.05f, 6), nw(x1, y0 + 0.05f, 6), nw(x1, y0, 6), nw(x0, y0, 6), wood, 1.0f);
	quad(nw(x0, y1, 6), nw(x0 + 0.05f, y1, 6), nw(x0 + 0.05f, y0, 6), nw(x0, y0, 6), wood, 1.0f);
	quad(nw(x1 - 0.05f, y1, 6), nw(x1, y1, 6), nw(x1, y0, 6), nw(x1 - 0.05f, y0, 6), wood, 1.0f);
	const float sy = y0 - 0.09f;
	quad((V3){ x0 - 0.14f, sy, RZ }, (V3){ x1 + 0.14f, sy, RZ }, (V3){ x1 + 0.14f, sy, RZ - 0.14f }, (V3){ x0 - 0.14f, sy, RZ - 0.14f }, 0xFF3A3C44, 1.0f);
	quad((V3){ x0 - 0.14f, sy, RZ - 0.14f }, (V3){ x1 + 0.14f, sy, RZ - 0.14f }, (V3){ x1 + 0.14f, sy - 0.04f, RZ - 0.14f }, (V3){ x0 - 0.14f, sy - 0.04f, RZ - 0.14f }, 0xFF121316, 1.0f);
	// Varão cromado e cortinas pretas de pregas com barra verde.
	quad(nw(-0.62f, 2.27f, 7), nw(1.82f, 2.27f, 7), nw(1.82f, 2.235f, 7), nw(-0.62f, 2.235f, 7), 0xFFB8BCC6, 1.0f);
	for (int side = 0; side < 2; side++) {
		const float cx = side ? 1.25f : -0.58f;
		for (int i = 0; i < 8; i++) {
			const float s0 = cx + (float)i * 0.07f;
			surf(nw(s0, 2.22f, 8), nw(s0 + 0.07f, 2.22f, 8), nw(s0 + 0.07f, 0.62f, 8), nw(s0, 0.62f, 8), (i & 1) ? 0xFF34363E : 0xFF24262C, (i & 1) ? 0xFF16171B : 0xFF0E0F12, 1, 4, 1.0f);
		}
		quad(nw(cx, 0.66f, 9), nw(cx + 0.56f, 0.66f, 9), nw(cx + 0.56f, 0.62f, 9), nw(cx, 0.62f, 9), 0xFF6ACB1B, -1.0f);
	}
	if (raining) // pingos escorrendo no vidro
		for (uint32_t k = 0; k < 40; k++) {
			const float x = x0 + 0.02f + hash01(k + 300u) * (x1 - x0 - 0.05f);
			const float fall = (float)((rm.frame * 3u + (uint32_t)(hash01(k + 340u) * 200.0f)) % 200u) / 200.0f;
			const float y = y1 - 0.12f - fall * (y1 - y0 - 0.14f);
			quad(nw(x, y + 0.09f, 7), nw(x + 0.006f, y + 0.09f, 7), nw(x + 0.001f, y, 7), nw(x - 0.005f, y, 7), 0x90C8E0FF, -1.0f);
		}
	if (flash_t > 0)
		quad(nw(x0, y1, 8), nw(x1, y1, 8), nw(x1, y0, 8), nw(x0, y0, 8), 0xB0E8F0FF, -1.0f);
}


// Pôsteres e o letreiro de néon (arte própria: raio, caveira, alvo, X verde, equalizador).
static void wdisc(V3 o, V3 u, float s, float h, float r, uint32_t col, float lit)
{
	disc(wp(o, u, s, h), (V3){ 0, r, 0 }, (V3){ u.x * r, 0, u.z * r }, col, lit);
}

static void wpoly(V3 o, V3 u, float s0, float h0, float w, float h, const float (*pt)[2], int n, uint32_t col, float lit)
{
	V3 p[8];
	for (int i = 0; i < n && i < 8; i++)
		p[i] = wp(o, u, s0 + pt[i][0] * w, h0 + pt[i][1] * h);
	poly(p, n, col, lit);
}

static void poster(V3 o, V3 u, float s0, float h0, float w, float h, int kind)
{
	if (poster_set == POSTER_SETS - 1)
		return;
	kind = (kind + poster_set) % 5;
	const float m = fminf(w, h);
	band(o, u, s0 - 0.03f, s0 + w + 0.03f, h0 - 0.03f, h0 + h + 0.03f, 0xFFD8D4C8, 0xFFBDB9AD, 1, 1);
	static const uint32_t bgt[5] = { 0xFFA2141C, 0xFF16161A, 0xFF1D2C40, 0xFF050506, 0xFF08090B };
	static const uint32_t bgb[5] = { 0xFF560A10, 0xFF26262C, 0xFF0C1420, 0xFF0E1A06, 0xFF111418 };
	band(o, u, s0, s0 + w, h0, h0 + h, bgt[kind], bgb[kind], 1, 3);
	const float cs = s0 + w * 0.5f, ch = h0 + h * 0.52f;
	if (kind == 0) {
		static const float bolt[7][2] = { { 0.58f, 0.94f }, { 0.22f, 0.48f }, { 0.46f, 0.48f }, { 0.34f, 0.06f }, { 0.8f, 0.58f }, { 0.54f, 0.58f }, { 0.72f, 0.94f } };
		wpoly(o, u, s0, h0, w, h, bolt, 7, 0xFFFFD21E, 1.3f);
	} else if (kind == 1) {
		wdisc(o, u, cs, ch + m * 0.08f, m * 0.3f, 0xFFEDEDE6, 1.2f);
		band(o, u, cs - m * 0.17f, cs + m * 0.17f, ch - m * 0.32f, ch - m * 0.08f, 0xFFEDEDE6, 0xFFD8D8D0, 1, 1);
		wdisc(o, u, cs - m * 0.12f, ch + m * 0.08f, m * 0.085f, 0xFF0A0A0A, 1.0f);
		wdisc(o, u, cs + m * 0.12f, ch + m * 0.08f, m * 0.085f, 0xFF0A0A0A, 1.0f);
		for (int i = 0; i < 4; i++)
			band(o, u, cs - m * 0.12f + (float)i * m * 0.08f, cs - m * 0.12f + (float)i * m * 0.08f + m * 0.012f, ch - m * 0.32f, ch - m * 0.16f, 0xFF3A3A3A, 0xFF3A3A3A, 1, 1);
		band(o, u, s0, s0 + w, h0 + h * 0.06f, h0 + h * 0.16f, 0xFFC4202A, 0xFF8C141C, 1, 1);
	} else if (kind == 2) {
		static const float rad[5] = { 0.4f, 0.32f, 0.24f, 0.16f, 0.07f };
		static const uint32_t col[5] = { 0xFFD02830, 0xFFF0F0EA, 0xFFD02830, 0xFFF0F0EA, 0xFF101012 };
		for (int i = 0; i < 5; i++)
			wdisc(o, u, cs, ch, m * rad[i], col[i], 1.2f);
	} else if (kind == 3) {
		wdisc(o, u, cs, ch, m * 0.44f, 0x286ACB1B, -1.0f);
		wdisc(o, u, cs, ch, m * 0.36f, 0xFF6ACB1B, -1.0f);
		static const float x1[4][2] = { { 0.31f, 0.78f }, { 0.4f, 0.78f }, { 0.69f, 0.28f }, { 0.6f, 0.28f } };
		static const float x2[4][2] = { { 0.6f, 0.78f }, { 0.69f, 0.78f }, { 0.4f, 0.28f }, { 0.31f, 0.28f } };
		wpoly(o, u, s0, h0, w, h, x1, 4, 0xFFFFFFFF, -1.0f);
		wpoly(o, u, s0, h0, w, h, x2, 4, 0xFFFFFFFF, -1.0f);
	} else {
		for (int i = 0; i < 7; i++) {
			const float bh = 0.25f + 0.65f * hash01((uint32_t)i + 300u);
			eband(o, u, s0 + w * (0.08f + 0.125f * (float)i), s0 + w * (0.08f + 0.125f * (float)i + 0.09f), h0 + h * 0.06f, h0 + h * (0.06f + bh * 0.85f), 0xFF9CFF48, 0xFF4FA812);
		}
	}
}

static void draw_decor(void)
{
	const V3 ox = { 1, 0, 0 };
	const V3 oz = { 0, 0, 1 };
	const V3 n0 = { -RX, 0, RZ }, s0 = { -RX, 0, -RZ }, w0 = { -RX, 0, -RZ }, e0 = { RX, 0, -RZ };
	poster(n0, ox, 0.3f, 1.25f, 0.8f, 1.0f, 1);
	// Letreiro de néon na parede sul.
	wdisc(s0, ox, 2.2f, 1.8f, 0.95f, 0x146ACB1B, -1.0f);
	wdisc(s0, ox, 2.2f, 1.8f, 0.64f, 0x266ACB1B, -1.0f);
	wdisc(s0, ox, 2.2f, 1.8f, 0.55f, 0xFF7BE02A, -1.0f);
	wdisc(s0, ox, 2.2f, 1.8f, 0.5f, 0xFF050606, 1.0f);
	static const float nx1[4][2] = { { 0.0f, 0.0f }, { 0.12f, 0.0f }, { 1.0f, 1.0f }, { 0.88f, 1.0f } };
	static const float nx2[4][2] = { { 0.88f, 0.0f }, { 1.0f, 0.0f }, { 0.12f, 1.0f }, { 0.0f, 1.0f } };
	wpoly(s0, ox, 1.95f, 1.55f, 0.5f, 0.5f, nx1, 4, 0xFFE8FFD0, -1.0f);
	wpoly(s0, ox, 1.95f, 1.55f, 0.5f, 0.5f, nx2, 4, 0xFFE8FFD0, -1.0f);
	poster(s0, ox, 3.4f, 1.2f, 0.7f, 0.95f, 0);
	poster(w0, oz, 0.2f, 1.2f, 0.6f, 0.9f, 0);
	poster(w0, oz, 2.25f, 1.2f, 0.6f, 0.9f, 2);
	poster(w0, oz, 3.0f, 1.2f, 0.45f, 0.9f, 4);
	poster(e0, oz, 0.45f, 1.2f, 0.75f, 0.95f, 1);
	poster(e0, oz, 1.5f, 1.2f, 0.75f, 0.95f, 3);
	poster(e0, oz, 2.55f, 1.2f, 0.75f, 0.95f, 0);
}

// ---------------------------------------------------------------------------------------------------------------
// Móveis (blockout): caixas pintadas. Cada móvel é desenhado inteiro; os móveis são ordenados do mais longe ao mais perto.

static uint32_t rainbow(float t)
{
	return 0xFF000000u | (uint32_t)((0.5f + 0.5f * sinf(t)) * 255.0f) << 16 | (uint32_t)((0.5f + 0.5f * sinf(t + 2.09f)) * 255.0f) << 8
		| (uint32_t)((0.5f + 0.5f * sinf(t + 4.19f)) * 255.0f);
}

static uint32_t shade(uint32_t c, float f)
{
	float v[4];
	unpack(c, v);
	v[0] *= f;
	v[1] *= f;
	v[2] *= f;
	return pack(v);
}

// Caixa sem fundo; só as faces voltadas para a câmera.
static void box(float x0, float y0, float z0, float x1, float y1, float z1, uint32_t c, int div)
{
	const uint32_t hi = shade(c, 1.05f), lo = shade(c, 0.6f);
	if (rm.ey > y1)
		surf((V3){ x0, y1, z1 }, (V3){ x1, y1, z1 }, (V3){ x1, y1, z0 }, (V3){ x0, y1, z0 }, shade(c, 1.3f), shade(c, 1.1f), div, div, 1.0f);
	if (rm.ez < z0)
		surf((V3){ x0, y1, z0 }, (V3){ x1, y1, z0 }, (V3){ x1, y0, z0 }, (V3){ x0, y0, z0 }, hi, lo, div, div, 1.0f);
	if (rm.ez > z1)
		surf((V3){ x1, y1, z1 }, (V3){ x0, y1, z1 }, (V3){ x0, y0, z1 }, (V3){ x1, y0, z1 }, shade(c, 1.0f), shade(c, 0.58f), div, div, 1.0f);
	if (rm.ex < x0)
		surf((V3){ x0, y1, z0 }, (V3){ x0, y1, z1 }, (V3){ x0, y0, z1 }, (V3){ x0, y0, z0 }, shade(c, 0.85f), shade(c, 0.5f), div, div, 1.0f);
	if (rm.ex > x1)
		surf((V3){ x1, y1, z1 }, (V3){ x1, y1, z0 }, (V3){ x1, y0, z0 }, (V3){ x1, y0, z1 }, shade(c, 0.85f), shade(c, 0.5f), div, div, 1.0f);
}

// Detalhes colados numa face (out < 0: a face olha para -z / -x). Só aparecem se a câmera estiver do lado de fora.
static void qz(float x0, float x1, float y0, float y1, float z, int out, uint32_t col, float lit)
{
	if (out < 0 ? rm.ez >= z : rm.ez <= z)
		return;
	quad((V3){ x0, y1, z }, (V3){ x1, y1, z }, (V3){ x1, y0, z }, (V3){ x0, y0, z }, col, lit);
}

static void qx(float z0, float z1, float y0, float y1, float x, int out, uint32_t col, float lit)
{
	if (out < 0 ? rm.ex >= x : rm.ex <= x)
		return;
	quad((V3){ x, y1, z0 }, (V3){ x, y1, z1 }, (V3){ x, y0, z1 }, (V3){ x, y0, z0 }, col, lit);
}

static void dz(float x, float y, float z, float r, int out, uint32_t col, float lit)
{
	if (out < 0 ? rm.ez >= z : rm.ez <= z)
		return;
	disc((V3){ x, y, z }, (V3){ r, 0, 0 }, (V3){ 0, r, 0 }, col, lit);
}

static void draw_rug(void)
{
	disc((V3){ -0.1f, 0.003f, -0.2f }, (V3){ 1.2f, 0, 0 }, (V3){ 0, 0, 1.2f }, 0xFF6ACB1B, -1.0f);
	disc((V3){ -0.1f, 0.004f, -0.2f }, (V3){ 1.16f, 0, 0 }, (V3){ 0, 0, 1.16f }, 0xFF0A0A0C, 1.0f);
	disc((V3){ -0.1f, 0.005f, -0.2f }, (V3){ 0.9f, 0, 0 }, (V3){ 0, 0, 0.9f }, 0xFF16171B, 1.0f);
	disc((V3){ -0.1f, 0.006f, -0.2f }, (V3){ 0.5f, 0, 0 }, (V3){ 0, 0, 0.5f }, 0xFF0A0A0C, 1.0f);
}

// ---------------------------------------------------------------------------------------------------------------
// Primitivas novas para os móveis (Fase 3): extrusão de perfil arredondado, cilindros, prismas, fitas e arcos.

static V3 v3(float x, float y, float z) { return (V3){ x, y, z }; }

// Luz falsa por normal: de cima e da janela (norte, +z).
static float nlight(float ny, float nz) { return clampf(0.80f + 0.30f * ny + 0.15f * nz, 0.55f, 1.2f); }

// Retângulo com cantos arredondados, no sentido anti-horário em (u, y). Devolve o número de pontos (4 * (steps + 1)).
static int rrect(float (*o)[2], float u0, float u1, float y0, float y1, float r, int steps)
{
	int n = 0;
	const float cu[4] = { u1 - r, u1 - r, u0 + r, u0 + r };
	const float cy[4] = { y0 + r, y1 - r, y1 - r, y0 + r };
	for (int k = 0; k < 4; k++) {
		for (int i = 0; i <= steps; i++) {
			const float a = ((float)k - 1.0f) * (PI_F * 0.5f) + (float)i * (PI_F * 0.5f) / (float)steps;
			o[n][0] = cu[k] + cosf(a) * r;
			o[n][1] = cy[k] + sinf(a) * r;
			n++;
		}
	}
	return n;
}

static float g_ext_lit = 1.0f; // brilho da extrusão (o Xbox branco estoura com a luz da janela)

static V3 axpt(int axis, float a, float u, float y) { return axis ? v3(u, y, a) : v3(a, y, u); }

// Extrusão de um perfil convexo (u, y) ao longo de um eixo (0: ao longo de X, u = z; 1: ao longo de Z, u = x).
// Só as faces voltadas para a câmera. Cada face leva a luz da sua normal.
static void ext(int axis, float a0, float a1, float (*pr)[2], int n, uint32_t c)
{
	const float cu = axis ? rm.ex : rm.ez, ca = axis ? rm.ez : rm.ex;
	for (int i = 0; i < n; i++) {
		const float *p = pr[i], *q = pr[(i + 1) % n];
		const float du = q[0] - p[0], dy = q[1] - p[1], len = sqrtf(du * du + dy * dy);
		if (len < 1e-6f)
			continue;
		const float nu = dy / len, ny = -du / len;
		if (nu * (cu - p[0]) + ny * (rm.ey - p[1]) <= 0)
			continue;
		const float nz = axis ? 0.0f : nu;
		quad(axpt(axis, a0, p[0], p[1]), axpt(axis, a1, p[0], p[1]), axpt(axis, a1, q[0], q[1]), axpt(axis, a0, q[0], q[1]),
			shade(c, nlight(ny, nz)), g_ext_lit);
	}
	for (int e = 0; e < 2; e++) {
		const float a = e ? a1 : a0;
		if (e ? ca <= a1 : ca >= a0)
			continue;
		V3 p[MAX_POLY];
		const int m = n < MAX_POLY - 1 ? n : MAX_POLY - 1;
		for (int i = 0; i < m; i++)
			p[i] = axpt(axis, a, pr[i][0], pr[i][1]);
		poly(p, m, shade(c, 0.78f), g_ext_lit);
	}
}

// Cilindro/cone vertical (r0 embaixo, r1 em cima). lit < 0: emissivo.
static void tube_y(float cx, float cz, float r0, float r1, float y0, float y1, uint32_t c, int seg, float lit)
{
	for (int i = 0; i < seg; i++) {
		const float a0 = (float)i * (2.0f * PI_F / (float)seg), a1 = (float)(i + 1) * (2.0f * PI_F / (float)seg);
		const float am = (a0 + a1) * 0.5f, nx = cosf(am), nz = sinf(am);
		const float rm_ = (r0 + r1) * 0.5f;
		if (nx * (rm.ex - (cx + nx * rm_)) + nz * (rm.ez - (cz + nz * rm_)) <= 0)
			continue;
		quad(v3(cx + cosf(a0) * r1, y1, cz + sinf(a0) * r1), v3(cx + cosf(a1) * r1, y1, cz + sinf(a1) * r1),
			v3(cx + cosf(a1) * r0, y0, cz + sinf(a1) * r0), v3(cx + cosf(a0) * r0, y0, cz + sinf(a0) * r0),
			lit < 0 ? c : shade(c, nlight(0.0f, nz)), lit);
	}
	if (rm.ey > y1)
		disc(v3(cx, y1, cz), v3(r1, 0, 0), v3(0, 0, r1), lit < 0 ? c : shade(c, 1.12f), lit);
}

// Prisma vertical de contorno convexo anti-horário em (x, z).
static void prism(float (*pt)[2], int n, float y0, float y1, uint32_t c)
{
	for (int i = 0; i < n; i++) {
		const float *p = pt[i], *q = pt[(i + 1) % n];
		const float dx = q[0] - p[0], dz = q[1] - p[1], len = sqrtf(dx * dx + dz * dz);
		if (len < 1e-6f)
			continue;
		const float nx = dz / len, nz = -dx / len;
		if (nx * (rm.ex - p[0]) + nz * (rm.ez - p[1]) <= 0)
			continue;
		quad(v3(p[0], y1, p[1]), v3(q[0], y1, q[1]), v3(q[0], y0, q[1]), v3(p[0], y0, p[1]), shade(c, nlight(0.0f, nz)), 1.0f);
	}
	if (rm.ey > y1) {
		V3 p[16];
		const int m = n < 16 ? n : 16;
		for (int i = 0; i < m; i++)
			p[i] = v3(pt[i][0], y1, pt[i][1]);
		poly(p, m, shade(c, 1.15f), 1.0f);
	}
}

// Fita que sempre olha para a câmera (hastes, cabos).
static void ribbon(V3 a, V3 b, float w, uint32_t col, float lit)
{
	const V3 d = { b.x - a.x, b.y - a.y, b.z - a.z };
	const V3 v = { (a.x + b.x) * 0.5f - rm.ex, (a.y + b.y) * 0.5f - rm.ey, (a.z + b.z) * 0.5f - rm.ez };
	V3 s = { d.y * v.z - d.z * v.y, d.z * v.x - d.x * v.z, d.x * v.y - d.y * v.x };
	const float l = sqrtf(s.x * s.x + s.y * s.y + s.z * s.z);
	if (l < 1e-6f)
		return;
	s = v3(s.x / l * w * 0.5f, s.y / l * w * 0.5f, s.z / l * w * 0.5f);
	quad(v3(a.x + s.x, a.y + s.y, a.z + s.z), v3(b.x + s.x, b.y + s.y, b.z + s.z), v3(b.x - s.x, b.y - s.y, b.z - s.z),
		v3(a.x - s.x, a.y - s.y, a.z - s.z), col, lit);
}

// Arco (faixa) num plano z = const voltado para -z (anéis de luz do Xbox).
static void arc_z(float cx, float cy, float z, float r0, float r1, float a0, float a1, uint32_t col)
{
	if (rm.ez >= z)
		return;
	const int k = 6;
	for (int i = 0; i < k; i++) {
		const float s0 = a0 + (a1 - a0) * (float)i / (float)k, s1 = a0 + (a1 - a0) * (float)(i + 1) / (float)k;
		quad(v3(cx + cosf(s0) * r1, cy + sinf(s0) * r1, z), v3(cx + cosf(s1) * r1, cy + sinf(s1) * r1, z),
			v3(cx + cosf(s1) * r0, cy + sinf(s1) * r0, z), v3(cx + cosf(s0) * r0, cy + sinf(s0) * r0, z), col, -1.0f);
	}
}

// Sombra de contato sobre uma superfície horizontal.
static void shadow_box(float x0, float x1, float z0, float z1, float y, uint32_t col)
{
	quad(v3(x0, y, z0), v3(x1, y, z0), v3(x1, y, z1), v3(x0, y, z1), col, -1.0f);
}

#define DESK_Y 0.77f

// ---------------------------------------------------------------------------------------------------------------
// Xbox 360 (modelo original de 2005, deitado, ~31 x 26 x 8,4 cm), de frente para o quarto, com o anel de luz verde.
// Branco marfim lustroso; troque XBOX_PRETO para 1 para a versão preta (Elite).

#define XBOX_PRETO 0
#define XB_X0 0.160f
#define XB_W 0.309f
#define XB_F 1.390f

#if XBOX_PRETO
#define XB_SHELL 0xFF1C1C1F
#define XB_TRAY 0xFF2A2A2E
#define XB_LIGHT 0xFF3A3A40
#define XB_DARK 0xFF0A0A0B
#define XB_PLATE 0xFF2E2E33
#else
#define XB_SHELL 0xFFCCC8BB
#define XB_TRAY 0xFFC4C1B5
#define XB_LIGHT 0xFFE4E1D6
#define XB_DARK 0xFF7A776D
#define XB_PLATE 0xFFB0ADA2
#endif

#define XB_FL 0.66f

static void obj_xbox(void)
{
	const float x0 = XB_X0, x1 = XB_X0 + XB_W, F = XB_F, Y = DESK_Y + 0.0008f;
	shadow_box(x0 - 0.014f, x1 + 0.014f, F - 0.008f, F + 0.272f, DESK_Y + 0.0004f, 0x38000000);
	shadow_box(x0 - 0.006f, x1 + 0.006f, F - 0.003f, F + 0.264f, DESK_Y + 0.0006f, 0x48000000);

	static const float rel[11][2] = { { 0.004f, 0.0f }, { 0.252f, 0.0f }, { 0.258f, 0.008f }, { 0.258f, 0.060f }, { 0.250f, 0.076f },
		{ 0.220f, 0.0835f }, { 0.130f, 0.0845f }, { 0.050f, 0.0835f }, { 0.014f, 0.074f }, { 0.0f, 0.060f }, { 0.0f, 0.010f } };
	float pr[11][2];
	for (int i = 0; i < 11; i++) {
		pr[i][0] = F + rel[i][0];
		pr[i][1] = Y + rel[i][1];
	}
	g_ext_lit = 0.62f;
	ext(0, x0, x1, pr, 11, XB_SHELL);
	g_ext_lit = 1.0f;

#define FQ(a, b, c, d, col, lit) qz(x0 + (a), x0 + (b), Y + (c), Y + (d), F - 0.0006f, -1, (col), (lit))
#define DZ(cx, cy, r, col, lit) dz(x0 + (cx), Y + (cy), F - 0.0009f, (r), -1, (col), (lit))
	// Borda de baixo (sombra), brilho da quina de cima e emenda do meio.
	FQ(0.0f, XB_W, 0.010f, 0.0135f, 0x40000000, -1.0f);
	FQ(0.002f, XB_W - 0.002f, 0.0578f, 0.0598f, XB_LIGHT, XB_FL);
	FQ(0.0f, XB_W, 0.0212f, 0.0218f, 0x1E000000, -1.0f);

	// Botão de ligar com o anel de luz de quatro quadrantes (aceso, verde).
	const float pcx = 0.040f, pcy = 0.036f;
	DZ(pcx, pcy, 0.037f, 0x1E7BE02A, -1.0f);
	DZ(pcx, pcy, 0.028f, 0x2E7BE02A, -1.0f);
	DZ(pcx, pcy, 0.0258f, XB_PLATE, XB_FL);
	DZ(pcx, pcy, 0.0246f, XB_TRAY, XB_FL);
	for (int q = 0; q < 4; q++) {
		const float a0 = ((float)q * 90.0f + 10.0f) * (PI_F / 180.0f), a1 = ((float)q * 90.0f + 80.0f) * (PI_F / 180.0f);
		arc_z(x0 + pcx, Y + pcy, F - 0.001f, 0.0182f, 0.0236f, a0, a1, 0xFF8CFF3A);
		arc_z(x0 + pcx, Y + pcy, F - 0.0011f, 0.0170f, 0.0248f, a0 - 0.05f, a1 + 0.05f, 0x707BE02A);
	}
	DZ(pcx, pcy, 0.0166f, XB_LIGHT, XB_FL * 1.08f);
	DZ(pcx, pcy + 0.004f, 0.0098f, 0x30FFFFFF, -1.0f);
	DZ(pcx, pcy - 0.003f, 0.0132f, 0x14000000, -1.0f);

	// Bandeja de disco: porta com fenda escura, lábio claro e sombra.
	FQ(0.080f, 0.220f, 0.0235f, 0.0535f, XB_PLATE, XB_FL);
	FQ(0.082f, 0.218f, 0.0250f, 0.0520f, XB_TRAY, XB_FL);
	FQ(0.082f, 0.218f, 0.0498f, 0.0520f, XB_LIGHT, XB_FL);
	FQ(0.090f, 0.210f, 0.0380f, 0.0404f, 0xFF121212, XB_FL);
	FQ(0.090f, 0.210f, 0.0360f, 0.0380f, 0x50000000, -1.0f);
	FQ(0.090f, 0.210f, 0.0404f, 0.0412f, XB_LIGHT, XB_FL);
	FQ(0.100f, 0.140f, 0.0270f, 0.0282f, XB_DARK, XB_FL); // marca do tampo da bandeja
	// Botão de ejetar e o símbolo.
	DZ(0.243f, 0.038f, 0.0132f, XB_PLATE, XB_FL);
	DZ(0.243f, 0.038f, 0.0116f, XB_LIGHT, XB_FL * 1.06f);
	FQ(0.2380f, 0.2480f, 0.0330f, 0.0338f, 0xFF2A2A2A, XB_FL);
	if (rm.ez < F - 0.001f) {
		const float tx = x0 + 0.243f, ty = Y + 0.0338f;
		const V3 tri[3] = { v3(tx - 0.0055f, ty + 0.0004f, F - 0.001f), v3(tx + 0.0055f, ty + 0.0004f, F - 0.001f), v3(tx, ty + 0.0070f, F - 0.001f) };
		poly(tri, 3, 0xFF2A2A2A, 1.0f);
	}
	// Baia do HD (direita, em cima) e a aba com USB e cartão de memória (embaixo).
	FQ(0.2570f, 0.3050f, 0.0405f, 0.0590f, XB_DARK, XB_FL);
	FQ(0.2590f, 0.3030f, 0.0420f, 0.0575f, XB_TRAY, XB_FL);
	FQ(0.2650f, 0.2970f, 0.0455f, 0.0470f, XB_DARK, XB_FL);
	FQ(0.2650f, 0.2800f, 0.0500f, 0.0545f, 0xFF3A3A3A, XB_FL);
	FQ(0.2560f, 0.3060f, 0.0100f, 0.0375f, XB_DARK, XB_FL);
	FQ(0.2580f, 0.3040f, 0.0115f, 0.0370f, XB_TRAY, XB_FL);
	FQ(0.2630f, 0.2750f, 0.0190f, 0.0250f, 0xFF161616, XB_FL);
	FQ(0.2880f, 0.3000f, 0.0190f, 0.0250f, 0xFF161616, XB_FL);
	FQ(0.2650f, 0.2980f, 0.0285f, 0.0312f, 0xFF161616, XB_FL);
	DZ(0.2815f, 0.0150f, 0.0034f, XB_DARK, XB_FL);
	DZ(0.0720f, 0.0140f, 0.0046f, 0xFF201414, XB_FL); // sensor de infravermelho
	DZ(0.0720f, 0.0140f, 0.0020f, 0xFF5A1010, XB_FL);
	// Luzinha verde da bandeja.
	DZ(0.2180f, 0.0160f, 0.0016f, 0xFF8CFF3A, -1.0f);

	// Grades laterais (fendas) dos dois lados.
	for (int side = 0; side < 2; side++) {
		const float sx = side ? x1 + 0.0006f : x0 - 0.0006f;
		for (int i = 0; i < 6; i++) {
			const float y = Y + 0.016f + (float)i * 0.0092f;
			const float za = F + 0.040f + (float)(5 - i) * 0.006f, zb = F + 0.225f - (float)i * 0.004f;
			qx(za, zb, y, y + 0.0042f, sx, side ? 1 : -1, 0xFF2A2A28, 1.0f);
			qx(za, zb, y - 0.0012f, y, sx, side ? 1 : -1, XB_LIGHT, 1.0f);
		}
	}
	// Em cima: logo da esfera Xbox e brilho da superfície lustrosa.
	const float ty = Y + 0.0848f, lx = x0 + 0.052f, lz = F + 0.150f;
	if (rm.ey > ty) {
		disc(v3(lx, ty, lz), v3(0.032f, 0, 0), v3(0, 0, 0.032f), 0xFF9EA2AA, 1.0f);
		disc(v3(lx, ty + 0.0002f, lz), v3(0.028f, 0, 0), v3(0, 0, 0.028f), 0xFFE9ECF2, 1.0f);
		disc(v3(lx, ty + 0.0003f, lz), v3(0.021f, 0, 0), v3(0, 0, 0.021f), 0xFF7CC82C, -1.0f);
		const V3 xa[4] = { v3(lx - 0.018f, ty + 0.0005f, lz - 0.014f), v3(lx - 0.014f, ty + 0.0005f, lz - 0.018f), v3(lx + 0.018f, ty + 0.0005f, lz + 0.014f),
			v3(lx + 0.014f, ty + 0.0005f, lz + 0.018f) };
		const V3 xb[4] = { v3(lx + 0.018f, ty + 0.0005f, lz - 0.014f), v3(lx + 0.014f, ty + 0.0005f, lz - 0.018f), v3(lx - 0.018f, ty + 0.0005f, lz + 0.014f),
			v3(lx - 0.014f, ty + 0.0005f, lz + 0.018f) };
		poly(xa, 4, 0xFFFFFFFF, -1.0f);
		poly(xb, 4, 0xFFFFFFFF, -1.0f);
		shadow_box(x0 + 0.014f, x1 - 0.014f, F + 0.070f, F + 0.082f, ty + 0.0004f, 0x30FFFFFF);
		shadow_box(x0 + 0.014f, x1 - 0.014f, F + 0.092f, F + 0.096f, ty + 0.0004f, 0x1CFFFFFF);
	}
#undef FQ
#undef DZ
}

// ---------------------------------------------------------------------------------------------------------------
// Controle sem fio (branco), deitado sobre a mesa, girado no tampo.

static float g_cx, g_cz, g_cc, g_cs;

static void cl(float lx, float lz, float *x, float *z)
{
	*x = g_cx + lx * g_cc + lz * g_cs;
	*z = g_cz - lx * g_cs + lz * g_cc;
}

static void lprism(const float (*pt)[2], int n, float y0, float y1, uint32_t c)
{
	float w[12][2];
	for (int i = 0; i < n && i < 12; i++)
		cl(pt[i][0], pt[i][1], &w[i][0], &w[i][1]);
	prism(w, n, y0, y1, c);
}

static void lpoly(const float (*pt)[2], int n, float y, uint32_t col, float lit)
{
	V3 p[12];
	for (int i = 0; i < n && i < 12; i++) {
		float x, z;
		cl(pt[i][0], pt[i][1], &x, &z);
		p[i] = v3(x, y, z);
	}
	poly(p, n, col, lit);
}

static void ldisc(float lx, float lz, float y, float r, uint32_t col, float lit)
{
	float x, z;
	cl(lx, lz, &x, &z);
	disc(v3(x, y, z), v3(r, 0, 0), v3(0, 0, r), col, lit);
}

static void lstick(float lx, float lz, float y)
{
	float x, z;
	cl(lx, lz, &x, &z);
	ldisc(lx, lz, y + 0.0004f, 0.0185f, 0xFF8F8D86, 1.0f);
	ldisc(lx, lz, y + 0.0006f, 0.0158f, 0xFF2A2A2A, 1.0f);
	tube_y(x, z, 0.0105f, 0.0122f, y + 0.0006f, y + 0.0085f, 0xFF161616, 10, 1.0f);
	ldisc(lx, lz, y + 0.0087f, 0.0098f, 0xFF2C2C2C, 1.0f);
	ldisc(lx, lz, y + 0.0089f, 0.0058f, 0xFF0E0E0E, 1.0f);
}

static void obj_pad(void)
{
	const float Y = DESK_Y;
	g_cx = 0.83f;
	g_cz = 1.36f;
	g_cc = cosf(0.42f);
	g_cs = sinf(0.42f);
	static const float shd[6][2] = { { -0.105f, 0.0f }, { -0.092f, -0.112f }, { 0.092f, -0.112f }, { 0.105f, 0.0f }, { 0.100f, 0.064f }, { -0.100f, 0.064f } };
	lpoly(shd, 6, Y + 0.0005f, 0x58000000, -1.0f);
	static const float body[8][2] = { { -0.062f, 0.040f }, { -0.040f, 0.052f }, { 0.040f, 0.052f }, { 0.062f, 0.040f }, { 0.066f, -0.020f }, { 0.040f, -0.045f },
		{ -0.040f, -0.045f }, { -0.066f, -0.020f } };
	static const float gl[5][2] = { { -0.074f, 0.020f }, { -0.090f, -0.040f }, { -0.082f, -0.100f }, { -0.048f, -0.102f }, { -0.030f, -0.040f } };
	static const float gr[5][2] = { { 0.030f, -0.040f }, { 0.048f, -0.102f }, { 0.082f, -0.100f }, { 0.090f, -0.040f }, { 0.074f, 0.020f } };
	const uint32_t white = 0xFFE9E7DE;
	lprism(gl, 5, Y, Y + 0.026f, white);
	lprism(gr, 5, Y, Y + 0.026f, white);
	lprism(body, 8, Y, Y + 0.032f, white);
	const float T = Y + 0.032f;
	// Gatilhos e bumpers na borda de cima.
	static const float lt[4][2] = { { -0.066f, 0.050f }, { -0.034f, 0.056f }, { -0.036f, 0.066f }, { -0.068f, 0.060f } };
	static const float rt[4][2] = { { 0.034f, 0.056f }, { 0.066f, 0.050f }, { 0.068f, 0.060f }, { 0.036f, 0.066f } };
	lprism(lt, 4, Y + 0.012f, Y + 0.034f, 0xFFBDBBB2);
	lprism(rt, 4, Y + 0.012f, Y + 0.034f, 0xFFBDBBB2);
	// Sticks, D-pad, botões e o botão guia.
	lstick(-0.036f, 0.020f, T);
	lstick(0.022f, -0.022f, T);
	ldisc(-0.020f, -0.022f, T + 0.0004f, 0.0172f, 0xFF8F8D86, 1.0f);
	ldisc(-0.020f, -0.022f, T + 0.0006f, 0.0158f, 0xFFBDBBB2, 1.0f);
	{
		static const float h[4][2] = { { -0.0050f, 0.0130f }, { 0.0050f, 0.0130f }, { 0.0050f, -0.0130f }, { -0.0050f, -0.0130f } };
		static const float vv[4][2] = { { -0.0130f, 0.0050f }, { 0.0130f, 0.0050f }, { 0.0130f, -0.0050f }, { -0.0130f, -0.0050f } };
		float a[4][2], b[4][2], a2[4][2], b2[4][2];
		for (int i = 0; i < 4; i++) {
			a[i][0] = h[i][0] - 0.020f;
			a[i][1] = h[i][1] - 0.022f;
			b[i][0] = vv[i][0] - 0.020f;
			b[i][1] = vv[i][1] - 0.022f;
		}
		for (int i = 0; i < 4; i++) {
			const float sx = h[i][0] < 0 ? -0.0016f : 0.0016f, sz = h[i][1] < 0 ? -0.0016f : 0.0016f;
			a2[i][0] = a[i][0] + sx;
			a2[i][1] = a[i][1] + sz;
			b2[i][0] = b[i][0] + (vv[i][0] < 0 ? -0.0016f : 0.0016f);
			b2[i][1] = b[i][1] + (vv[i][1] < 0 ? -0.0016f : 0.0016f);
		}
		lpoly((const float (*)[2])a2, 4, T + 0.0010f, 0xFF4A4A46, 1.0f);
		lpoly((const float (*)[2])b2, 4, T + 0.0010f, 0xFF4A4A46, 1.0f);
		lpoly((const float (*)[2])a, 4, T + 0.0012f, 0xFFEAE8E0, 1.0f);
		lpoly((const float (*)[2])b, 4, T + 0.0012f, 0xFFEAE8E0, 1.0f);
	}
	const float bx = 0.042f, bz = 0.020f;
	ldisc(bx, bz, T + 0.0004f, 0.0138f, 0xFF8F8D86, 1.0f);
	ldisc(bx, bz, T + 0.0006f, 0.0128f, 0xFFD6D4CB, 1.0f);
	ldisc(bx, bz - 0.0095f, T + 0.0010f, 0.0066f, 0xFF58B82A, 1.0f); // A
	ldisc(bx + 0.0095f, bz, T + 0.0010f, 0.0066f, 0xFFD03030, 1.0f); // B
	ldisc(bx - 0.0095f, bz, T + 0.0010f, 0.0066f, 0xFF2F63C8, 1.0f); // X
	ldisc(bx, bz + 0.0095f, T + 0.0010f, 0.0066f, 0xFFE8B820, 1.0f); // Y
	ldisc(0.0f, 0.034f, T + 0.0004f, 0.0215f, 0x2A7BE02A, -1.0f);
	ldisc(0.0f, 0.034f, T + 0.0006f, 0.0138f, 0xFFB5B8BF, 1.0f);
	ldisc(0.0f, 0.034f, T + 0.0009f, 0.0108f, 0xFF1C1E22, 1.0f);
	ldisc(0.0f, 0.034f, T + 0.0011f, 0.0078f, 0xFF9CFF48, -1.0f);
	ldisc(-0.020f, 0.038f, T + 0.0006f, 0.0042f, 0xFF8F8D86, 1.0f); // Back
	ldisc(0.020f, 0.038f, T + 0.0006f, 0.0042f, 0xFF8F8D86, 1.0f); // Start
}

// ---------------------------------------------------------------------------------------------------------------
// Objetos de mesa: estojos de jogo empilhados, luminária articulada e caneca.

static void obj_cases(void)
{
	const float Y = DESK_Y;
	shadow_box(1.02f, 1.18f, 1.34f, 1.56f, Y + 0.0005f, 0x50000000);
	box(1.03f, Y, 1.36f, 1.165f, Y + 0.014f, 1.55f, 0xFF3F9A14, 1);
	box(1.038f, Y + 0.014f, 1.365f, 1.173f, Y + 0.028f, 1.553f, 0xFFEDEDE6, 1);
	box(1.026f, Y + 0.028f, 1.358f, 1.161f, Y + 0.042f, 1.548f, 0xFF111214, 1);
	if (rm.ey > Y + 0.042f) { // capa do estojo de cima: arte própria
		const float t = Y + 0.0425f;
		quad(v3(1.026f, t, 1.548f), v3(1.161f, t, 1.548f), v3(1.161f, t, 1.358f), v3(1.026f, t, 1.358f), 0xFF14181F, 1.0f);
		quad(v3(1.026f, t + 0.0002f, 1.4f), v3(1.161f, t + 0.0002f, 1.4f), v3(1.161f, t + 0.0002f, 1.358f), v3(1.026f, t + 0.0002f, 1.358f), 0xFF6ACB1B, -1.0f);
		disc(v3(1.094f, t + 0.0003f, 1.48f), v3(0.04f, 0, 0), v3(0, 0, 0.04f), 0xFFD02830, 1.2f);
		disc(v3(1.094f, t + 0.0004f, 1.48f), v3(0.026f, 0, 0), v3(0, 0, 0.026f), 0xFFF0F0EA, 1.2f);
		disc(v3(1.094f, t + 0.0005f, 1.48f), v3(0.012f, 0, 0), v3(0, 0, 0.012f), 0xFFD02830, 1.2f);
	}
}

static void obj_lamp(void)
{
	const float Y = DESK_Y, bx = 1.30f, bz = 1.62f;
	shadow_box(bx - 0.07f, bx + 0.07f, bz - 0.07f, bz + 0.07f, Y + 0.0005f, 0x50000000);
	// Mancha de luz quente no tampo.
	disc(v3(1.24f, Y + 0.0012f, 1.42f), v3(0.20f, 0, 0), v3(0, 0, 0.15f), 0x1AFFE2A0, -1.0f);
	disc(v3(1.24f, Y + 0.0014f, 1.42f), v3(0.12f, 0, 0), v3(0, 0, 0.09f), 0x22FFE2A0, -1.0f);
	tube_y(bx, bz, 0.058f, 0.050f, Y, Y + 0.022f, 0xFF0E0F11, 16, 1.0f);
	ribbon(v3(bx, Y + 0.02f, bz), v3(bx - 0.06f, Y + 0.30f, bz - 0.05f), 0.012f, 0xFF9AA0AA, 1.0f);
	ribbon(v3(bx - 0.06f, Y + 0.30f, bz - 0.05f), v3(bx - 0.02f, Y + 0.44f, bz - 0.17f), 0.012f, 0xFF9AA0AA, 1.0f);
	disc(v3(bx - 0.06f, Y + 0.30f, bz - 0.05f), v3(0.014f, 0, 0), v3(0, 0.014f, 0), 0xFF2A2C32, 1.0f);
	tube_y(bx - 0.02f, bz - 0.20f, 0.085f, 0.030f, Y + 0.36f, Y + 0.45f, 0xFF15161A, 16, 1.0f);
	disc(v3(bx - 0.02f, Y + 0.362f, bz - 0.20f), v3(0.07f, 0, 0), v3(0, 0, 0.07f), 0xFFFFF0C8, -1.0f);
}

static void obj_mug(void)
{
	const float Y = DESK_Y, mx = -0.04f, mz = 1.50f;
	shadow_box(mx - 0.045f, mx + 0.05f, mz - 0.045f, mz + 0.045f, Y + 0.0005f, 0x50000000);
	tube_y(mx, mz, 0.034f, 0.036f, Y, Y + 0.09f, 0xFF6ACB1B, 14, 1.0f);
	tube_y(mx, mz, 0.0345f, 0.0365f, Y + 0.030f, Y + 0.048f, 0xFF0E0F11, 14, 1.0f);
	ribbon(v3(mx + 0.034f, Y + 0.075f, mz), v3(mx + 0.058f, Y + 0.05f, mz), 0.010f, 0xFF4FA812, 1.0f);
	if (rm.ey > Y + 0.09f)
		disc(v3(mx, Y + 0.0905f, mz), v3(0.030f, 0, 0), v3(0, 0, 0.030f), 0xFF2A1A10, 1.0f);
}

// ---------------------------------------------------------------------------------------------------------------
// Móveis

static void obj_bed(void)
{
	const uint32_t green = 0xFF6ACB1B;
	float pr[24][2];
	box(1.22f, 0.0f, -1.68f, 2.13f, 0.14f, 0.38f, 0xFF08080A, 1);
	box(1.2f, 0.14f, -1.7f, 2.15f, 0.34f, 0.4f, 0xFF16171B, 2);
	qx(-1.7f, 0.4f, 0.17f, 0.2f, 1.2f, -1, green, -1.0f);
	qz(1.2f, 2.15f, 0.17f, 0.2f, 0.4f, 1, green, -1.0f);
	// Cabeceira estofada com botões e costuras.
	int n = rrect(pr, -1.74f, -1.64f, 0.34f, 1.12f, 0.035f, 3);
	ext(0, 1.2f, 2.15f, pr, n, 0xFF1A1B20);
	for (int i = 1; i < 5; i++) {
		const float x = 1.2f + (float)i * 0.19f;
		qz(x - 0.003f, x + 0.003f, 0.4f, 1.08f, -1.6395f, 1, 0xFF08080A, 1.0f);
	}
	for (int j = 0; j < 3; j++) {
		const float y = 0.5f + (float)j * 0.22f;
		qz(1.22f, 2.13f, y - 0.003f, y + 0.003f, -1.6395f, 1, 0xFF08080A, 1.0f);
		for (int i = 0; i < 5; i++)
			dz(1.2f + ((float)i + 0.5f) * 0.19f, y + 0.11f, -1.6392f, 0.009f, 1, 0xFF30323A, 1.2f);
	}
	qz(1.2f, 2.15f, 1.04f, 1.08f, -1.6385f, 1, green, -1.0f);
	// Colchão com lençol.
	n = rrect(pr, 1.25f, 2.10f, 0.34f, 0.56f, 0.045f, 3);
	ext(1, -1.66f, 0.36f, pr, n, 0xFF30323A);
	// Travesseiros (de trás para a frente: ficam atrás do edredom).
	n = rrect(pr, -1.62f, -1.16f, 0.56f, 0.69f, 0.06f, 4);
	ext(0, 1.28f, 1.66f, pr, n, 0xFFD0D3DB);
	ext(0, 1.72f, 2.10f, pr, n, 0xFFBABDC6);
	// Edredom preto com a dobra na ponta e as listras verdes.
	n = rrect(pr, 1.20f, 2.15f, 0.50f, 0.62f, 0.05f, 3);
	ext(1, -0.80f, 0.40f, pr, n, 0xFF0F1013);
	n = rrect(pr, 1.215f, 2.135f, 0.50f, 0.635f, 0.05f, 3);
	ext(1, -0.95f, -0.78f, pr, n, 0xFF1D1E23);
	if (rm.ey > 0.62f) {
		for (int i = 0; i < 4; i++) {
			const float z = -0.62f + (float)i * 0.27f;
			quad((V3){ 1.27f, 0.6204f, z + 0.06f }, (V3){ 2.08f, 0.6204f, z + 0.06f }, (V3){ 2.08f, 0.6204f, z }, (V3){ 1.27f, 0.6204f, z }, 0xFF3F8A12, 1.0f);
		}
		for (int i = 0; i < 3; i++) { // dobras do tecido
			const float z = -0.35f + (float)i * 0.26f;
			quad((V3){ 1.26f, 0.6208f, z }, (V3){ 2.09f, 0.6208f, z + 0.05f }, (V3){ 2.09f, 0.6208f, z + 0.062f }, (V3){ 1.26f, 0.6208f, z + 0.012f }, 0x40000000, -1.0f);
		}
	}
	// Almofada verde no pé da cama.
	n = rrect(pr, 0.10f, 0.32f, 0.62f, 0.75f, 0.05f, 3);
	ext(0, 1.55f, 1.92f, pr, n, 0xFF2E6A0E);
}

static void obj_nightstand(void)
{
	const float x0 = 0.80f, x1 = 1.15f, z0 = -1.74f, z1 = -1.36f, cx = (x0 + x1) * 0.5f;
	shadow_box(x0 - 0.04f, x1 + 0.04f, z0, z1 + 0.05f, 0.003f, 0x60000000);
	// Halo da luz na parede.
	if (!lamp_off) {
	disc(v3(cx, 0.98f, -RZ + 0.012f), v3(0.62f, 0, 0), v3(0, 0.55f, 0), 0x16FFD08A, -1.0f);
	disc(v3(cx, 0.98f, -RZ + 0.013f), v3(0.36f, 0, 0), v3(0, 0.32f, 0), 0x1CFFD08A, -1.0f);
	}
	box(x0 + 0.01f, 0.0f, z0 + 0.02f, x1 - 0.01f, 0.06f, z1 - 0.03f, 0xFF050506, 1);
	box(x0, 0.06f, z0, x1, 0.55f, z1, 0xFF17181C, 2);
	box(x0 - 0.012f, 0.55f, z0, x1 + 0.012f, 0.575f, z1 + 0.018f, 0xFF0F1012, 1);
	qz(x0 + 0.02f, x1 - 0.02f, 0.31f, 0.52f, z1, 1, 0xFF2A2C32, 1.0f);
	qz(x0 + 0.02f, x1 - 0.02f, 0.08f, 0.29f, z1, 1, 0xFF2A2C32, 1.0f);
	qz(cx - 0.05f, cx + 0.05f, 0.415f, 0.43f, z1 + 0.001f, 1, 0xFFC8CCD4, 1.0f);
	qz(cx - 0.05f, cx + 0.05f, 0.185f, 0.20f, z1 + 0.001f, 1, 0xFFC8CCD4, 1.0f);
	qz(x0, x1, 0.062f, 0.07f, z1, 1, 0xFF7BE02A, -1.0f);
	// Abajur: base, haste e cúpula acesa.
	const float lz = -1.56f;
	tube_y(cx, lz, 0.06f, 0.05f, 0.575f, 0.60f, 0xFF0E0F11, 14, 1.0f);
	tube_y(cx, lz, 0.012f, 0.012f, 0.60f, 0.80f, 0xFFA9ADB6, 8, 1.0f);
	tube_y(cx, lz, 0.13f, 0.085f, 0.78f, 0.98f, lamp_off ? 0xFF8A7458 : 0xE0FFD79A, 16, lamp_off ? 1.0f : -1.0f);
	if (rm.ey > 0.98f && !lamp_off)
		disc(v3(cx, 0.98f, lz), v3(0.085f, 0, 0), v3(0, 0, 0.085f), 0xFFFFF0C8, -1.0f);
	// Despertador digital com a hora (sete segmentos). Visto da frente, +x fica à esquerda.
	box(x0 + 0.015f, 0.575f, z1 - 0.1f, x0 + 0.175f, 0.65f, z1 - 0.05f, 0xFF0A0A0C, 1);
	qz(x0 + 0.025f, x0 + 0.165f, 0.585f, 0.642f, z1 - 0.0495f, 1, 0xFF200606, -1.0f);
	if (clock_min >= 0) {
		static const uint8_t seg[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
		const int h = clock_min / 60 % 24, m = clock_min % 60, dig[4] = { h / 10, h % 10, m / 10, m % 10 };
		const float zs = z1 - 0.0492f;
		for (int i = 0; i < 4; i++) {
			const float left = x0 + 0.156f - 0.030f * (float)i - (i >= 2 ? 0.012f : 0.0f), right = left - 0.022f;
			const float y0s = 0.593f, ym = 0.613f, y1s = 0.633f, t = 0.004f;
			const float r[7][4] = { { right, left, y1s - t, y1s }, { right, right + t, ym, y1s }, { right, right + t, y0s, ym },
				{ right, left, y0s, y0s + t }, { left - t, left, y0s, ym }, { left - t, left, ym, y1s }, { right, left, ym - t * 0.5f, ym + t * 0.5f } };
			for (int k = 0; k < 7; k++)
				if (seg[dig[i]] >> k & 1)
					qz(r[k][0], r[k][1], r[k][2], r[k][3], zs, 1, 0xFFFF3A2A, -1.0f);
		}
		qz(x0 + 0.092f, x0 + 0.096f, 0.603f, 0.607f, zs, 1, 0xFFFF3A2A, -1.0f);
		qz(x0 + 0.092f, x0 + 0.096f, 0.620f, 0.624f, zs, 1, 0xFFFF3A2A, -1.0f);
	}
	draw_items(SURF_NIGHT);
}

static void obj_desk(void)
{
	box(-0.15f, 0.3f, 1.7f, 1.35f, 0.72f, 1.75f, 0xFF0E0F11, 1);
	box(-0.2f, 0.0f, 1.2f, -0.15f, 0.72f, 1.75f, 0xFF1A1B1F, 1);
	box(1.35f, 0.0f, 1.2f, 1.4f, 0.72f, 1.75f, 0xFF1A1B1F, 1);
	box(1.0f, 0.08f, 1.25f, 1.35f, 0.72f, 1.75f, 0xFF202227, 1);
	for (int i = 0; i < 3; i++) {
		const float y = 0.1f + (float)i * 0.2f;
		qz(1.02f, 1.33f, y + 0.012f, y + 0.19f, 1.25f, -1, 0xFF2C2E35, 1.0f);
		qz(1.02f, 1.33f, y + 0.172f, y + 0.19f, 1.2495f, -1, 0xFF3C3F48, 1.0f);
		qz(1.14f, 1.21f, y + 0.1f, y + 0.115f, 1.249f, -1, 0xFFC8CCD4, 1.0f);
	}
	box(-0.2f, 0.72f, 1.2f, 1.4f, 0.77f, 1.75f, 0xFF16171A, 2);
	qz(-0.2f, 1.4f, 0.725f, 0.74f, 1.2f, -1, 0xFF7BE02A, -1.0f);
	qz(-0.2f, 1.4f, 0.758f, 0.770f, 1.2f, -1, 0xFF3A3D45, 1.0f); // quina chanfrada do tampo
	if (rm.ey > DESK_Y) { // reflexos do tampo lustroso
		quad(v3(-0.18f, DESK_Y + 0.0006f, 1.62f), v3(1.38f, DESK_Y + 0.0006f, 1.62f), v3(1.38f, DESK_Y + 0.0006f, 1.66f), v3(-0.18f, DESK_Y + 0.0006f, 1.66f), 0x12FFFFFF, -1.0f);
		quad(v3(-0.18f, DESK_Y + 0.0006f, 1.24f), v3(1.38f, DESK_Y + 0.0006f, 1.24f), v3(1.38f, DESK_Y + 0.0006f, 1.25f), v3(-0.18f, DESK_Y + 0.0006f, 1.25f), 0x1CFFFFFF, -1.0f);
	}
	obj_lamp();
	obj_xbox();
	draw_items(SURF_DESK);
}

static void obj_chair(void)
{
	float pr[24][2];
	const float cx = 0.6f, cz = 0.85f;
	// Base de cinco pontas com rodinhas e pistão cromado.
	for (int k = 0; k < 5; k++) {
		const float a = (float)k * (2.0f * PI_F / 5.0f) + 0.31f, ex_ = cx + cosf(a) * 0.27f, ez_ = cz + sinf(a) * 0.27f;
		ribbon(v3(cx, 0.062f, cz), v3(ex_, 0.062f, ez_), 0.034f, 0xFF0C0C0E, 1.0f);
		ribbon(v3(cx, 0.074f, cz), v3(ex_, 0.074f, ez_), 0.022f, 0xFF2A2C32, 1.0f);
		tube_y(ex_, ez_, 0.020f, 0.020f, 0.0f, 0.05f, 0xFF050506, 8, 1.0f);
		tube_y(ex_, ez_, 0.010f, 0.010f, 0.0f, 0.05f, 0xFF3A3C44, 6, 1.0f);
	}
	tube_y(cx, cz, 0.030f, 0.030f, 0.07f, 0.12f, 0xFF15161A, 10, 1.0f);
	tube_y(cx, cz, 0.020f, 0.020f, 0.12f, 0.47f, 0xFFA9ADB6, 10, 1.0f);
	if (rm.sit_k > 0.6f) // sentado: a câmera está onde ficam o assento e o encosto
		return;
	// Encosto (inclinado) e assento estofados; o encosto fica atrás do assento visto do norte.
	const bool from_north = rm.ez > cz;
	for (int pass = 0; pass < 2; pass++) {
		if ((pass == 0) == from_north) {
			float bk[4][2] = { { 0.58f, 0.56f }, { 0.66f, 0.56f }, { 0.70f, 1.04f }, { 0.60f, 1.04f } };
			ext(0, 0.37f, 0.83f, bk, 4, 0xFF15161A);
			if (rm.ez < 0.575f) { // costura verde na face de trás do encosto (a que o jogador vê ao entrar)
				quad(v3(0.40f, 0.86f, 0.5905f), v3(0.80f, 0.86f, 0.5905f), v3(0.80f, 0.83f, 0.5911f), v3(0.40f, 0.83f, 0.5911f), 0xFF7BE02A, -1.0f);
			}
		} else {
			const int n = rrect(pr, 0.62f, 1.08f, 0.46f, 0.545f, 0.04f, 3);
			ext(0, 0.36f, 0.84f, pr, n, 0xFF1A1B20);
		}
	}
	// Braços.
	for (int s = 0; s < 2; s++) {
		const float x = s ? 0.85f : 0.35f;
		box(x - 0.015f, 0.54f, 0.80f, x + 0.015f, 0.70f, 0.84f, 0xFF0E0F11, 1);
		box(x - 0.025f, 0.70f, 0.68f, x + 0.025f, 0.725f, 0.94f, 0xFF202227, 1);
	}
}

static void obj_wardrobe(void)
{
	box(-1.95f, 0.0f, -1.8f, -0.9f, 1.9f, -1.2f, 0xFF17181C, 2);
	box(-1.97f, 1.9f, -1.8f, -0.88f, 1.955f, -1.17f, 0xFF0E0F11, 1); // coroa
	box(-1.94f, 0.0f, -1.8f, -0.91f, 0.09f, -1.185f, 0xFF08080A, 1); // rodapé
	qz(-1.95f, -0.9f, 1.86f, 1.9f, -1.2f, 1, 0xFF7BE02A, -1.0f);
	qz(-1.9f, -1.46f, 0.14f, 0.92f, -1.2f, 1, 0xFF23252B, 1.0f); // porta esquerda: painel baixo e alto
	qz(-1.9f, -1.46f, 0.90f, 0.92f, -1.199f, 1, 0xFF3A3D45, 1.0f);
	qz(-1.9f, -1.46f, 1.02f, 1.80f, -1.2f, 1, 0xFF23252B, 1.0f);
	qz(-1.9f, -1.46f, 1.78f, 1.80f, -1.199f, 1, 0xFF3A3D45, 1.0f);
	qz(-1.9f, -1.46f, 1.02f, 1.04f, -1.199f, 1, 0xFF0B0B0D, 1.0f);
	qz(-1.4f, -0.95f, 0.14f, 0.28f, -1.2f, 1, 0xFF23252B, 1.0f); // porta direita: painel baixo e espelho
	qz(-1.4f, -0.95f, 0.26f, 0.28f, -1.199f, 1, 0xFF3A3D45, 1.0f);
	qz(-1.431f, -1.419f, 0.05f, 1.85f, -1.2f, 1, 0xFF050506, 1.0f);
	qz(-1.47f, -1.455f, 0.85f, 1.15f, -1.2f, 1, 0xFFC8CCD4, 1.0f);
	qz(-1.405f, -1.39f, 0.85f, 1.15f, -1.2f, 1, 0xFFC8CCD4, 1.0f);
	qz(-1.38f, -0.96f, 0.30f, 1.78f, -1.1995f, 1, 0xFF0A0A0C, 1.0f); // moldura do espelho
	if (rm.ez > -1.198f) {
		surf((V3){ -1.36f, 1.74f, -1.198f }, (V3){ -0.98f, 1.74f, -1.198f }, (V3){ -0.98f, 0.34f, -1.198f }, (V3){ -1.36f, 0.34f, -1.198f }, 0xFF4A5666, 0xFF1E242E, 1, 3, 1.0f);
		quad((V3){ -1.28f, 1.74f, -1.197f }, (V3){ -1.2f, 1.74f, -1.197f }, (V3){ -1.12f, 0.34f, -1.197f }, (V3){ -1.2f, 0.34f, -1.197f }, 0x22FFFFFF, -1.0f);
		quad((V3){ -1.1f, 1.74f, -1.197f }, (V3){ -1.07f, 1.74f, -1.197f }, (V3){ -1.0f, 0.34f, -1.197f }, (V3){ -1.03f, 0.34f, -1.197f }, 0x16FFFFFF, -1.0f);
	}
}

static void obj_turntable(void);
static void draw_sleeve(V3 c, float a, float lean, int32_t album, bool clip);
static void draw_record(V3 c, float b, uint32_t color);

// Centro (z, y) do lugar na estante: 0..31 fileira de cima, 32..63 de baixo, da esquerda para a direita.
static void slot_pos(uint32_t slot, float *z, float *y)
{
	const uint32_t n = slot % 32u;
	*z = 0.23f + (float)(n / 8u) * 0.32f + 0.012f + (float)(n % 8u) * 0.034f + 0.014f;
	*y = slot < 32u ? 0.72f : 0.26f;
}

static void album_info(int32_t album, RoomAlbum *out)
{
	memset(out, 0, sizeof *out);
	out->name = out->artist = "";
	out->color = 0xFF888888u;
	if (album >= 0 && (uint32_t)album < lib_count && lib_get)
		lib_get((uint32_t)album, out);
	out->color |= 0xFF000000u;
}

// O disco está fora da estante (na mão ou na vitrola)?
static bool is_out(int32_t album)
{
	if (rm.seq == SEQ_CUE)
		return album == rm.on_album;
	if (rm.seq == SEQ_TAKE)
		return album == rm.on_album && rm.seq_t >= SEQ_CAM + 36.0f;
	if (rm.seq == SEQ_RETURN)
		return album == rm.on_album && rm.seq_t < SEQ_CAM + RET_IN;
	return album == rm.on_album;
}

static void obj_shelf(void)
{
	static const uint32_t pal[7] = { 0xFFD02830, 0xFFFFD21E, 0xFFF0F0EA, 0xFF6ACB1B, 0xFF2A6AD8, 0xFFE8803A, 0xFF8A2BD0 };
	box(-2.2f, 0.0f, 0.2f, -1.85f, 1.0f, 1.5f, 0xFF15161A, 2);
	box(-2.2f, 1.0f, 0.17f, -1.82f, 1.03f, 1.53f, 0xFF0E0F11, 1); // tampo com beiral
	box(-2.2f, 0.0f, 0.2f, -1.88f, 0.05f, 1.5f, 0xFF050506, 1); // rodapé
	qx(0.2f, 1.5f, 0.98f, 1.0f, -1.85f, 1, 0xFF7BE02A, -1.0f);
	for (int r = 0; r < 2; r++)
		for (int i = 0; i < 4; i++) {
			const float za = 0.23f + (float)i * 0.32f;
			qx(za, za + 0.29f, r ? 0.55f : 0.09f, r ? 0.95f : 0.49f, -1.849f, 1, 0xFF030304, 1.0f);
		}
	for (uint32_t slot = 0; slot < SHELF_SLOTS; slot++) {
		const uint32_t album = rm.page * SHELF_SLOTS + slot;
		if (album >= lib_count || is_out((int32_t)album))
			continue;
		float z, y;
		slot_pos(slot, &z, &y);
		const float y0 = y - 0.17f, y1 = y + 0.2f - hash01(album + 500u) * 0.06f;
		const uint32_t col = pal[(int)(hash01(album) * 7.0f) % 7];
		if ((int32_t)album != rm.aim) {
			qx(z - 0.014f, z + 0.014f, y0, y1, SHELF_X, 1, col, 1.1f);
		} else { // a capa mirada sai um pouco, com contorno claro
			quad(v3(SHELF_X, y1, z - 0.016f), v3(-1.80f, y1, z - 0.016f), v3(-1.80f, y1, z + 0.016f), v3(SHELF_X, y1, z + 0.016f), 0xFFFFFFFF, -1.0f);
			qx(z - 0.018f, z + 0.018f, y0 - 0.004f, y1 + 0.004f, -1.802f, 1, 0xFFFFFFFF, -1.0f);
			qx(z - 0.014f, z + 0.014f, y0, y1, -1.80f, 1, col, 1.25f);
		}
	}
	obj_turntable();
	if (rm.on_album >= 0 && (!rm.seq || rm.seq == SEQ_CUE)) // capa vazia em pé ao lado da vitrola
		draw_sleeve(v3(-2.08f, 1.18f, 0.42f), 0.0f, 0.05f, rm.on_album, false);
	draw_items(SURF_SHELF);
}

// Vitrola em cima da estante de vinis: prato com disco que gira, etiqueta, braço que desce quando a música toca.
static void obj_turntable(void)
{
	const float Y = 1.03f, cx = -2.01f, cz = 0.84f;
	box(-2.19f, Y, 0.62f, -1.83f, Y + 0.06f, 1.07f, 0xFF101113, 1);
	qx(0.62f, 1.07f, Y + 0.054f, Y + 0.06f, -1.83f, 1, 0xFF7BE02A, -1.0f);
	tube_y(cx, cz, 0.150f, 0.150f, Y + 0.06f, Y + 0.072f, 0xFFA9ADB6, 20, 1.0f);
	if (rm.ey > Y + 0.072f && rm.disc_on) {
		RoomAlbum info;
		album_info(rm.on_album, &info);
		const float y = Y + 0.0726f;
		static const uint32_t rc[5][2] = { { 0xFF0A0A0C, 0xFF18181B }, { 0xFF1C4FA8, 0xFF2A66C8 }, { 0xFFC8A030, 0xFFE0B848 }, { 0xFFD0408C, 0xFFE860A8 }, { 0xFF2AD040, 0xFF50F068 } };
		const uint32_t vb = rskin == 5 ? rainbow(rm.spin * 0.5f) : rc[rskin][0], vg = rskin == 5 ? shade(vb, 1.25f) : rc[rskin][1];
		disc(v3(cx, y, cz), v3(0.146f, 0, 0), v3(0, 0, 0.146f), vb, 1.0f);
		for (int i = 0; i < 4; i++)
			disc(v3(cx, y + 0.0001f * (float)(i + 1), cz), v3(0.132f - 0.024f * (float)i, 0, 0), v3(0, 0, 0.132f - 0.024f * (float)i),
				(i & 1) ? vb : vg, 1.0f);
		const float a = rm.spin, r = 0.145f;
		for (int i = 0; i < 2; i++) {
			const float b = a + (float)i * 3.14f;
			const V3 wd[3] = { v3(cx, y + 0.0007f, cz), v3(cx + cosf(b) * r, y + 0.0007f, cz + sinf(b) * r),
				v3(cx + cosf(b + 0.5f) * r, y + 0.0007f, cz + sinf(b + 0.5f) * r) };
			poly(wd, 3, i ? 0x1CFFFFFF : 0x2CFFFFFF, -1.0f);
		}
		disc(v3(cx, y + 0.0009f, cz), v3(0.046f, 0, 0), v3(0, 0, 0.046f), info.color, 1.1f);
		disc(v3(cx + cosf(a) * 0.028f, y + 0.0010f, cz + sinf(a) * 0.028f), v3(0.008f, 0, 0), v3(0, 0, 0.008f), 0xFFF0F0EA, 1.1f);
		disc(v3(cx, y + 0.0012f, cz), v3(0.006f, 0, 0), v3(0, 0, 0.006f), 0xFFA9ADB6, 1.0f);
	}
	// Braço da agulha: levanta (0..0,2), gira até o disco (0,2..0,75) e desce (0,75..1); tocando, avança para o centro.
	const float px = -1.875f, pz = 1.01f, len = 0.19f;
	const float up = sstep(rm.arm / 0.2f), swing = sstep((rm.arm - 0.2f) / 0.55f), down = sstep((rm.arm - 0.75f) / 0.25f);
	const float rest = -0.880f, groove = -0.664f + 0.37f * rm.progress; // ângulos a partir da linha pivô-centro
	const float th = atan2f(cz - pz, cx - px) + rest + (groove - rest) * swing;
	const float wobble = rm.playing && rm.arm >= 1.0f ? 0.0012f * sinf(rm.spin) : 0.0f;
	const float ty = Y + 0.095f + 0.035f * up - 0.047f * down + wobble;
	rm.head_x = px + cosf(th) * len;
	rm.head_y = ty;
	rm.head_z = pz + sinf(th) * len;
	const V3 piv = v3(px, Y + 0.095f, pz), head = v3(px + cosf(th) * len, ty, pz + sinf(th) * len);
	const V3 tail = v3(px - cosf(th) * 0.045f, Y + 0.095f, pz - sinf(th) * 0.045f);
	const float rth = atan2f(cz - pz, cx - px) + rest;
	const float rx = px + cosf(rth) * len * 0.82f, rz = pz + sinf(rth) * len * 0.82f;
	tube_y(rx, rz, 0.006f, 0.006f, Y + 0.06f, Y + 0.088f, 0xFF8C9099, 6, 1.0f); // descanso
	tube_y(px, pz, 0.026f, 0.026f, Y + 0.06f, Y + 0.09f, 0xFFB4B8C2, 10, 1.0f);
	ribbon(piv, head, 0.008f, 0xFFE0E4EC, 1.0f);
	ribbon(piv, tail, 0.012f, 0xFF8C9099, 1.0f);
	tube_y(tail.x, tail.z, 0.014f, 0.014f, Y + 0.082f, Y + 0.108f, 0xFF2A2C32, 8, 1.0f);
	ribbon(head, v3(head.x + cosf(th) * 0.028f, head.y - 0.004f, head.z + sinf(th) * 0.028f), 0.018f, 0xFF15161A, 1.0f);
	ribbon(head, v3(head.x, head.y - 0.012f, head.z), 0.004f, 0xFFE8803A, -1.0f); // agulha
	disc(v3(-1.92f, Y + 0.0605f, 0.70f), v3(0.012f, 0, 0), v3(0, 0, 0.012f), 0xFF7BE02A, -1.0f); // botão de ligar
	// botões e luz do prato (v31)
	box(-1.87f, Y + 0.06f, 0.65f, -1.85f, Y + 0.075f, 0.67f, 0xFFC8CCD4, 1);
	box(-1.87f, Y + 0.06f, 0.69f, -1.85f, Y + 0.068f, 0.71f, rm.playing ? 0xFFFF5030 : 0xFF501810, 1);
	if (rm.playing && rm.arm >= 1.0f) // notas musicais subindo do disco
		for (int n = 0; n < 3; n++) {
			const float k = (float)((rm.frame + (uint32_t)n * 50u) % 150u) / 150.0f;
			const float x = cx + 0.05f * sinf(k * 6.0f + (float)n * 2.0f), y = Y + 0.12f + 0.4f * k, z = cz - 0.09f + 0.09f * (float)n;
			static const uint32_t nc[3] = { 0xFF7BE02A, 0xFF3AD0FF, 0xFFFF3AA0 };
			box(x, y, z, x + 0.008f, y + 0.012f, z + 0.024f, nc[n], 1); // cabeça
			box(x, y + 0.012f, z, x + 0.008f, y + 0.055f, z + 0.005f, nc[n], 1); // haste
		}
}

// Capa e disco na cena. a: 0 de frente para a sala, pi/2 de lado (como na estante).
static void tex_quad(const XsdkTexture *tex, V3 o, V3 u, V3 v, float u0)
{
	enum { N = 5 };
	float col[4] = { 1, 1, 1, 1 };
	for (int j = 0; j < N; j++)
		for (int i = 0; i < N; i++) {
			float xy[8], uv[8], cam[12];
			bool ok = true;
			for (int k = 0; k < 4; k++) {
				const float s = u0 + (1.0f - u0) * (float)(i + (k == 1 || k == 2)) / N;
				const float t = (float)(j + (k >= 2)) / N;
				const PV p = to_cam(v3(o.x + u.x * s + v.x * t, o.y + u.y * s + v.y * t, o.z + u.z * s + v.z * t), col, -1.0f);
				ok = ok && p.z >= NEAR_Z;
				if (!ok)
					break;
				cam[3 * k] = p.x, cam[3 * k + 1] = p.y, cam[3 * k + 2] = p.z;
				xy[2 * k] = rm.w * 0.5f + p.x * rm.focal / p.z;
				xy[2 * k + 1] = rm.h * 0.5f - p.y * rm.focal / p.z;
				uv[2 * k] = s;
				uv[2 * k + 1] = t;
			}
			if (!ok)
				continue;
			const float area = (xy[2] - xy[0]) * (xy[5] - xy[1]) - (xy[4] - xy[0]) * (xy[3] - xy[1]);
			if (area < 0) // mesma orientação dos retângulos da UI
				for (int c = 0; c < 2; c++) {
					float t = xy[2 + c];
					xy[2 + c] = xy[6 + c];
					xy[6 + c] = t;
					t = uv[2 + c];
					uv[2 + c] = uv[6 + c];
					uv[6 + c] = t;
				}
			const uint32_t cc[4] = { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFE0E0E0, 0xFFE0E0E0 };
			if (dq_on)
				dq_push(tex, 4, cam, xy, NULL, uv, cc);
			else
				ui_quad4(tex, xy, uv, cc);
		}
}

static void draw_sleeve(V3 c, float a, float lean, int32_t album, bool clip)
{
	const float s = 0.30f;
	RoomAlbum info;
	album_info(album, &info);
	// u: da esquerda para a direita da imagem; v: de cima para baixo.
	const V3 u = v3(sinf(a) * s, 0, cosf(a) * s), v = v3(lean * s, -s, 0);
	const V3 o = v3(c.x - (u.x + v.x) * 0.5f, c.y - (u.y + v.y) * 0.5f, c.z - (u.z + v.z) * 0.5f);
	float u0 = 0.0f; // parte ainda dentro da estante não aparece
	if (clip && u.x > 0.01f)
		u0 = clampf((SHELF_X - o.x) / u.x, 0.0f, 1.0f);
	if (u0 >= 0.999f)
		return;
	if (info.cover) {
		tex_quad(info.cover, o, u, v, u0);
	} else {
		const V3 l = v3(o.x + u.x * u0, o.y, o.z + u.z * u0), r = v3(o.x + u.x, o.y, o.z + u.z);
		quad(l, r, v3(r.x + v.x, r.y + v.y, r.z), v3(l.x + v.x, l.y + v.y, l.z), info.color, 1.0f);
	}
}

// b: 0 em pé de frente, pi/2 deitado.
static void draw_record(V3 c, float b, uint32_t color)
{
	static const float r[5] = { 0.146f, 0.120f, 0.090f, 0.048f, 0.006f };
	const uint32_t col[5] = { 0xFF0A0A0C, 0xFF1C1C20, 0xFF0A0A0C, color, 0xFFD0D4DC };
	for (int i = 0; i < 5; i++)
		disc(c, v3(0, 0, r[i]), v3(-sinf(b) * r[i], cosf(b) * r[i], 0), col[i], i == 3 ? 1.1f : 1.0f);
}

static V3 add3(V3 a, V3 b, float k) { return v3(a.x + b.x * k, a.y + b.y * k, a.z + b.z * k); }

static V3 unit3(V3 a)
{
	const float l = sqrtf(a.x * a.x + a.y * a.y + a.z * a.z);
	return l > 1e-6f ? v3(a.x / l, a.y / l, a.z / l) : v3(0, 1, 0);
}

static V3 cross3(V3 a, V3 b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }

// Bolinha virada para a câmera (junta arredondada).
static void ball(V3 c, float r, uint32_t col)
{
	V3 p[8];
	const V3 right = v3(rm.cy, 0, -rm.sy);
	const V3 top = v3(-rm.sy * rm.sp, rm.cp, -rm.cy * rm.sp);
	for (int i = 0; i < 8; i++) {
		const float t = (float)i * (PI_F / 4.0f);
		p[i] = add3(add3(c, right, cosf(t) * r), top, sinf(t) * r);
	}
	poly(p, 8, col, 1.0f);
}

// Cone truncado de a até b, de seção elíptica (wide: largura em z), sombreado pela normal; só faces visíveis.
static void tube3(V3 a, V3 b, float r0, float r1, float wide, uint32_t col)
{
	const V3 d = unit3(v3(b.x - a.x, b.y - a.y, b.z - a.z));
	const V3 s = unit3(cross3(d, v3(0, 1, 0))); // lado
	const V3 t = cross3(s, d); // cima
	for (int i = 0; i < 10; i++) {
		const float p = (float)i * (PI_F / 5.0f), q = p + PI_F / 5.0f, m = (p + q) * 0.5f;
		const V3 np = add3(v3(s.x * cosf(p) * wide, s.y * cosf(p) * wide, s.z * cosf(p) * wide), t, sinf(p));
		const V3 nq = add3(v3(s.x * cosf(q) * wide, s.y * cosf(q) * wide, s.z * cosf(q) * wide), t, sinf(q));
		const V3 n = add3(v3(s.x * cosf(m), s.y * cosf(m), s.z * cosf(m)), t, sinf(m));
		const V3 mid = add3(add3(a, v3(b.x - a.x, b.y - a.y, b.z - a.z), 0.5f), n, (r0 + r1) * 0.5f);
		if (n.x * (rm.ex - mid.x) + n.y * (rm.ey - mid.y) + n.z * (rm.ez - mid.z) <= 0)
			continue;
		quad(add3(a, np, r0), add3(a, nq, r0), add3(b, nq, r1), add3(b, np, r1), shade(col, 0.82f + 0.2f * n.y + 0.06f * n.z), 1.0f);
	}
}

#define SKIN 0xFFD8A07Cu
#define SKIN_EDGE 0xFF8A5A44u

// Dedo de três pontos com contorno fino, para os dedos não virarem um bloco só.
static void finger(V3 a, V3 b, V3 c, float r)
{
	ball(b, r + 0.0016f, SKIN_EDGE);
	ball(c, r * 0.82f + 0.0016f, SKIN_EDGE);
	tube3(a, b, r + 0.0018f, r + 0.0014f, 1.0f, SKIN_EDGE);
	tube3(b, c, r + 0.0014f, r * 0.82f + 0.0016f, 1.0f, SKIN_EDGE);
	tube3(a, b, r, r * 0.94f, 1.0f, SKIN);
	ball(b, r * 0.93f, shade(SKIN, 0.98f));
	tube3(b, c, r * 0.94f, r * 0.80f, 1.0f, SKIN);
	ball(c, r * 0.80f, shade(SKIN, 0.98f));
}

// g é o ponto da pinça (polegar embaixo, dedos por cima); grip 0 aberta, 1 fechada.
static void hand_thumb(V3 g, float grip)
{
	const float open = 1.0f - grip;
	finger(add3(g, v3(0.090f, -0.006f, -0.028f), 1.0f), add3(g, v3(0.048f, -0.020f - 0.010f * open, -0.050f - 0.008f * open), 1.0f),
		add3(g, v3(0.010f, -0.014f - 0.022f * open, -0.042f - 0.010f * open), 1.0f), 0.0125f);
}

static void hand_front_dir(V3 g, float grip, V3 edir)
{
	const V3 wrist = add3(g, v3(0.132f, 0.008f, 0.014f), 1.0f);
	const V3 knuckles = add3(g, v3(0.062f, 0.027f, 0.0f), 1.0f);
	const V3 cuff = add3(wrist, v3(0.036f, -0.004f, 0.014f), 1.0f);
	const V3 elbow = add3(wrist, unit3(edir), 0.46f);
	tube3(elbow, cuff, 0.050f, 0.034f, 1.1f, 0xFF2B303A); // manga
	tube3(add3(cuff, v3(0.009f, -0.003f, 0.004f), 1.0f), cuff, 0.0355f, 0.0345f, 1.1f, 0xFF6ACB1B); // punho
	tube3(cuff, wrist, 0.024f, 0.023f, 1.25f, SKIN);
	tube3(wrist, knuckles, 0.0215f, 0.0135f, 2.25f, SKIN); // dorso achatado
	static const float len[4] = { 0.88f, 1.02f, 0.96f, 0.76f };
	for (int f = 3; f >= 0; f--) {
		const float z = -0.0315f + (float)f * 0.022f, curl = 0.35f + 0.65f * grip;
		const V3 k = add3(knuckles, v3(0.0f, -0.001f, z), 1.0f);
		const V3 mid = add3(k, v3(-0.043f * len[f], 0.006f, z * 0.10f), 1.0f);
		const V3 tip = add3(mid, v3(-0.034f * len[f], 0.004f - 0.022f * curl, z * 0.06f), 1.0f);
		finger(k, mid, tip, 0.0092f);
	}
}

static void hand_front(V3 g, float grip) { hand_front_dir(g, grip, v3(0.55f, -0.45f, 0.70f)); }

typedef struct {
	float t, x, y, z, a;
} Key;

static Key key_at(const Key *k, int n, float t)
{
	int i = 0;
	while (i < n - 2 && t > k[i + 1].t)
		i++;
	const float s = sstep((t - k[i].t) / (k[i + 1].t - k[i].t));
	const Key r = { t, k[i].x + (k[i + 1].x - k[i].x) * s, k[i].y + (k[i + 1].y - k[i].y) * s,
		k[i].z + (k[i + 1].z - k[i].z) * s, k[i].a + (k[i + 1].a - k[i].a) * s };
	return r;
}

// Onde a mão segura a capa ou o disco (a borda perto: embaixo se de frente, a quina da sala se de lado/deitado).
static V3 pinch(const Key *k, float half) { return v3(k->x + sinf(k->a) * half, k->y - cosf(k->a) * half, k->z); }

static void draw_hand(void)
{
	if (rm.seq == SEQ_CUE) { // o jogador leva o braço da agulha
		const float t = rm.seq_t - CUE_CAM;
		if (t <= 0.0f)
			return;
		const float k = t < CUE_GRAB ? sstep(t / CUE_GRAB)
			: (t < CUE_GRAB + CUE_MOVE ? 1.0f : 1.0f - sstep((t - CUE_GRAB - CUE_MOVE) / 20.0f));
		const V3 home = v3(-1.30f, 0.80f, 1.40f), head = v3(rm.head_x, rm.head_y + 0.004f, rm.head_z);
		const V3 g = v3(home.x + (head.x - home.x) * k, home.y + (head.y - home.y) * k, home.z + (head.z - home.z) * k);
		hand_thumb(g, sstep((k - 0.7f) / 0.3f));
		hand_front(g, sstep((k - 0.7f) / 0.3f));
		return;
	}
	if (!rm.seq || rm.seq_t <= SEQ_CAM)
		return;
	const float t = rm.seq_t - SEQ_CAM, H = 1.5707963f;
	float sz, sy;
	slot_pos((uint32_t)rm.on_album % SHELF_SLOTS, &sz, &sy);
	RoomAlbum info;
	album_info(rm.on_album, &info);
	const float stx = -2.065f, sty = 1.18f, stz = 0.42f, px = -2.01f, py = 1.106f, pz = 0.84f;
	const V3 home = v3(-1.30f, 0.80f, 1.40f);
	V3 g;
	float grip = 1.0f;
	const bool take = rm.seq == SEQ_TAKE;
	// Capa (centro e giro) e disco (centro e inclinação) ao longo do tempo.
	const Key tk[5] = { { 30, -2.00f, sy, sz, H }, { 48, -1.66f, sy, sz, H }, { 68, -1.82f, 1.22f, 0.55f, 0 }, { 90, stx, sty, stz, 0 }, { 91, stx, sty, stz, 0 } };
	const Key td[5] = { { 105, stx + 0.01f, sty, stz, 0 }, { 130, stx + 0.08f, sty + 0.02f, 0.68f, 0 }, { 160, px, 1.28f, pz, H }, { TAKE_PLACED, px, py, pz, H }, { 186, px, py, pz, H } };
	const Key rd[5] = { { 25, px, py, pz, H }, { 42, px, 1.28f, pz, H }, { 65, stx + 0.08f, sty + 0.02f, 0.68f, 0 }, { 85, stx - 0.005f, sty, stz, 0 }, { 86, stx - 0.005f, sty, stz, 0 } };
	const Key rk[5] = { { 100, stx, sty, stz, 0 }, { 120, -1.80f, 1.22f, 0.55f, 0 }, { 140, -1.66f, sy, sz, H }, { RET_IN, -2.00f, sy, sz, H }, { 161, -2.00f, sy, sz, H } };
	const Key s = key_at(take ? tk : rk, 5, t), d = key_at(take ? td : rd, 5, t);
	const float half_s = 0.15f, half_d = 0.140f;
	// Pontos por onde a mão passa; entre eles segue o objeto que carrega.
	Key h[2] = { { 0, home.x, home.y, home.z, 0 }, { 1, 0, 0, 0, 0 } };
	V3 to;
	float from_t = -1.0f, to_t = 0.0f;
	if (take) {
		if (t < 30.0f) {
			to = v3(-1.84f, sy, sz), from_t = 0, to_t = 30, grip = sstep((t - 22.0f) / 8.0f);
		} else if (t < 90.0f) {
			g = pinch(&s, half_s);
			if (t < 48.0f) // ainda saindo: a mão fica na borda de fora
				g.x = fmaxf(g.x, -1.84f);
		} else if (t < 105.0f) {
			const V3 a = pinch(&tk[3], half_s), b = pinch(&td[0], half_d);
			h[0] = (Key){ 90, a.x, a.y, a.z, 0 }, to = b, from_t = 90, to_t = 105, grip = fabsf(t - 97.5f) / 7.5f;
		} else if (t < TAKE_PLACED) {
			g = pinch(&d, half_d);
		} else {
			const V3 a = pinch(&td[3], half_d);
			h[0] = (Key){ TAKE_PLACED, a.x, a.y, a.z, 0 }, to = home, from_t = TAKE_PLACED, to_t = TAKE_END, grip = 1.0f - sstep((t - TAKE_PLACED) / 8.0f);
		}
	} else {
		if (t < 25.0f) {
			to = pinch(&rd[0], half_d), from_t = 0, to_t = 25, grip = sstep((t - 17.0f) / 8.0f);
		} else if (t < 85.0f) {
			g = pinch(&d, half_d);
		} else if (t < 100.0f) {
			const V3 a = pinch(&rd[3], half_d), b = pinch(&rk[0], half_s);
			h[0] = (Key){ 85, a.x, a.y, a.z, 0 }, to = b, from_t = 85, to_t = 100, grip = fabsf(t - 92.5f) / 7.5f;
		} else if (t < RET_IN) {
			g = pinch(&s, half_s);
			if (t > 140.0f) // empurra pela borda de fora
				g.x = fmaxf(g.x, -1.84f);
		} else {
			h[0] = (Key){ RET_IN, -1.84f, sy, sz, 0 }, to = home, from_t = RET_IN, to_t = RET_END, grip = 1.0f - sstep((t - RET_IN) / 8.0f);
		}
	}
	if (from_t >= 0.0f) {
		h[0].t = from_t;
		h[1] = (Key){ to_t, to.x, to.y, to.z, 0 };
		const Key p = key_at(h, 2, t);
		g = v3(p.x, p.y, p.z);
	}
	hand_thumb(g, grip);
	const V3 sc = v3(s.x, s.y, s.z), dc = v3(d.x, d.y, d.z);
	if (take) {
		if (t >= 105.0f && t < TAKE_PLACED)
			draw_sleeve(sc, 0.0f, 0.05f, rm.on_album, false);
		if (t >= 105.0f && t < TAKE_PLACED)
			draw_record(dc, d.a, info.color);
		if (t >= TAKE_PLACED)
			draw_sleeve(sc, 0.0f, 0.05f, rm.on_album, false);
		if (t >= 36.0f && t < 105.0f)
			draw_sleeve(sc, s.a, 0.0f, rm.on_album, t < 55.0f);
	} else {
		if (t >= 25.0f && t < 65.0f) {
			draw_sleeve(sc, 0.0f, 0.05f, rm.on_album, false);
			draw_record(dc, d.a, info.color);
		} else if (t >= 65.0f && t < 85.0f) { // o disco entra por trás da capa
			draw_record(dc, d.a, info.color);
			draw_sleeve(sc, 0.0f, 0.05f, rm.on_album, false);
		} else if (t < RET_IN) {
			draw_sleeve(sc, s.a, 0.0f, rm.on_album, t > 140.0f);
		}
	}
	hand_front(g, grip);
}

// Rádio FM em cima do amplificador (parede norte-oeste), no estilo do Modo Rádio: corpo azul, alto-falante, mostrador e 2 botões.
#define RZF 1.56f // plano da frente
#define RKX_VOL (-1.435f)
#define RKX_TUNE (-1.345f)
#define RKY 0.672f
static void radio_knob(float x, float angle)
{
	dz(x, RKY, RZF - 0.0010f, 0.029f, -1, 0xFFD7D7D7, 1.0f);
	dz(x, RKY, RZF - 0.0020f, 0.023f, -1, 0xFF2A2A2E, 1.0f);
	const float ix = x + 0.014f * cosf(angle), iy = RKY + 0.014f * sinf(angle);
	qz(ix - 0.003f, ix + 0.003f, iy - 0.003f, iy + 0.003f, RZF - 0.0030f, -1, 0xFFF4F4F4, 1.0f);
}

static void obj_radio(void)
{
	box(-1.72f, 0.62f, RZF, -1.28f, 0.84f, 1.72f, 0xFF2E86D8, 1);
	qz(-1.70f, -1.50f, 0.635f, 0.825f, RZF - 0.0010f, -1, 0xFF252525, 1.0f); // alto-falante
	for (int i = 0; i < 7; i++)
		qz(-1.685f, -1.515f, 0.65f + 0.025f * (float)i, 0.656f + 0.025f * (float)i, RZF - 0.0015f, -1, 0xFF0A0A0A, 1.0f);
	qz(-1.472f, -1.298f, 0.733f, 0.817f, RZF - 0.0010f, -1, 0xFFD7D7D7, 1.0f); // moldura do mostrador
	qz(-1.468f, -1.302f, 0.737f, 0.813f, RZF - 0.0015f, -1, rm.ron ? 0xFF2C6E9E : 0xFF141C26, rm.ron ? -1.0f : 1.0f);
	for (int i = 0; i <= 8; i++) // escala
		qz(-1.4555f + 0.0175f * (float)i, -1.4535f + 0.0175f * (float)i, 0.739f, i % 4 == 0 ? 0.757f : 0.750f, RZF - 0.0020f, -1, 0xFFE9E9E9, -1.0f);
	const float nx = -1.4545f + 0.14f * clampf(rm.rtune, 0.0f, 1.0f);
	qz(nx - 0.0018f, nx + 0.0018f, 0.738f, 0.812f, RZF - 0.0025f, -1, 0xFFFF3A3A, -1.0f);
	radio_knob(RKX_VOL, (-225.0f + 2.7f * (float)rm.rvol) * (PI_F / 180.0f));
	radio_knob(RKX_TUNE, rm.rtune * 12.5f);
	dz(-1.49f, 0.78f, RZF - 0.0015f, 0.007f, -1, rm.ron ? 0xFFFF4040 : 0xFF501818, rm.ron ? -1.0f : 1.0f); // lâmpada NO AR
	ribbon(v3(-1.31f, 0.84f, 1.66f), v3(-1.22f, 1.12f, 1.68f), 0.006f, 0xFFE8E8E8, 1.0f); // antena
}

static void obj_amp(void)
{
	box(-1.85f, 0.0f, 1.5f, -1.15f, 0.62f, 1.78f, 0xFF0E0E10, 1);
	qz(-1.83f, -1.17f, 0.03f, 0.51f, 1.5f, -1, 0xFFE8E4D6, 1.0f); // friso branco
	qz(-1.82f, -1.18f, 0.04f, 0.50f, 1.4995f, -1, 0xFF222226, 1.0f); // tela do alto-falante
	dz(-1.5f, 0.27f, 1.4992f, 0.19f, -1, 0xFF17171A, 1.0f);
	dz(-1.5f, 0.27f, 1.4991f, 0.12f, -1, 0xFF0E0E10, 1.0f);
	dz(-1.5f, 0.27f, 1.499f, 0.03f, -1, 0xFF2A2A2E, 1.0f);
	for (int i = 0; i < 6; i++)
		qz(-1.82f, -1.18f, 0.07f + (float)i * 0.07f, 0.083f + (float)i * 0.07f, 1.4989f, -1, 0xFF08080A, 1.0f);
	qz(-1.85f, -1.15f, 0.52f, 0.62f, 1.5f, -1, 0xFFB4B8C2, 1.0f);
	qz(-1.45f, -1.2f, 0.54f, 0.585f, 1.4988f, -1, 0xFF101012, 1.0f);
	for (int i = 0; i < 5; i++) {
		dz(-1.76f + (float)i * 0.1f, 0.57f, 1.4988f, 0.022f, -1, 0xFF101012, 1.0f);
		qz(-1.7615f + (float)i * 0.1f, -1.7585f + (float)i * 0.1f, 0.57f, 0.588f, 1.4987f, -1, 0xFFEDEDE6, 1.0f);
	}
	dz(-1.26f, 0.57f, 1.4988f, 0.012f, -1, 0xFF7BE02A, -1.0f);
	for (int c = 0; c < 4; c++) { // cantoneiras metálicas
		const float x = (c & 1) ? -1.86f : -1.17f, y = (c & 2) ? 0.56f : 0.0f;
		box(x, y, 1.49f, x + 0.03f, y + 0.06f, 1.51f, 0xFFB4B8C2, 1);
	}
	box(-1.6f, 0.62f, 1.6f, -1.4f, 0.67f, 1.68f, 0xFF050506, 1); // alça
	obj_radio();
}

static void obj_tv(void)
{
	const float sx = 1.80f;
	shadow_box(1.62f, 2.15f, 0.78f, 1.72f, 0.003f, 0x60000000);
	// Rack baixo com prateleira e o console de vídeo.
	box(1.70f, 0.0f, 0.80f, 2.15f, 0.06f, 1.70f, 0xFF050506, 1);
	box(1.70f, 0.06f, 0.80f, 2.15f, 0.45f, 1.70f, 0xFF17181C, 2);
	box(1.68f, 0.45f, 0.78f, 2.17f, 0.475f, 1.72f, 0xFF0E0F11, 1);
	qx(0.84f, 1.66f, 0.18f, 0.40f, 1.70f, -1, 0xFF050506, 1.0f);
	qx(0.84f, 1.66f, 0.17f, 0.18f, 1.699f, -1, 0xFF7BE02A, -1.0f);
	qx(0.88f, 1.30f, 0.22f, 0.32f, 1.699f, -1, 0xFF1E2025, 1.0f); // videocassete
	qx(0.90f, 1.10f, 0.255f, 0.285f, 1.698f, -1, 0xFF0A0A0C, 1.0f);
	qx(1.20f, 1.26f, 0.285f, 0.295f, 1.698f, -1, 0xFFFF3A2A, -1.0f);
	// TV de tubo: caixa traseira afunilada, moldura e vidro.
	box(1.93f, 0.50f, 0.98f, 2.13f, 0.92f, 1.52f, 0xFF1C1D21, 1);
	box(1.86f, 0.485f, 0.92f, 1.93f, 0.95f, 1.58f, 0xFF202226, 1);
	box(sx, 0.475f, 0.88f, 1.86f, 0.975f, 1.62f, 0xFF15161A, 2);
	qx(0.93f, 1.57f, 0.53f, 0.93f, sx, -1, 0xFF050607, 1.0f);
	if (rm.ex < sx && rm.tv_on) {
		if (rm.tv_img)
			tex_quad(rm.tv_img, v3(sx - 0.002f, 0.91f, 1.55f), v3(0, 0, -0.60f), v3(0, -0.36f, 0), 0.0f);
		else if (rm.tv_bars) { // cores de teste ao ligar (a imagem do vídeo começa em z = 1,55 e anda para z menor)
			static const uint32_t bar[7] = { 0xFFC8C8C8, 0xFFC8C800, 0xFF00C8C8, 0xFF00C800, 0xFFC800C8, 0xFFC80000, 0xFF0000C8 };
			static const uint32_t strip[7] = { 0xFF0000C8, 0xFF101010, 0xFFC800C8, 0xFF101010, 0xFF00C8C8, 0xFF101010, 0xFFC8C8C8 };
			for (int i = 0; i < 7; i++) {
				const float z1 = 1.55f - 0.60f * (float)i / 7.0f, z0 = 1.55f - 0.60f * (float)(i + 1) / 7.0f;
				qx(z0, z1, 0.65f, 0.91f, sx - 0.002f, -1, bar[i], -1.0f);
				qx(z0, z1, 0.60f, 0.65f, sx - 0.002f, -1, strip[i], -1.0f);
				qx(z0, z1, 0.55f, 0.60f, sx - 0.002f, -1, i < 4 ? 0xFF101010 : 0xFF303030, -1.0f);
			}
		} else
			qx(0.95f, 1.55f, 0.55f, 0.91f, sx - 0.002f, -1, 0xFF202830, -1.0f);
		for (int i = 0; i < 9; i++)
			qx(0.95f, 1.55f, 0.56f + (float)i * 0.04f, 0.564f + (float)i * 0.04f, sx - 0.003f, -1, 0x30000000, -1.0f);
	} else if (rm.ex < sx) {
		const float t = rm.tv_near ? 0.0f : 1.0f;
		surf(v3(sx - 0.002f, 0.91f, 0.95f), v3(sx - 0.002f, 0.91f, 1.55f), v3(sx - 0.002f, 0.55f, 1.55f), v3(sx - 0.002f, 0.55f, 0.95f),
			rm.tv_near ? 0xFF16324A : 0xFF0B1118, rm.tv_near ? 0xFF0A1824 : 0xFF05080C, 1, 5, -1.0f);
		for (int i = 0; i < 9; i++) { // linhas de varredura
			const float y = 0.56f + (float)i * 0.04f;
			qx(0.95f, 1.55f, y, y + 0.006f, sx - 0.003f, -1, 0x22000000, -1.0f);
		}
		qx(0.98f, 1.10f, 0.80f, 0.90f, sx - 0.004f, -1, (t > 0.5f) ? 0x12FFFFFF : 0x22FFFFFF, -1.0f); // reflexo
		qx(0.98f, 1.03f, 0.58f, 0.90f, sx - 0.004f, -1, 0x0CFFFFFF, -1.0f);
	}
	// Moldura: grade do alto-falante, botões e luz de ligado.
	for (int i = 0; i < 6; i++)
		qx(1.585f, 1.615f, 0.52f + (float)i * 0.015f, 0.526f + (float)i * 0.015f, sx - 0.001f, -1, 0xFF050506, 1.0f);
	qx(0.89f, 1.0f, 0.49f, 0.51f, sx - 0.001f, -1, 0xFFA9ADB6, 1.0f);
	qx(0.93f, 0.945f, 0.50f, 0.505f, sx - 0.002f, -1, 0xFF8CFF3A, -1.0f);
	if (rm.ex < sx) {
		disc(v3(sx - 0.002f, 0.945f, 1.60f), v3(0, 0, 0.012f), v3(0, 0.012f, 0), 0xFF3A3C44, 1.0f);
		disc(v3(sx - 0.002f, 0.90f, 1.60f), v3(0, 0, 0.012f), v3(0, 0.012f, 0), 0xFF3A3C44, 1.0f);
		disc(v3(sx - 0.003f, 0.62f, 1.60f), v3(0, 0, 0.007f), v3(0, 0.007f, 0), 0xFFFF3A2A, -1.0f);
	}
	// Antena de orelha.
	ribbon(v3(2.03f, 0.92f, 1.25f), v3(1.96f, 1.30f, 1.05f), 0.008f, 0xFFB4B8C2, 1.0f);
	ribbon(v3(2.03f, 0.92f, 1.25f), v3(1.98f, 1.28f, 1.46f), 0.008f, 0xFFB4B8C2, 1.0f);
}

// ---------------------------------------------------------------------------------------------------------------
// Guitarra: no suporte (parede sul), na mão durante o jogo de ritmo e as animações de pegar e guardar.
#define GX (-0.10f)
#define GZ (-1.58f)
#define G_TAKE_END 200.0f
#define G_PUT_END 190.0f
#define G_SX GX
#define G_SZ (GZ + 1.25f) // onde o jogador fica de frente para o suporte

// x ao longo do braço (0 = base do corpo), y de lado, z para fora da frente.
typedef struct { V3 o, ex, ey, ez; } GPose;
typedef struct { V3 o, ex, ez; } GKey; // origem e eixos desejados (ficam ortogonais em gmake)

static GPose gmake(GKey k)
{
	GPose p;
	p.o = k.o;
	p.ex = unit3(k.ex);
	p.ey = unit3(cross3(k.ez, p.ex));
	p.ez = cross3(p.ex, p.ey);
	return p;
}

static V3 gw(const GPose *p, float x, float y, float z)
{
	return v3(p->o.x + p->ex.x * x + p->ey.x * y + p->ez.x * z, p->o.y + p->ex.y * x + p->ey.y * y + p->ez.y * z,
		p->o.z + p->ex.z * x + p->ey.z * y + p->ez.z * z);
}

static void gq(const GPose *p, float x0, float y0, float x1, float y1, float z, uint32_t c, float lit)
{
	quad(gw(p, x0, y0, z), gw(p, x1, y0, z), gw(p, x1, y1, z), gw(p, x0, y1, z), c, lit);
}

static GKey glerp(GKey a, GKey b, float k)
{
	GKey r;
	r.o = v3(a.o.x + (b.o.x - a.o.x) * k, a.o.y + (b.o.y - a.o.y) * k, a.o.z + (b.o.z - a.o.z) * k);
	r.ex = v3(a.ex.x + (b.ex.x - a.ex.x) * k, a.ex.y + (b.ex.y - a.ex.y) * k, a.ex.z + (b.ex.z - a.ex.z) * k);
	r.ez = v3(a.ez.x + (b.ez.x - a.ez.x) * k, a.ez.y + (b.ez.y - a.ez.y) * k, a.ez.z + (b.ez.z - a.ez.z) * k);
	return r;
}

// Vetor da câmera: r à direita, u para cima, f para frente.
static V3 cam_w(float r, float u, float f)
{
	const V3 R = v3(rm.cy, 0, -rm.sy), U = v3(-rm.sy * rm.sp, rm.cp, -rm.cy * rm.sp), F = v3(rm.sy * rm.cp, rm.sp, rm.cy * rm.cp);
	return v3(R.x * r + U.x * u + F.x * f, R.y * r + U.y * u + F.y * f, R.z * r + U.z * u + F.z * f);
}

static GKey gk_cam(V3 o, V3 ex, V3 ez)
{
	const V3 w = cam_w(o.x, o.y, o.z);
	return (GKey){ v3(rm.ex + w.x, rm.ey + w.y, rm.ez + w.z), cam_w(ex.x, ex.y, ex.z), cam_w(ez.x, ez.y, ez.z) };
}

static GKey gk_stand(void) { return (GKey){ v3(GX, 0.42f, GZ), v3(0, 1, -0.07f), v3(0, 0.07f, 1) }; }

// Na mão: corpo embaixo à direita, braço para a frente e para a esquerda, a frente da guitarra virada para o rosto.
static GKey gk_held(void)
{
	const float s = rm.gstrum, sw = 0.006f * sinf((float)rm.frame * 0.05f);
	return gk_cam(v3(0.30f, -0.30f - 0.02f * s + sw, 0.62f - 0.03f * s), v3(-0.85f + 0.05f * s, 0.30f, 0.45f), v3(0, 0.8f, -0.6f));
}

// Erguida na frente do rosto, girando em torno do braço (verificando).
static GKey gk_inspect(float theta)
{
	const V3 ex = unit3(v3(-0.5f, 0.8f, 0.1f)), e0 = v3(0, 0, -1), x = cross3(ex, e0);
	const V3 ez = v3(e0.x * cosf(theta) + x.x * sinf(theta), e0.y * cosf(theta) + x.y * sinf(theta), e0.z * cosf(theta) + x.z * sinf(theta));
	return gk_cam(v3(0.10f, -0.20f, 0.85f), ex, ez);
}

static GKey guitar_key(void)
{
	const float t = rm.gt;
	if (rm.gmode == G_TAKE)
		return glerp(gk_stand(), gk_held(), sstep((t - 45.0f) / 60.0f));
	if (rm.gmode == G_PLAY)
		return gk_held();
	if (rm.gmode == G_PUT) {
		if (t < 120.0f)
			return glerp(gk_held(), gk_inspect(2.0f * PI_F * sstep((t - 50.0f) / 70.0f)), sstep(t / 50.0f));
		return glerp(gk_inspect(0.0f), gk_stand(), sstep((t - 120.0f) / 65.0f));
	}
	return gk_stand();
}

static uint32_t guitar_lights(void)
{
	const float t = rm.gt;
	if (rm.gmode == G_PLAY)
		return rm.gheld;
	if (rm.gmode == G_TAKE && t >= 125.0f)
		return t < 190.0f ? 1u << ((int)((t - 125.0f) / 13.0f) % 5) : 31u; // testa os 5 botões e acende todos
	if (rm.gmode == G_PUT && t >= 55.0f && t < 120.0f)
		return 1u << ((int)((t - 55.0f) / 13.0f) % 5);
	return 0;
}

static void draw_guitar(const GPose *p, uint32_t lights)
{
	static const float bx[9] = { 0.0f, 0.03f, 0.10f, 0.17f, 0.22f, 0.27f, 0.33f, 0.38f, 0.42f };
	static const float bhs[5][9] = { { 0.10f, 0.15f, 0.175f, 0.16f, 0.125f, 0.13f, 0.15f, 0.14f, 0.08f }, { 0.09f, 0.14f, 0.165f, 0.175f, 0.175f, 0.165f, 0.155f, 0.13f, 0.08f },
		{ 0.05f, 0.18f, 0.115f, 0.18f, 0.115f, 0.18f, 0.115f, 0.15f, 0.07f }, { 0.19f, 0.19f, 0.18f, 0.17f, 0.15f, 0.14f, 0.125f, 0.11f, 0.07f },
		{ 0.03f, 0.15f, 0.12f, 0.19f, 0.12f, 0.19f, 0.12f, 0.15f, 0.07f } };
	const float *const bh = bhs[gshape];
	static const uint32_t fret_col[5] = { 0xFF3DD14B, 0xFFF0383F, 0xFFFFD92E, 0xFF2F8BFF, 0xFFFF8C1A };
	const float zf = 0.022f, zb = -0.022f;
	const V3 to_eye = v3(rm.ex - p->o.x, rm.ey - p->o.y, rm.ez - p->o.z);
	const bool facing = to_eye.x * p->ez.x + to_eye.y * p->ez.y + to_eye.z * p->ez.z > 0.0f;
	const uint32_t body = gskins[gskin][0], edge = gskins[gskin][1], back = gskins[gskin][2];
	for (int pass = 0; pass < 3; pass++) { // do fundo para a frente: verso, bordas, frente (ou o contrário)
		const int what = facing ? pass : 2 - pass;
		for (int i = 0; i < 8; i++) {
			if (what == 0)
				quad(gw(p, bx[i], bh[i], zb), gw(p, bx[i + 1], bh[i + 1], zb), gw(p, bx[i + 1], -bh[i + 1], zb), gw(p, bx[i], -bh[i], zb), back, 1.0f);
			else if (what == 1) {
				quad(gw(p, bx[i], bh[i], zb), gw(p, bx[i + 1], bh[i + 1], zb), gw(p, bx[i + 1], bh[i + 1], zf), gw(p, bx[i], bh[i], zf), edge, 1.0f);
				quad(gw(p, bx[i], -bh[i], zb), gw(p, bx[i + 1], -bh[i + 1], zb), gw(p, bx[i + 1], -bh[i + 1], zf), gw(p, bx[i], -bh[i], zf), edge, 1.0f);
			} else
				quad(gw(p, bx[i], bh[i], zf), gw(p, bx[i + 1], bh[i + 1], zf), gw(p, bx[i + 1], -bh[i + 1], zf), gw(p, bx[i], -bh[i], zf),
					i < 3 ? body : shade(body, 1.08f), 1.0f);
		}
	}
	// Braço e cabeça.
	if (!facing) {
		quad(gw(p, 0.40f, 0.026f, 0.0f), gw(p, 0.76f, 0.021f, 0.0f), gw(p, 0.76f, -0.021f, 0.0f), gw(p, 0.40f, -0.026f, 0.0f), 0xFF8A5A2B, 1.0f);
		quad(gw(p, 0.76f, 0.026f, 0.0f), gw(p, 0.88f, 0.034f, 0.0f), gw(p, 0.88f, -0.034f, 0.0f), gw(p, 0.76f, -0.026f, 0.0f), 0xFF22222A, 1.0f);
		return;
	}
	quad(gw(p, 0.40f, 0.026f, 0.030f), gw(p, 0.76f, 0.021f, 0.030f), gw(p, 0.76f, -0.021f, 0.030f), gw(p, 0.40f, -0.026f, 0.030f), 0xFF3B2314, 1.0f);
	quad(gw(p, 0.76f, 0.026f, 0.030f), gw(p, 0.88f, 0.034f, 0.030f), gw(p, 0.88f, -0.034f, 0.030f), gw(p, 0.76f, -0.026f, 0.030f), 0xFF22222A, 1.0f);
	for (int j = 0; j < 3; j++) { // tarraxas
		const float x = 0.785f + 0.03f * (float)j;
		ribbon(gw(p, x, 0.030f, 0.034f), gw(p, x, 0.046f, 0.034f), 0.007f, 0xFFC9CCD4, 1.0f);
		ribbon(gw(p, x, -0.030f, 0.034f), gw(p, x, -0.046f, 0.034f), 0.007f, 0xFFC9CCD4, 1.0f);
	}
	// Corpo: escudo, captadores, ponte e knobs.
	gq(p, 0.09f, -0.10f, 0.31f, 0.10f, zf + 0.001f, 0xFF16161A, 1.0f);
	gq(p, 0.265f, -0.06f, 0.295f, 0.06f, zf + 0.003f, 0xFFC9CCD4, 1.0f);
	gq(p, 0.195f, -0.06f, 0.225f, 0.06f, zf + 0.003f, 0xFFC9CCD4, 1.0f);
	gq(p, 0.100f, -0.068f, 0.120f, 0.068f, zf + 0.004f, 0xFF9A9DA6, 1.0f);
	gq(p, 0.040f, 0.085f, 0.068f, 0.113f, zf + 0.004f, 0xFFE8E8EE, 1.0f);
	gq(p, 0.040f, 0.120f, 0.068f, 0.148f, zf + 0.004f, 0xFFE8E8EE, 1.0f);
	// Botões coloridos do braço: acendem quando apertados.
	for (int i = 0; i < 5; i++) {
		const float xc = 0.455f + 0.058f * (float)i;
		const bool on = (lights >> i & 1u) != 0;
		if (on)
			gq(p, xc - 0.020f, -0.030f, xc + 0.020f, 0.030f, 0.037f, shade(fret_col[i], 1.7f), -1.0f);
		gq(p, xc - 0.011f, -0.021f, xc + 0.011f, 0.021f, 0.039f, on ? shade(fret_col[i], 1.5f) : shade(fret_col[i], 0.5f), on ? -1.0f : 1.0f);
	}
	// Cordas.
	for (int k = 0; k < 6; k++) {
		const float f = (float)k - 2.5f;
		ribbon(gw(p, 0.11f, f * 0.022f, zf + 0.008f), gw(p, 0.76f, f * 0.008f, 0.034f), 0.0012f, 0xFFD8DAE2, 1.0f);
	}
}

static void obj_gstand(void)
{
	const uint32_t metal = 0xFF2A2C32;
	ribbon(v3(GX, 0.46f, GZ + 0.04f), v3(GX - 0.22f, 0.0f, GZ + 0.22f), 0.014f, metal, 1.0f);
	ribbon(v3(GX, 0.46f, GZ + 0.04f), v3(GX + 0.22f, 0.0f, GZ + 0.22f), 0.014f, metal, 1.0f);
	ribbon(v3(GX, 0.46f, GZ + 0.04f), v3(GX, 0.0f, GZ - 0.14f), 0.014f, metal, 1.0f);
	ribbon(v3(GX - 0.09f, 0.49f, GZ + 0.07f), v3(GX + 0.09f, 0.49f, GZ + 0.07f), 0.016f, 0xFF4A3A2A, 1.0f);
	if (rm.gmode == G_IDLE) {
		const GPose p = gmake(gk_stand());
		draw_guitar(&p, 0);
	}
}

// Na mão ou subindo/descendo do suporte: por cima de tudo.
static void draw_guitar_front(void)
{
	if (rm.gmode == G_IDLE)
		return;
	const GPose p = gmake(guitar_key());
	draw_guitar(&p, guitar_lights());
}

static float ang_lerp(float a, float b, float k)
{
	float d = b - a;
	while (d > PI_F)
		d -= 2.0f * PI_F;
	while (d < -PI_F)
		d += 2.0f * PI_F;
	return a + d * k;
}

static void gcam(float x1, float z1, float yaw1, float pitch1, float k)
{
	rm.x = rm.seq_x0 + (x1 - rm.seq_x0) * k;
	rm.z = rm.seq_z0 + (z1 - rm.seq_z0) * k;
	rm.yaw = ang_lerp(rm.seq_yaw0, yaw1, k);
	rm.pitch = rm.seq_pitch0 + (pitch1 - rm.seq_pitch0) * k;
}

static void begin_gseq(int mode)
{
	rm.gmode = mode;
	rm.gt = 0.0f;
	rm.gstrum = 0.0f;
	rm.gready = false;
	rm.seq_x0 = rm.x;
	rm.seq_z0 = rm.z;
	rm.seq_yaw0 = rm.yaw;
	rm.seq_pitch0 = rm.pitch;
	if (mode == G_TAKE) {
		rm.needle = false;
		rm.cue = false;
		rm.playing = false;
		rm.started = true; // o app desliga a TV e pausa a música
	}
}

static void update_gseq(void)
{
	rm.gt += 1.0f;
	rm.gstrum *= 0.86f;
	const float t = rm.gt;
	if (rm.gmode == G_TAKE) {
		if (t < 45.0f) {
			gcam(G_SX, G_SZ, PI_F, -0.40f, sstep(t / 45.0f));
		} else {
			rm.seq_x0 = G_SX, rm.seq_z0 = G_SZ, rm.seq_yaw0 = PI_F, rm.seq_pitch0 = -0.40f; // agora vira para o quarto
			gcam(G_SX, G_SZ, 0.40f, -0.12f, sstep((t - 45.0f) / 80.0f));
		}
		if (t == 50.0f)
			sfx_play(SFX_PICK);
		if (t == 130.0f || t == 150.0f || t == 170.0f) { // palhetadas de teste
			rm.gstrum = 1.0f;
			sfx_play(SFX_PICK);
		}
		if (t >= G_TAKE_END) {
			rm.gmode = G_PLAY;
			rm.gready = true;
			rm.x = G_SX, rm.z = G_SZ, rm.yaw = 0.40f, rm.pitch = -0.12f;
		}
	} else if (rm.gmode == G_PLAY) {
		return;
	} else if (rm.gmode == G_PUT) {
		gcam(G_SX, G_SZ, PI_F, -0.40f, sstep(t / 50.0f));
		if (t == 125.0f)
			sfx_play(SFX_PICK);
		if (t == 185.0f)
			sfx_play(SFX_DROP);
		if (t >= G_PUT_END) {
			rm.gmode = G_IDLE;
			rm.x = G_SX, rm.z = G_SZ, rm.yaw = PI_F, rm.pitch = -0.40f;
		}
	}
	if (rm.yaw > PI_F)
		rm.yaw -= 2.0f * PI_F;
	else if (rm.yaw < -PI_F)
		rm.yaw += 2.0f * PI_F;
}

bool room_guitar_ready(void)
{
	const bool r = rm.gready;
	rm.gready = false;
	return r;
}

void room_guitar_put(void)
{
	if (rm.open && rm.gmode != G_PUT)
		begin_gseq(G_PUT);
}

void room_set_guitar(uint32_t held, bool strum)
{
	rm.gheld = held & 31u;
	if (strum)
		rm.gstrum = 1.0f;
}

// Rádio: A olhando para ele leva a câmera (abaixada) até o aparelho; o app liga os controles do modo rádio (volume,
// sintonia, banda, A ouvir/pausar) e a mão gira o botão. B volta.
#define R_X (-1.5f)
#define R_Z 0.92f
#define R_CROUCH 0.55f

static float rtx = R_X, rtz = R_Z, ryaw, rpitch = -0.36f, rcrouch = R_CROUCH; // v45: destino da câmera do rádio
static bool rcar; // rádio do carro (garagem)

static void begin_rseq_at(float x, float z, float yaw, float pitch, float crouch, bool car)
{
	rtx = x, rtz = z, ryaw = yaw, rpitch = pitch, rcrouch = crouch, rcar = car;
	rm.rmode = R_IN;
	rm.rt = 0.0f;
	rm.ox = rm.x, rm.oz = rm.z, rm.oyaw = rm.yaw, rm.opitch = rm.pitch;
	rm.seq_x0 = rm.x, rm.seq_z0 = rm.z, rm.seq_yaw0 = rm.yaw, rm.seq_pitch0 = rm.pitch;
	rm.needle = false;
	rm.cue = false;
	rm.playing = false;
	rm.started = true; // o app desliga a TV e pausa a música
	rm.rhand = 0.0f;
	rm.rtouch_t = 0.0f;
	sfx_play(SFX_PICK);
}

static void begin_rseq(void) { begin_rseq_at(R_X, R_Z, 0.0f, -0.36f, R_CROUCH, false); }

static void update_rseq(const RoomPad *p)
{
	rm.rt += 1.0f;
	if (rm.rtouch > 0) {
		rm.rtouch_t = 22.0f;
		rm.rlast = rm.rtouch;
	} else if (rm.rtouch_t > 0.0f) {
		rm.rtouch_t -= 1.0f;
	}
	rm.rhand += clampf((rm.rtouch_t > 0.0f ? 1.0f : 0.0f) - rm.rhand, -0.07f, 0.12f);
	if (rm.rmode == R_IN) {
		const float k = sstep(rm.rt / 45.0f);
		gcam(rtx, rtz, ryaw, rpitch, k);
		rm.crouch = rcrouch * k;
		if (rm.rt >= 45.0f) {
			rm.rmode = R_VIEW;
			rm.ropened = true;
		}
	} else if (rm.rmode == R_VIEW) {
		if (p->menu) {
			rm.rmode = R_OUT;
			rm.rt = 0.0f;
			rm.seq_x0 = rm.x, rm.seq_z0 = rm.z, rm.seq_yaw0 = rm.yaw, rm.seq_pitch0 = rm.pitch;
			sfx_play(SFX_PICK);
		}
	} else {
		const float k = sstep(rm.rt / 40.0f);
		gcam(rm.ox, rm.oz, rm.oyaw, rm.opitch, k);
		rm.crouch = rcrouch * (1.0f - k);
		if (rm.rt >= 40.0f) {
			rm.rmode = R_NONE;
			rm.crouch = 0.0f;
		}
	}
	if (rm.yaw > PI_F)
		rm.yaw -= 2.0f * PI_F;
	else if (rm.yaw < -PI_F)
		rm.yaw += 2.0f * PI_F;
}

bool room_radio_active(void) { return rm.open && rm.rmode == R_VIEW; }

bool room_radio_opened(void)
{
	const bool r = rm.ropened;
	rm.ropened = false;
	return r;
}

void room_set_radio(const char *name, const char *info, int volume, float tune, bool on, bool searching, int index, int count, int touch)
{
	snprintf(rm.rname, sizeof rm.rname, "%s", name ? name : "");
	snprintf(rm.rinfo, sizeof rm.rinfo, "%s", info ? info : "");
	rm.rvol = volume < 0 ? 0 : (volume > 100 ? 100 : volume);
	rm.rtune = tune;
	rm.ron = on;
	rm.rsearch = searching;
	rm.ridx = index;
	rm.rcount = count;
	rm.rtouch = touch;
}

// A mão chega ao botão que está sendo girado (volume ou sintonia) e some quando o jogador solta.
static void draw_radio_hand(void)
{
	if (rm.rmode == R_NONE || rm.rhand < 0.02f || rcar)
		return;
	const float kx = rm.rlast == 1 ? RKX_VOL : RKX_TUNE;
	const V3 target = v3(kx + 0.030f, RKY + 0.002f * sinf((float)rm.frame * 0.7f), RZF - 0.024f);
	const V3 home = v3(target.x + 0.22f, target.y - 0.12f, target.z - 0.16f);
	const float k = sstep(rm.rhand);
	const V3 g = v3(home.x + (target.x - home.x) * k, home.y + (target.y - home.y) * k, home.z + (target.z - home.z) * k);
	hand_thumb(g, 1.0f);
	hand_front_dir(g, 1.0f, v3(0.50f, -0.55f, -0.70f));
}

static void draw_radio_panel(float w, float h)
{
	const float pw = w * 0.66f, px = (w - pw) * 0.5f, py = h * 0.035f, ph = h * 0.30f;
	char s[96];
	ui_rect(px + 4, py + 6, pw, ph, 0x60000000);
	ui_gradient(px, py, pw, ph, 0xF0222A36, 0xF010141A);
	ui_rect(px, py, pw, 2, 0xFF7FD8FF);
	snprintf(s, sizeof s, "FM  STEREO     %s", rm.rsearch ? "SINTONIZANDO" : (rm.ron ? "NO AR" : "AGUARDANDO"));
	ui_text(px + 20, py + ph * 0.07f, 1, 0xFF7FD8FF, s);
	if (rm.rcount > 0) {
		snprintf(s, sizeof s, "CANAL %02d/%02d", rm.ridx + 1, rm.rcount);
		ui_text(px + pw - 20 - 10.0f * (float)strlen(s), py + ph * 0.07f, 1, 0xFF7FD8FF, s);
	}
	ui_text_center(w * 0.5f, py + ph * 0.20f, 2, 0xFFFFFFFF, rm.rcount > 0 ? rm.rname : "SEM RÁDIOS");
	ui_text_center(w * 0.5f, py + ph * 0.38f, 1, 0xFFB8C0CC, rm.rinfo);
	// sintonia: escala 88 a 108 MHz com a agulha
	const float sx = px + 30, sw = pw - 60, by = py + ph * 0.60f;
	snprintf(s, sizeof s, "SINTONIA  %.1f MHz", 88.0f + 20.0f * clampf(rm.rtune, 0.0f, 1.0f));
	ui_text(sx, by - 22, 1, rm.rlast == 2 && rm.rtouch_t > 0 ? 0xFFFFFFFF : 0xFF7FD8FF, s);
	ui_rect(sx, by, sw, 2, 0xC0D7D7D7);
	for (int i = 0; i <= 20; i++)
		ui_rect(sx + sw * (float)i / 20.0f - 1, by, 2, i % 4 == 0 ? 14.0f : 8.0f, 0xA0D7D7D7);
	ui_rect(sx + sw * clampf(rm.rtune, 0.0f, 1.0f) - 2, by - 6, 4, 26, 0xFFFF3A3A);
	// volume
	const float vy = py + ph * 0.84f;
	snprintf(s, sizeof s, "VOLUME  %d%%", rm.rvol);
	ui_text(sx, vy - 6, 1, rm.rlast == 1 && rm.rtouch_t > 0 ? 0xFFFFFFFF : 0xFF7FD8FF, s);
	ui_rect(sx + 150, vy, sw - 150, 8, 0xFF282828);
	ui_rect(sx + 150, vy, (sw - 150) * (float)rm.rvol / 100.0f, 8, 0xFF7FD8FF);
	ui_text_center(w * 0.5f, h - 34, 1, 0xFFD1D1D1, "Esq/Dir sintonizar   Cima/Baixo volume   LB/RB banda   A ouvir/pausar   B voltar");
}

typedef struct {
	float x, z;
	void (*draw)(void);
} Furniture;

#define FURN_COUNT 9

#define BOX_X 0.0f
#define BOX_Z (-0.2f)
static void obj_boxes(void)
{
	const int n = shop_boxes() > 3 ? 3 : shop_boxes();
	for (int i = 0; i < n; i++) { // empilhadas
		const float y = 0.2f * (float)i, r = 0.19f - 0.025f * (float)i;
		box(BOX_X - r, y, BOX_Z - r, BOX_X + r, y + 0.2f, BOX_Z + r, 0xFFB08450, 1);
		box(BOX_X - 0.03f, y + 0.2f, BOX_Z - r, BOX_X + 0.03f, y + 0.202f, BOX_Z + r, 0xFFE0C890, 1);
	}
}

static void pbox(float x, float x0, float y0, float z0, float x1, float y1, float z1, uint32_t c)
{
	const float a = x + (float)pet_face * x0, b = x + (float)pet_face * x1;
	box(fminf(a, b), y0, z0, fmaxf(a, b), y1, z1, c, 1);
}

static void obj_cat(void)
{
	const float x = cat_x, z = cat_z, tail = 0.03f * sinf((float)rm.frame * 0.08f);
	const float low = pet_dip == 2 ? 0.045f : 0.0f, dip = pet_dip == 1 ? 0.07f : 0.0f;
	const uint32_t fur = 0xFFE08830, dark = 0xFF8A4A18, light = 0xFFF2D9A8;
	for (int i = 0; i < 4; i++) {
		const float px = i & 1 ? 0.05f : -0.08f, pz = z + (i & 2 ? 0.03f : -0.06f);
		pbox(x, px, 0.0f, pz, px + 0.03f, 0.07f - low, pz + 0.03f, i & 1 ? light : dark);
	}
	pbox(x, -0.1f, 0.07f - low, z - 0.065f, 0.09f, 0.17f - low, z + 0.065f, fur);
	pbox(x, -0.1f, 0.075f - low, z - 0.01f, 0.09f, 0.168f - low, z + 0.067f, 0xFFC86E20); // listras
	pbox(x, -0.15f, 0.15f - low, z - 0.012f + tail, -0.1f, 0.29f - low * 2.0f, z + 0.012f + tail, dark);
	pbox(x, 0.07f, 0.13f - dip - low, z - 0.055f, 0.17f, 0.24f - dip - low, z + 0.055f, fur);
	pbox(x, 0.09f, 0.24f - dip - low, z - 0.05f, 0.12f, 0.275f - dip - low, z - 0.02f, dark);
	pbox(x, 0.09f, 0.24f - dip - low, z + 0.02f, 0.12f, 0.275f - dip - low, z + 0.05f, dark);
	pbox(x, 0.17f, 0.17f - dip - low, z - 0.015f, 0.185f, 0.2f - dip - low, z + 0.015f, 0xFFE89090); // focinho
	pbox(x, 0.168f, 0.2f - dip - low, z - 0.04f, 0.176f, 0.222f - dip - low, z - 0.02f, 0xFF40D060); // olhos
	pbox(x, 0.168f, 0.2f - dip - low, z + 0.02f, 0.176f, 0.222f - dip - low, z + 0.04f, 0xFF40D060);
}

static void obj_dog(void)
{
	const float x = cat_x, z = cat_z, wag = 0.045f * sinf((float)rm.frame * (pet_dip == 1 || pet_t > 0 ? 0.45f : 0.2f));
	const float low = pet_dip == 2 ? 0.07f : 0.0f, dip = pet_dip == 1 ? 0.11f : 0.0f;
	const uint32_t fur = 0xFFC8A060, dark = 0xFF7A5430, snout = 0xFFEAD2A2;
	for (int i = 0; i < 4; i++) {
		const float px = i & 1 ? 0.07f : -0.15f, pz = z + (i & 2 ? 0.02f : -0.06f);
		pbox(x, px, 0.0f, pz, px + 0.05f, 0.14f - low, pz + 0.05f, i & 1 ? snout : dark);
	}
	pbox(x, -0.17f, 0.14f - low, z - 0.075f, 0.14f, 0.27f - low, z + 0.075f, fur);
	pbox(x, -0.17f, 0.14f - low, z - 0.075f, 0.14f, 0.165f - low, z + 0.075f, snout);
	pbox(x, -0.26f, 0.2f - low * 0.5f, z - 0.015f + wag, -0.17f, 0.215f - low * 0.5f, z + 0.015f + wag, dark); // rabo
	pbox(x, -0.26f, 0.215f - low * 0.5f, z - 0.015f + wag, -0.245f, 0.3f - low * 0.5f, z + 0.015f + wag, dark);
	pbox(x, 0.11f, 0.22f - dip - low, z - 0.06f, 0.24f, 0.36f - dip - low, z + 0.06f, fur); // cabeça
	pbox(x, 0.24f, 0.22f - dip - low, z - 0.035f, 0.33f, 0.295f - dip - low, z + 0.035f, snout); // focinho
	pbox(x, 0.33f, 0.26f - dip - low, z - 0.016f, 0.345f, 0.285f - dip - low, z + 0.016f, 0xFF111111); // nariz
	pbox(x, 0.14f, 0.2f - dip - low, z - 0.085f, 0.19f, 0.33f - dip - low, z - 0.06f, dark); // orelhas caídas
	pbox(x, 0.14f, 0.2f - dip - low, z + 0.06f, 0.19f, 0.33f - dip - low, z + 0.085f, dark);
	pbox(x, 0.225f, 0.3f - dip - low, z - 0.062f, 0.24f, 0.325f - dip - low, z - 0.04f, 0xFF111111); // olhos
	pbox(x, 0.225f, 0.3f - dip - low, z + 0.04f, 0.24f, 0.325f - dip - low, z + 0.062f, 0xFF111111);
	pbox(x, 0.115f, 0.19f - dip * 0.5f - low, z - 0.079f, 0.135f, 0.27f - dip * 0.5f - low, z + 0.079f, 0xFFD03030); // coleira
}

static void obj_pet(void)
{
	if (pet_gone)
		return;
	if (pet_kind)
		obj_dog();
	else
		obj_cat();
}

static void obj_bowl(void)
{
	const uint32_t rim = pet_kind ? 0xFF2A6AD0 : 0xFFD03030;
	tube_y(BOWL_X, BOWL_Z, 0.065f, 0.095f, 0.0f, 0.055f, rim, 14, 1.0f);
	disc(v3(BOWL_X, 0.0555f, BOWL_Z), v3(0.082f, 0, 0), v3(0, 0, 0.082f), bowl_food > 0 ? 0xFF3A2410 : 0xFF481010, 1.0f);
	if (bowl_food > 0)
		disc(v3(BOWL_X, 0.058f + 0.012f * (float)bowl_food / 480.0f, BOWL_Z), v3(0.075f, 0, 0), v3(0, 0, 0.075f), 0xFF9A6A30, 1.0f);
	box(BOWL_X - 0.04f, 0.0f, BOWL_Z + 0.115f, BOWL_X + 0.04f, 0.004f, BOWL_Z + 0.135f, 0xFFE8E8EE, 1); // plaquinha
	for (int i = 0; i < 3; i++) {
		if (!mess[i].used)
			continue;
		const float mx = mess[i].x, mz = mess[i].z;
		if (mess[i].kind == 0) {
			disc(v3(mx, 0.003f, mz), v3(0.1f, 0, 0), v3(0, 0, 0.075f), 0xFFD8CC40, 1.0f);
			disc(v3(mx + 0.02f, 0.0035f, mz + 0.01f), v3(0.05f, 0, 0), v3(0, 0, 0.04f), 0xFFEEE070, 1.0f);
		} else {
			box(mx - 0.055f, 0.0f, mz - 0.045f, mx + 0.055f, 0.034f, mz + 0.045f, 0xFF4A2C14, 1);
			box(mx - 0.038f, 0.034f, mz - 0.032f, mx + 0.038f, 0.064f, mz + 0.032f, 0xFF5A3A1E, 1);
			box(mx - 0.02f, 0.064f, mz - 0.016f, mx + 0.02f, 0.088f, mz + 0.016f, 0xFF4A2C14, 1);
		}
	}
}

static void draw_furniture(void)
{
	Furniture f[FURN_COUNT + 3] = { { 1.675f, -0.65f, obj_bed }, { 0.6f, 1.5f, obj_desk }, { 0.6f, 0.85f, obj_chair }, { -1.42f, -1.5f, obj_wardrobe },
		{ -2.0f, 0.85f, obj_shelf }, { -1.5f, 1.65f, obj_amp }, { 0.975f, -1.55f, obj_nightstand }, { 1.95f, 1.25f, obj_tv }, { GX, GZ, obj_gstand },
		{ BOX_X, BOX_Z, obj_boxes },
		{ cat_x, cat_z, obj_pet }, { BOWL_X, BOWL_Z, obj_bowl } };
	float d[FURN_COUNT + 3];
	for (int i = 0; i < FURN_COUNT + 3; i++)
		d[i] = (f[i].x - rm.ex) * (f[i].x - rm.ex) + (f[i].z - rm.ez) * (f[i].z - rm.ez);
	for (int i = 0; i < FURN_COUNT + 3; i++) { // do mais longe ao mais perto
		int far = i;
		for (int j = i + 1; j < FURN_COUNT + 3; j++)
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
}


// Objetos que o jogador pode mudar de lugar.
enum { ITEM_MUG, ITEM_CASES, ITEM_PAD, ITEM_GB, ITEM_PLUSH, ITEMS };

static void obj_gameboy(void)
{
	const float Y = DESK_Y, x = 0.62f, z = 1.58f, t = Y + 0.0252f;
	box(x - 0.045f, Y, z - 0.07f, x + 0.045f, Y + 0.025f, z + 0.07f, 0xFFB9B7B0, 1);
	if (rm.ey < t)
		return;
	quad(v3(x - 0.034f, t, z + 0.06f), v3(x + 0.034f, t, z + 0.06f), v3(x + 0.034f, t, z + 0.002f), v3(x - 0.034f, t, z + 0.002f), 0xFF55565E, 1.0f);
	quad(v3(x - 0.025f, t + 0.0002f, z + 0.052f), v3(x + 0.025f, t + 0.0002f, z + 0.052f), v3(x + 0.025f, t + 0.0002f, z + 0.01f), v3(x - 0.025f, t + 0.0002f, z + 0.01f), 0xFF9BBC0F, -1.0f);
	disc(v3(x - 0.022f, t, z - 0.03f), v3(0.012f, 0, 0), v3(0, 0, 0.012f), 0xFF222226, 1.0f);
	disc(v3(x + 0.016f, t, z - 0.035f), v3(0.008f, 0, 0), v3(0, 0, 0.008f), 0xFF8A1E50, 1.0f);
	disc(v3(x + 0.032f, t, z - 0.022f), v3(0.008f, 0, 0), v3(0, 0, 0.008f), 0xFF8A1E50, 1.0f);
}

// Pelúcia original: um fantasminha. Modelado na altura da mesa; a frente é +z.
static void obj_plush(void)
{
	const float Y = DESK_Y, x = -2.0f, z = 1.32f;
	tube_y(x, z, 0.065f, 0.052f, Y, Y + 0.07f, 0xFF9C86D8, 12, 1.0f);
	tube_y(x, z, 0.052f, 0.040f, Y + 0.07f, Y + 0.12f, 0xFFAC98E4, 12, 1.0f);
	tube_y(x, z, 0.040f, 0.012f, Y + 0.12f, Y + 0.147f, 0xFFBCAAEE, 12, 1.0f);
	if (rm.ez < z + 0.05f)
		return;
	for (int i = -1; i <= 1; i += 2) {
		disc(v3(x + 0.019f * (float)i, Y + 0.095f, z + 0.051f), v3(0.009f, 0, 0), v3(0, 0.012f, 0), 0xFF15101E, -1.0f);
		disc(v3(x + 0.033f * (float)i, Y + 0.072f, z + 0.054f), v3(0.009f, 0, 0), v3(0, 0.005f, 0), 0xFFF08AA8, 1.0f);
	}
}
#ifndef ROOM_SAVE_PATH
#define ROOM_SAVE_PATH "game:/xplayer_quarto.dat"
#endif

static const struct {
	float x0, x1, z0, z1, y;
} surf_top[SURFS] = { { -0.2f, 1.4f, 1.2f, 1.75f, DESK_Y }, { 0.788f, 1.162f, -1.74f, -1.342f, 0.575f }, { -2.2f, -1.82f, 0.17f, 1.53f, 1.03f } };

// Coisas fixas em cima dos móveis: {apoio, x0, x1, z0, z1}.
static const float keep[6][5] = { { SURF_DESK, 0.16f, 0.47f, 1.39f, 1.67f }, { SURF_DESK, 1.23f, 1.37f, 1.55f, 1.69f },
	{ SURF_NIGHT, 0.90f, 1.05f, -1.64f, -1.48f }, { SURF_NIGHT, 0.83f, 0.93f, -1.46f, -1.41f },
	{ SURF_SHELF, -2.2f, -1.83f, 0.62f, 1.08f }, { SURF_SHELF, -2.14f, -2.02f, 0.26f, 0.58f } };

static const struct {
	const char *name;
	float hx, hz, radius;
	void (*draw)(void);
} item_def[ITEMS] = { { "a caneca", -0.04f, 1.50f, 0.048f, obj_mug }, { "os estojos de jogo", 1.097f, 1.455f, 0.095f, obj_cases },
	{ "o controle", 0.83f, 1.36f, 0.095f, obj_pad },
	{ "o Game Boy", 0.62f, 1.58f, 0.075f, obj_gameboy }, { "o fantasminha", -2.0f, 1.32f, 0.066f, obj_plush } };

typedef struct {
	float x, y, z, rot;
} Place;

static Place place[ITEMS], hold_place;
static int held_item, aim_item;
static bool hold_ok;

static int surface_of(const Place *p)
{
	for (int i = 0; i < SURFS; i++)
		if (fabsf(p->y - surf_top[i].y) < 0.005f && p->x >= surf_top[i].x0 && p->x <= surf_top[i].x1 && p->z >= surf_top[i].z0 && p->z <= surf_top[i].z1)
			return i;
	return -1;
}

// Cabe ali: inteiro sobre o móvel, sem entrar nas coisas fixas nem em outro objeto.
static bool deco_hits(int surface, float x, float z, float r);
static bool fits(int item, int surface, float x, float z)
{
	const float r = item_def[item].radius;
	if (x - r < surf_top[surface].x0 || x + r > surf_top[surface].x1 || z - r < surf_top[surface].z0 || z + r > surf_top[surface].z1)
		return false;
	if (deco_hits(surface, x, z, r))
		return false;
	for (int i = 0; i < 6; i++) {
		if ((int)keep[i][0] != surface)
			continue;
		const float dx = x - clampf(x, keep[i][1], keep[i][2]), dz = z - clampf(z, keep[i][3], keep[i][4]);
		if (dx * dx + dz * dz < r * r * 0.8f)
			return false;
	}
	for (int i = 0; i < ITEMS; i++) {
		if (i == item || surface_of(&place[i]) != surface)
			continue;
		const float dx = x - place[i].x, dz = z - place[i].z, d = (r + item_def[i].radius) * 0.9f;
		if (dx * dx + dz * dz < d * d)
			return false;
	}
	return true;
}

static void items_save(void)
{
	FILE *const f = fopen(ROOM_SAVE_PATH, "w");
	bool ok = f != NULL;
	if (f) { // milímetros e milirradianos, em inteiros
		for (int i = 0; i < ITEMS; i++)
			ok = fprintf(f, "%d %d %d %d %d\n", i, (int)(place[i].x * 1000.0f), (int)(place[i].y * 1000.0f),
				(int)(place[i].z * 1000.0f), (int)(place[i].rot * 1000.0f)) > 0 && ok;
		ok = fclose(f) == 0 && ok;
	}
	xsdk_log_write("%s: room: salvar objetos", ok ? "PASS" : "FAIL");
}

static void items_load(void)
{
	for (int i = 0; i < ITEMS; i++)
		place[i] = (Place){ item_def[i].hx, i == ITEM_PLUSH ? 1.03f : DESK_Y, item_def[i].hz, i == ITEM_PLUSH ? 1.5708f : 0.0f };
	held_item = aim_item = -1;
	FILE *const f = fopen(ROOM_SAVE_PATH, "r");
	if (!f)
		return;
	char line[80];
	while (fgets(line, sizeof line, f)) {
		int i, x, y, z, rot;
		if (sscanf(line, "%d %d %d %d %d", &i, &x, &y, &z, &rot) != 5 || i < 0 || i >= ITEMS)
			continue;
		const Place p = { (float)x * 0.001f, (float)y * 0.001f, (float)z * 0.001f, (float)rot * 0.001f };
		if (surface_of(&p) >= 0) // linha estragada: fica no lugar original
			place[i] = p;
	}
	fclose(f);
}

#ifndef ROOM_DECOR_PATH
#define ROOM_DECOR_PATH "game:/xplayer_decor.dat"
#endif

static void decor_save(void)
{
	FILE *const f = fopen(ROOM_DECOR_PATH, "w");
	bool ok = f != NULL;
	if (f) {
		ok = fprintf(f, "%d %d %d\n", theme, poster_set, light_mode) > 0;
		ok = fclose(f) == 0 && ok;
	}
	xsdk_log_write("%s: room: salvar decoracao", ok ? "PASS" : "FAIL");
}

static void decor_load(void)
{
	theme = poster_set = light_mode = 0;
	FILE *const f = fopen(ROOM_DECOR_PATH, "r");
	if (!f)
		return;
	char line[32];
	int t, p, l = 0;
	if (fgets(line, sizeof line, f) && sscanf(line, "%d %d %d", &t, &p, &l) >= 2 && t >= 0 && t < THEMES && p >= 0 && p < POSTER_SETS) {
		theme = t;
		poster_set = p;
		light_mode = l >= 0 && l < LIGHTS ? l : 0;
	}
	fclose(f);
}

static void clip_text(char *out, size_t size, const char *in, int max);
#include "room_extras.h"

static void draw_item(int i, const Place *p)
{
	xf.c = cosf(p->rot);
	xf.s = sinf(p->rot);
	xf.hx = item_def[i].hx;
	xf.hz = item_def[i].hz;
	xf.x = p->x;
	xf.z = p->z;
	xf.dy = p->y - DESK_Y;
	xf.ex = rm.ex;
	xf.ey = rm.ey;
	xf.ez = rm.ez;
	// As funções dos objetos decidem faces visíveis por rm.ex/ey/ez: leva a câmera para o espaço local.
	const float dx = rm.ex - p->x, dz = rm.ez - p->z;
	rm.ex = xf.hx + xf.c * dx - xf.s * dz;
	rm.ez = xf.hz + xf.s * dx + xf.c * dz;
	rm.ey -= xf.dy;
	xf.on = true;
	item_def[i].draw();
	xf.on = false;
	rm.ex = xf.ex;
	rm.ey = xf.ey;
	rm.ez = xf.ez;
}

static void draw_items(int surface)
{
	bool done[ITEMS] = { false };
	for (;;) { // do mais longe para o mais perto
		int best = -1;
		float far = -1.0f;
		for (int i = 0; i < ITEMS; i++) {
			const float dx = place[i].x - rm.ex, dz = place[i].z - rm.ez, d = dx * dx + dz * dz;
			if (!done[i] && i != held_item && surface_of(&place[i]) == surface && d > far)
				best = i, far = d;
		}
		if (best < 0)
			return;
		done[best] = true;
		draw_item(best, &place[best]);
	}
}

// Objeto sob a mira.
static void update_item_aim(void)
{
	aim_item = -1;
	const float dx = sinf(rm.yaw) * cosf(rm.pitch), dy = sinf(rm.pitch), dz = cosf(rm.yaw) * cosf(rm.pitch);
	float best = 1.9f;
	for (int i = 0; i < ITEMS; i++) {
		const float ox = place[i].x - rm.x, oy = place[i].y + 0.03f - EYE, oz = place[i].z - rm.z;
		const float t = ox * dx + oy * dy + oz * dz;
		const float mx = ox - dx * t, my = oy - dy * t, mz = oz - dz * t, r = item_def[i].radius * 0.9f + 0.02f;
		if (t > 0.0f && t < best && mx * mx + my * my + mz * mz < r * r)
			aim_item = i, best = t;
	}
}

// Com o objeto na mão: segue a mira sobre os móveis; A solta, B devolve.
static void update_held(const RoomPad *p)
{
	const float dx = sinf(rm.yaw) * cosf(rm.pitch), dy = sinf(rm.pitch), dz = cosf(rm.yaw) * cosf(rm.pitch);
	const float rot = hold_place.rot + p->rotate * 0.045f;
	float best = 2.2f;
	int on = -1;
	for (int i = 0; i < SURFS && dy < -0.05f; i++) {
		const float t = (surf_top[i].y - EYE) / dy, x = rm.x + dx * t, z = rm.z + dz * t;
		if (t > 0.0f && t < best && x >= surf_top[i].x0 && x <= surf_top[i].x1 && z >= surf_top[i].z0 && z <= surf_top[i].z1)
			on = i, best = t;
	}
	if (on >= 0) {
		hold_place = (Place){ rm.x + dx * best, surf_top[on].y, rm.z + dz * best, rot };
		hold_ok = fits(held_item, on, hold_place.x, hold_place.z);
	} else { // no ar, à frente
		hold_place = (Place){ rm.x + dx * 0.55f, EYE + dy * 0.55f - 0.08f, rm.z + dz * 0.55f, rot };
		hold_ok = false;
	}
	if (p->menu) {
		held_item = -1;
	} else if (p->a && hold_ok) {
		place[held_item] = hold_place;
		held_item = -1;
		sfx_play(SFX_DROP);
		items_save();
	}
}

static void draw_held(void)
{
	if (held_item < 0)
		return;
	Place p = hold_place;
	p.y += 0.025f; // um pouco levantado até soltar
	if (surface_of(&hold_place) >= 0) { // marca onde vai cair
		const float r = item_def[held_item].radius;
		disc(v3(p.x, hold_place.y + 0.002f, p.z), v3(r, 0, 0), v3(0, 0, r), hold_ok ? 0x607BE02A : 0x70FF3A2A, -1.0f);
	}
	draw_item(held_item, &p);
}

#include "room_annex.h"

static void deco_draw(void);
static void deco_load(void);
static void print_load(void), print_tick(void), print_save(void), print_open(void), print_collect(void), print_draw(float w, float h);
static bool print_ready(void), print_update(const RoomPad *p);
static void draw_garage(void);
static bool world_on; // v49: mundo aberto (world.h)
static void loja_load(void); // v54: lojinha (loja.h)
static void loja_save(void);
static void car_load(void), car_save(void), car_tick(void);
static bool gdoor_visible(void);
static void draw_main_room(void)
{
	draw_floor();
	draw_ceiling();
	draw_wall((V3){ -RX, 0, RZ }, (V3){ 1, 0, 0 }, 2 * RX); // norte (janela)
	draw_wall((V3){ -RX, 0, -RZ }, (V3){ 1, 0, 0 }, 2 * RX); // sul
	draw_wall_door(); // oeste (porta aberta para o anexo)
	draw_wall((V3){ RX, 0, -RZ }, (V3){ 0, 0, 1 }, 2 * RZ); // leste
	draw_window();
	draw_doorway(1.0f);
	draw_decor();
	draw_rug();
	dq_begin();
	draw_furniture();
	deco_draw();
	dq_flush();
}

// O vão da porta aparece na tela? Se não, a outra sala nem precisa ser calculada.
static bool door_visible(void)
{
	if (fabsf(rm.ex + RX) < 0.5f)
		return true;
	const float tx = rm.w * 0.5f / rm.focal, ty = rm.h * 0.5f / rm.focal;
	int behind = 0, left = 0, right = 0, up = 0, down = 0;
	for (int i = 0; i < 4; i++) {
		const float dx = -RX - rm.ex, dy = (i & 1 ? DOOR_H : 0.0f) - rm.ey, dz = (i & 2 ? DOOR_ZB : DOOR_ZA) - rm.ez;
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

// Sem z-buffer: desenha primeiro a sala onde a câmera NÃO está, depois a sala dela; o vão da porta mostra a outra.
static void draw_scene(void)
{
	if (rm.ex < AX0) { // v45: garagem
		if (gdoor_visible())
			draw_annex();
		draw_garage();
		return;
	}
	const bool in_annex = rm.ex < -RX, other = door_visible();
	if (in_annex && gdoor_visible())
		draw_garage();
	if (!in_annex && other)
		draw_annex();
	if (!in_annex || other)
		draw_main_room();
	if (in_annex)
		draw_annex();
}

// ---------------------------------------------------------------------------------------------------------------
// Ciclo de vida, controle e interface

bool room_open(void)
{
	memset(&rm, 0, sizeof rm);
	rm.open = true;
	rm.hints = true;
	rm.on_album = rm.next_album = rm.aim = rm.placed = -1;
	rm.x = 0.1f;
	rm.z = -0.9f;
	annex_t = 0;
	annex_was = false;
	exit_t = 0;
	world_on = false;
	exit_aim = false;
	rm.yaw = 0.12f;
	items_load();
	shop_load();
	loja_load();
	car_load();
	juke_req = toy_arcade = raining = false;
	weather = flash_t = sleep_t = pet_t = life_aim = 0;
	rain_t = 60 * 60; // primeira chuva automática depois de 1 minuto
	cat_x = cat_tx = 0.2f;
	cat_z = cat_tz = 0.2f;
	gskin = 0;
	pet_reset();
	dev_open(DEV_NONE);
	decor_load();
	deco_load();
	store_load(); // depois do Decorar: o que já está no quarto entra no estoque; lê também cor e formato da guitarra
	print_load();
	xsdk_log_write("room: entrou no quarto");
	return true;
}

void room_close(void)
{
	sfx_rain(false);
	if (rm.open)
		shop_save(), print_save(), car_save(), loja_save();
	if (rm.open)
		xsdk_log_write("room: saiu do quarto");
	rm.open = false;
}

// Colisão: caixas (x0, x1, z0, z1) dos móveis; o jogador é um círculo de PLAYER_R tratado como caixa.
static const float solid[9][4] = { { 1.2f, 2.15f, -1.7f, 0.4f }, { -0.2f, 1.4f, 1.2f, 1.8f }, { -1.95f, -0.9f, -1.8f, -1.2f },
	{ -2.2f, -1.85f, 0.2f, 1.5f }, { -1.85f, -1.15f, 1.5f, 1.8f }, { 0.38f, 0.82f, 0.63f, 1.07f }, { 0.8f, 1.15f, -1.75f, -1.36f }, { 1.68f, 2.17f, 0.78f, 1.72f }, { -0.32f, 0.12f, -1.78f, -1.38f } };

static bool deco_blocks(float x, float z);
static bool blocked(float x, float z)
{
	for (int i = 0; i < 9; i++)
		if (x > solid[i][0] - PLAYER_R && x < solid[i][1] + PLAYER_R && z > solid[i][2] - PLAYER_R && z < solid[i][3] + PLAYER_R)
			return true;
	return annex_blocked(x, z) || deco_blocks(x, z);
}
// Andar com aceleração curta, diagonal na mesma velocidade e deslizando nos móveis.
// main_only: o editor de decoração não deixa sair do quarto.
static void player_walk(float forward, float side, bool main_only)
{
	if (rm.frame - rm.walk_frame > 1u)
		rm.vf = rm.vs = 0.0f;
	rm.walk_frame = rm.frame;
	const float len = sqrtf(forward * forward + side * side);
	if (len > 1.0f)
		forward /= len, side /= len;
	rm.vf = ease(rm.vf, forward);
	rm.vs = ease(rm.vs, side);
	const float f = rm.vf * MOVE_SPEED, s = rm.vs * MOVE_SPEED * 0.9f;
	float nx = rm.x + sinf(rm.yaw) * f + cosf(rm.yaw) * s;
	float nz = rm.z + cosf(rm.yaw) * f - sinf(rm.yaw) * s;
	if (main_only) {
		nx = clampf(nx, -RX + WALL_MARGIN, RX - WALL_MARGIN);
		nz = clampf(nz, -RZ + WALL_MARGIN, RZ - WALL_MARGIN);
	}
	if ((main_only || walkable(nx, rm.z)) && !blocked(nx, rm.z))
		rm.x = nx;
	if ((main_only || walkable(rm.x, nz)) && !blocked(rm.x, nz))
		rm.z = nz;
	const float speed = fminf(sqrtf(rm.vf * rm.vf + rm.vs * rm.vs), 1.0f);
	rm.bob_amp += (speed - rm.bob_amp) * 0.10f;
	rm.bob += 0.20f * (0.35f + 0.65f * speed) * (speed > 0.02f ? 1.0f : 0.0f);
}

#include "room_deco.h"
#include "garage.h"
#include "loja.h"
#include "world.h"
#include "room_final.h"
#include "room_print.h"

void room_set_albums(uint32_t count, RoomAlbumFn get)
{
	lib_count = count;
	lib_get = get;
}

void room_set_music(bool playing, int32_t album, float progress)
{
	const bool was = rm.playing;
	rm.playing = playing && !rm.seq;
	if (rm.playing) {
		rm.disc_on = true;
		rm.needle = true;
		rm.cue = false;
		rm.on_album = album;
		rm.progress = clampf(progress, 0.0f, 1.0f);
	} else if (was && !rm.seq) {
		rm.needle = false; // a música parou sozinha: a agulha volta ao descanso
	}
}

void room_set_tv(bool on, const XsdkTexture *frame)
{
	rm.tv_on = on;
	rm.tv_img = frame;
}

void room_set_tv_bars(bool on) { rm.tv_bars = on; }

bool room_vinyl_started(void)
{
	const bool r = rm.started;
	rm.started = false;
	return r;
}

int32_t room_vinyl_placed(void)
{
	const int32_t r = rm.placed;
	rm.placed = -1;
	return r;
}

static void begin_seq(int kind, int32_t album)
{
	rm.seq = kind;
	rm.aim_platter = false;
	rm.cue = false;
	if (kind != SEQ_CUE)
		rm.needle = false;
	rm.seq_t = 0.0f;
	rm.on_album = album;
	rm.page = (uint32_t)album / SHELF_SLOTS;
	rm.seq_x0 = rm.x;
	rm.seq_z0 = rm.z;
	rm.seq_yaw0 = rm.yaw;
	rm.seq_pitch0 = rm.pitch;
	rm.playing = false;
	rm.started = true; // o app pausa a música
	rm.aim = -1;
	rm.aim_return = false;
	rm.disc_on = kind != SEQ_TAKE;
}

static void update_seq(void)
{
	rm.seq_t += 1.0f;
	const float cam = rm.seq == SEQ_CUE ? CUE_CAM : SEQ_CAM;
	const float k = sstep(rm.seq_t / cam), t = rm.seq_t - cam;
	float dy = -1.5707963f - rm.seq_yaw0;
	while (dy > PI_F)
		dy -= 2.0f * PI_F;
	while (dy < -PI_F)
		dy += 2.0f * PI_F;
	rm.x = rm.seq_x0 + (-1.30f - rm.seq_x0) * k;
	rm.z = rm.seq_z0 + (0.90f - rm.seq_z0) * k;
	rm.yaw = rm.seq_yaw0 + dy * k;
	rm.pitch = rm.seq_pitch0 + (-0.74f - rm.seq_pitch0) * k;
	if (rm.seq == SEQ_CUE) {
		if (t == CUE_GRAB) {
			rm.needle = !rm.needle;
			sfx_play(rm.needle ? SFX_NEEDLE : SFX_PICK);
		}
		if (t >= CUE_END) {
			rm.seq = SEQ_NONE;
			if (rm.needle) { // agulha no disco: agora a música começa
				rm.cue = true;
				rm.placed = rm.on_album;
			}
		}
		return;
	}
	if (rm.seq == SEQ_TAKE) {
		if (t == TAKE_PLACED) {
			rm.disc_on = true;
			sfx_play(SFX_DROP);
		}
		if (t >= TAKE_END)
			rm.seq = SEQ_NONE;
		return;
	}
	if (t >= 25.0f)
		rm.disc_on = false; // o disco está na mão
	if (t >= RET_END) {
		rm.seq = SEQ_NONE;
		rm.on_album = -1;
		if (rm.next_album >= 0)
			begin_seq(SEQ_TAKE, rm.next_album);
		rm.next_album = -1;
	}
}

// O que está sob a mira: uma capa da estante, o vão ou a vitrola.
static void update_aim(void)
{
	rm.aim = -1;
	rm.aim_return = false;
	rm.aim_platter = false;
	const float dx = sinf(rm.yaw) * cosf(rm.pitch), dy = sinf(rm.pitch), dz = cosf(rm.yaw) * cosf(rm.pitch);
	if (dx > -0.2f || rm.x > -0.2f)
		return;
	const bool has = rm.disc_on && rm.on_album >= 0;
	if (dy < -0.05f) { // vitrola: plano do prato
		const float t = (1.10f - EYE) / dy;
		const float hx = rm.x + dx * t + 2.01f, hz = rm.z + dz * t - 0.84f;
		if (t < 1.8f && hx * hx + hz * hz < 0.27f * 0.27f) {
			rm.aim_platter = has;
			return;
		}
	}
	const float t = (SHELF_X - rm.x) / dx;
	const float y = EYE + dy * t, z = rm.z + dz * t;
	if (t > 1.7f || z < 0.23f || z >= 1.48f || y < 0.09f || y > 0.97f || (y > 0.49f && y < 0.55f))
		return;
	const int i = (int)((z - 0.23f) / 0.32f);
	int k = (int)((z - 0.23f - (float)i * 0.32f - 0.012f) / 0.034f);
	k = k < 0 ? 0 : (k > 7 ? 7 : k);
	const uint32_t album = rm.page * SHELF_SLOTS + (y > 0.52f ? 0u : 32u) + (uint32_t)(i * 8 + k);
	if (album >= lib_count)
		return;
	if (is_out((int32_t)album))
		rm.aim_return = has;
	else
		rm.aim = (int32_t)album;
}

bool room_jukebox_request(void)
{
	const bool r = juke_req;
	juke_req = false;
	return r;
}

bool room_tv_requested(void)
{
	const bool r = rm.tv_req;
	rm.tv_req = false;
	return r;
}

#include "room_toys.h"

#define SIT_X 0.6f
#define SIT_Z 0.85f
#define SIT_DROP 0.45f

// Sentar na cadeira: a câmera desliza até o assento; sentado dá para olhar em volta; A ou B levanta.
static bool sit_update(const RoomPad *p)
{
	if (!rm.sit)
		return false;
	if (rm.sit == 2) {
		player_look(p, 1.0f);
		if (p->a || p->menu) {
			rm.sit = 3;
			sfx_play(SFX_PICK);
		}
	} else {
		rm.sit_k = clampf(rm.sit_k + (rm.sit == 1 ? 1.0f : -1.0f) / 40.0f, 0.0f, 1.0f);
		const float k = rm.sit_k * rm.sit_k * (3.0f - 2.0f * rm.sit_k);
		rm.x = rm.sit_x0 + (SIT_X - rm.sit_x0) * k;
		rm.z = rm.sit_z0 + (SIT_Z - rm.sit_z0) * k;
		rm.crouch = SIT_DROP * k;
		if (rm.sit == 1) { // vira para a mesa
			rm.yaw = ang_lerp(rm.sit_yaw, 0.0f, k);
			rm.pitch = rm.sit_pitch + (-0.30f - rm.sit_pitch) * k;
			if (rm.sit_k >= 1.0f)
				rm.sit = 2, sfx_play(SFX_DROP);
		} else if (rm.sit_k <= 0.0f) {
			rm.sit = 0;
			rm.crouch = 0.0f;
		}
	}
	if (rm.yaw > PI_F)
		rm.yaw -= 2.0f * PI_F;
	else if (rm.yaw < -PI_F)
		rm.yaw += 2.0f * PI_F;
	return true;
}

const char *room_song_request(void)
{
	if (!eb_song_new)
		return NULL;
	eb_song_new = false;
	return eb_song;
}

bool room_update(const RoomPad *p)
{
	if (!rm.open)
		return false;
	rm.frame++;
	shop_tick();
	loja_tick();
	print_tick();
	car_tick();
	// clima: no automático alterna 2 min de chuva e 3 min sem
	if (weather == 0 && --rain_t <= 0) {
		raining = !raining;
		rain_t = (raining ? 75 : 240) * 60; // v56: chuva menos longa e mais rara (era 2 min / 3 min)
	} else if (weather) {
		raining = weather == 1;
	}
	sfx_rain(raining);
	if (flash_t > 0)
		flash_t--;
	if (raining && rm.frame % 1500u == 700u) {
		flash_t = 8;
		sfx_thunder();
	}
	pet_update(); // rotina do bichinho: fome, tigela, passeio, xixi e cocô
	if (sleep_t > 0) { // dormindo: no meio do escuro troca dia/noite e passa 1 minuto da oficina
		if (--sleep_t == 90) {
			day_mode = night ? 1 : 2;
			for (int i = 0; i < 60 * 60; i++)
				shop_tick(), print_tick();
		}
		return false;
	}
	if (shop_active()) { // PC ou bancada: o jogador fica parado
		shop_update(p->up, p->down, p->left, p->right, p->a, p->menu);
		return false;
	}
	if (rm.playing)
		rm.spin += 0.058f;
	rm.arm += clampf((rm.needle || rm.playing ? 1.0f : 0.0f) - rm.arm, -0.012f, 0.012f);
	if (rm.rmode) { // ouvindo o rádio: o app trata volume e sintonia
		update_rseq(p);
		return false;
	}
	if (car_drive) // v48: dirigindo o carro
		return garage_drive(p);
	if (world_on) // v49: mundo aberto a pé
		return world_update(p);
	if (rm.gmode) { // pegando, jogando ou guardando a guitarra: o jogador só assiste
		update_gseq();
		return false;
	}
	if (exit_t > 0) { // v42: saindo pela porta; o jogador só assiste. v49: no fim, sai para o mundo aberto
		if (exit_update()) {
			exit_t = 0;
			world_enter();
		}
		return false;
	}
	if (car_work >= 0) // v45: instalando uma peça no carro
		return garage_work();
	if (rm.editing) // editor completo (room_deco.h)
		return deco_update(p);
	if (rm.paused) {
		rm.sel = (rm.sel + (p->down ? 1 : 0) - (p->up ? 1 : 0) + 3) % 3;
		if (p->menu || (p->a && rm.sel == 0)) {
			rm.paused = false;
		} else if (p->a && rm.sel == 1) {
			rm.paused = false;
			rm.editing = true;
			rm.sel = 0;
		} else if (p->a) {
			return true;
		}
		return false;
	}
	if (dv.dev != DEV_NONE) {
		const int act = dev_update(p);
		if (act == ACT_DECOR) {
			if (rm.x < -RX) { // o editor só vale para o quarto: volta para a porta
				rm.x = -RX + 0.65f;
				rm.z = -0.5f;
				rm.yaw = 0.5f * PI_F;
			}
			dv.dev = DEV_NONE;
			rm.editing = true;
			rm.sel = 0;
		} else if (act == ACT_LIGHT) {
			light_mode = (light_mode + 1) % LIGHTS;
			decor_save();
		} else if (act == ACT_HINTS) {
			rm.hints = !rm.hints;
		}
		return false;
	}
	if (rm.seq) { // sequência: o jogador só assiste
		update_seq();
		return false;
	}
	if (sit_update(p))
		return false;
	if (toy_update(p))
		return false;
	if (toy.mode == TOY_GUN || toy.mode == TOY_TRASH) {
		rm.aim = aim_item = -1;
		rm.aim_return = rm.aim_platter = rm.tv_near = rm.gaim = rm.raim = false;
		goto walk;
	}
	{ // oficina: PC, bancada e caixas
		const float tx[3] = { -4.2f, -4.1f, BOX_X }, tz[3] = { 1.45f, -1.45f, BOX_Z };
		rm.oaim = 0;
		for (int i = 0; i < 3 && held_item < 0; i++) {
			const float dx = tx[i] - rm.x, dz = tz[i] - rm.z, d = sqrtf(dx * dx + dz * dz);
			const bool there = i < 2 ? rm.x < -RX : rm.x >= -RX && rm.pitch < -0.35f && shop_boxes() > 0;
			if (there && d < 1.9f && d > 0.01f && (sinf(rm.yaw) * dx + cosf(rm.yaw) * dz) / d > 0.85f)
				rm.oaim = i + 1;
		}
		if (rm.oaim && p->a) {
			if (rm.oaim == 3)
				shop_unbox();
			else
				shop_open(rm.oaim == 1 ? SHOP_PC : SHOP_BENCH);
			return false;
		}
	}
	if (!rm.oaim && garage_update(p)) // v45: garagem (instalar peça, ligar, rádio do carro)
		return false;
	{ // v42: porta de saída (anexo): A olhando para ela, de perto
		exit_aim = false;
		if (rm.x < -RX && held_item < 0 && aim_item < 0 && !rm.oaim) {
			const float dx = EXIT_X - rm.x, dz = RZ - rm.z, d = sqrtf(dx * dx + dz * dz);
			exit_aim = d < 1.7f && d > 0.01f && rm.pitch > -0.5f && (sinf(rm.yaw) * dx + cosf(rm.yaw) * dz) / d > 0.8f;
		}
		if (exit_aim && p->a) {
			exit_t = 1;
			exit_aim = false;
			sfx_play(SFX_PICK);
			return false;
		}
	}
	{ // janela, cama e gato
		const int mn = mess_nearest();
		const float tx[5] = { 0.6f, 1.675f, cat_x, BOWL_X, mn >= 0 ? mess[mn].x : 9.0f }, tz[5] = { 1.8f, -0.65f, cat_z, BOWL_Z, mn >= 0 ? mess[mn].z : 9.0f };
		life_aim = 0;
		const bool busy = rm.oaim || held_item >= 0 || aim_item >= 0 || rm.aim >= 0 || rm.caim || rm.laim || rm.tv_near || rm.gaim || rm.raim;
		for (int i = 0; i < 5 && !busy; i++) {
			if (i == 4 && mn < 0)
				continue;
			const float dx = tx[i] - rm.x, dz = tz[i] - rm.z, d = sqrtf(dx * dx + dz * dz);
			if (i == 2 && pet_gone)
				continue; // v37: bichinho fora de casa
			const bool look = i == 0 ? rm.pitch > 0.05f : rm.pitch < -0.35f;
			if (look && d < (i >= 2 ? 1.2f : 1.5f) && d > 0.01f && rm.x >= -RX && (sinf(rm.yaw) * dx + cosf(rm.yaw) * dz) / d > 0.85f)
				life_aim = i + 1;
		}
		if (life_aim && p->a) {
			if (life_aim == 1)
				weather = (weather + 1) % 3;
			else if (life_aim == 2)
				sleep_t = 180;
			else if (life_aim == 4)
				pet_bowl_use();
			else if (life_aim == 5)
				mess_clean();
			else
				pet_t = 150;
			sfx_play(SFX_PICK);
			return false;
		}
	}
	if (p->menu && held_item < 0) {
		rm.paused = true;
		rm.sel = 0;
		return false;
	}
	if (held_item >= 0) {
		rm.aim = -1;
		rm.aim_return = rm.aim_platter = rm.tv_near = false;
		aim_item = -1;
	} else {
		update_aim();
		update_item_aim();
	}
	{ // abajur e despertador: A acende/apaga, Y troca automático / dia / noite
		const float ldx = 0.975f - rm.x, ldz = -1.55f - rm.z, ld = sqrtf(ldx * ldx + ldz * ldz);
		rm.laim = held_item < 0 && aim_item < 0 && rm.pitch < -0.15f && ld < 1.5f && ld > 0.01f && (sinf(rm.yaw) * ldx + cosf(rm.yaw) * ldz) / ld > 0.85f;
		if (rm.laim && (p->a || p->y)) {
			if (p->a)
				lamp_off = !lamp_off;
			else
				day_mode = (day_mode + 1) % 3;
			sfx_play(SFX_PICK);
			sky_save();
			return false;
		}
	}
	if (p->y && rm.gaim) { // troca a cor da guitarra
		gskin = (gskin + 1) % 5;
		sfx_play(SFX_PICK);
		guitar_save();
		return false;
	}
	if (p->right && rm.gaim && gown > 1) { // troca o formato (só os que você comprou)
		do
			gshape = (gshape + 1) % 5;
		while (!(gown >> gshape & 1));
		sfx_play(SFX_PICK);
		guitar_save();
		return false;
	}
	if (p->y) {
		if ((rm.aim >= 0 || rm.aim_return) && lib_count > SHELF_SLOTS)
			rm.page = (rm.page + 1u) % ((lib_count + SHELF_SLOTS - 1u) / SHELF_SLOTS);
		else if (held_item < 0) {
			dev_open(aim_item == ITEM_GB ? DEV_GB : (aim_item == ITEM_CASES ? DEV_GAMES : DEV_PHONE));
			return false;
		}
	}
	rm.gaim = rm.raim = false;
	if (held_item < 0) { // perto da TV e olhando para ela: A liga
		const float dx = 1.80f - rm.x, dz = 1.25f - rm.z, d = sqrtf(dx * dx + dz * dz);
		rm.tv_near = d < 1.5f && d > 0.01f && (sinf(rm.yaw) * dx + cosf(rm.yaw) * dz) / d > 0.8f;
		if (rm.tv_near && p->a)
			rm.tv_req = true;
		if (rm.tv_near)
			rm.aim = -1, rm.aim_return = false, rm.aim_platter = false;
		if (aim_item >= 0) { // objeto pequeno tem a vez sobre estante e vitrola
			rm.aim = -1;
			rm.aim_return = rm.aim_platter = rm.tv_near = rm.tv_req = false;
			if (p->a) {
				held_item = aim_item;
				sfx_play(SFX_PICK);
				hold_place = place[aim_item];
				hold_ok = true;
				aim_item = -1;
				return false;
			}
		}
		{ // perto da guitarra e olhando para ela: A pega e começa o jogo de ritmo
			const float gdx = GX - rm.x, gdz = GZ - rm.z, gd = sqrtf(gdx * gdx + gdz * gdz);
			rm.gaim = aim_item < 0 && !rm.tv_near && gd < 1.7f && gd > 0.01f && (sinf(rm.yaw) * gdx + cosf(rm.yaw) * gdz) / gd > 0.85f;
			if (rm.gaim && p->a) {
				rm.gaim = false;
				begin_gseq(G_TAKE);
				return false;
			}
		}
		{ // perto do rádio (em cima do amplificador) e olhando para ele
			const float rdx = -1.5f - rm.x, rdz = 1.64f - rm.z, rd = sqrtf(rdx * rdx + rdz * rdz);
			rm.raim = !rm.gaim && !rm.tv_near && aim_item < 0 && rm.aim < 0 && !rm.aim_return && !rm.aim_platter && rd < 1.9f && rd > 0.01f
				&& (sinf(rm.yaw) * rdx + cosf(rm.yaw) * rdz) / rd > 0.9f;
			if (rm.raim && p->a) {
				rm.raim = false;
				begin_rseq();
				return false;
			}
		}
		toy.aim = aim_item < 0 && rm.aim < 0 && !rm.aim_return && !rm.aim_platter && !rm.tv_near && !rm.gaim && !rm.raim ? toy_ray(false, 1.8f) : -1;
		{ // cadeira: perto, olhando para baixo na direção dela, sem outra coisa na mira
			const float cdx = SIT_X - rm.x, cdz = SIT_Z - rm.z, cd = sqrtf(cdx * cdx + cdz * cdz);
			rm.caim = toy.aim < 0 && aim_item < 0 && rm.aim < 0 && !rm.aim_return && !rm.aim_platter && !rm.tv_near && !rm.gaim && !rm.raim
				&& rm.pitch < -0.35f && cd < 1.2f && cd > 0.01f && (sinf(rm.yaw) * cdx + cosf(rm.yaw) * cdz) / cd > 0.85f;
			if (rm.caim && p->a) {
				rm.caim = false;
				rm.sit = 1;
				rm.sit_x0 = rm.x, rm.sit_z0 = rm.z, rm.sit_yaw = rm.yaw, rm.sit_pitch = rm.pitch;
				sfx_play(SFX_PICK);
				return false;
			}
		}
		if (p->a && toy.aim >= 0) {
			const int shape = dcat[decos[toy.aim].id].shape;
			if (shape == DS_PRINTER) {
				toy.aim = -1;
				if (print_ready()) {
					print_collect();
				} else {
					print_open();
					toy.mode = TOY_PRINT;
					sfx_play(SFX_PICK);
				}
				return false;
			}
			if (shape == DS_JUKE) {
				juke_req = true;
				toy.aim = -1;
				sfx_play(SFX_PICK);
				return false;
			}
			toy_arcade = shape == DS_ARCADE;
			toy.mode = shape == DS_GUN ? TOY_GUN : shape == DS_VR ? TOY_VR : shape == DS_SWITCH || shape == DS_ARCADE ? TOY_SWITCH : TOY_TRASH;
			if (toy.mode == TOY_SWITCH)
				mg_open();
			toy.bin = toy.aim;
			toy.aim = -1;
			toy.score = toy.shot = toy.deleted = 0;
			sfx_play(SFX_PICK);
			return false;
		}
		if (p->a && rm.aim >= 0) {
			if (rm.disc_on && rm.on_album >= 0) { // primeiro devolve o que está na vitrola
				rm.next_album = rm.aim;
				begin_seq(SEQ_RETURN, rm.on_album);
			} else {
				begin_seq(SEQ_TAKE, rm.aim);
			}
			return false;
		}
		if ((p->left || p->right) && rm.aim_platter && rown > 1) { // troca o vinil raro
			do
				rskin = (rskin + (p->right ? 1 : 5)) % 6;
			while (!(rown >> rskin & 1));
			sfx_play(SFX_PICK);
			store_save();
			return false;
		}
		if (p->a && rm.aim_platter) {
			begin_seq(SEQ_CUE, rm.on_album);
			return false;
		}
		if (p->a && rm.aim_return) {
			begin_seq(SEQ_RETURN, rm.on_album);
			return false;
		}
	}
walk:
	player_look(p, rm.aim >= 0 ? 0.6f : 1.0f);
	player_walk(p->move, held_item >= 0 ? p->strafe_stick : p->strafe, false);
	const bool in_annex = rm.x < -RX && !world_on;
	if (in_annex && !annex_was)
		annex_t = 300;
	annex_was = in_annex;
	if (annex_t > 0)
		annex_t--;
	if (held_item >= 0)
		update_held(p);
	return false;
}

// Copia no máximo `max` caracteres UTF-8, com "..." se cortar.
static void clip_text(char *out, size_t size, const char *in, int max)
{
	size_t i = 0;
	int n = 0;
	for (; in[i] && i + 4 < size; i++) {
		if (((unsigned char)in[i] & 0xC0u) != 0x80u && n++ == max)
			break;
		out[i] = in[i];
	}
	if (in[i]) {
		memcpy(out + i, "...", 3);
		i += 3;
	}
	out[i] = 0;
}

static void draw_hud(void)
{
	const float w = rm.w, h = rm.h;
	if ((held_item >= 0 || aim_item >= 0) && !rm.paused) {
		char line[96];
		if (held_item < 0)
			snprintf(line, sizeof line, aim_item == ITEM_GB ? "A  Pegar %s    Y  Jogar" : (aim_item == ITEM_CASES ? "A  Pegar %s    Y  Abrir os jogos" : "A  Pegar %s"), item_def[aim_item].name);
		else
			snprintf(line, sizeof line, "%s    LB RB Girar    B Cancelar", hold_ok ? "A Soltar" : "Aponte para um lugar livre");
		ui_rect(w * 0.5f - 300, h * 0.74f, 600, 40, 0xC0000000);
		ui_rect(w * 0.5f - 300, h * 0.74f, 600, 2, 0xFF6ACB1B);
		ui_text_center(w * 0.5f, h * 0.74f + 14, 1, 0xFFE8FFD0, line);
	}
	ui_gradient(0, 0, w, h * 0.16f, 0x70000000, 0x00000000);
	ui_gradient(0, h * 0.80f, w, h * 0.20f, 0x00000000, 0x80000000);
	ui_rect(w * 0.5f - 3, h * 0.5f - 3, 6, 6, 0x50000000);
	ui_rect(w * 0.5f - 2, h * 0.5f - 2, 4, 4, 0xB0FFFFFF);
	if (rm.frame < 260) {
		const uint32_t a = rm.frame < 200 ? 255u : (uint32_t)(255 - (rm.frame - 200) * 255 / 60);
		ui_text_center(w * 0.5f, h * 0.1f, 3, ui_alpha(0xFF7BE02A, a), "MY ROOM 2000s");
		ui_text_center(w * 0.5f, h * 0.1f + 52, 1, ui_alpha(0xFFD0D4DC, a), "Móveis: cama, mesa de cabeceira, mesa com Xbox 360, cadeira, armário e estante");
	}
	if (annex_t > 0 && !rm.paused && !world_on) {
		const uint32_t a = annex_t > 60 ? 255u : (uint32_t)(annex_t * 255 / 60);
		ui_text_center(w * 0.5f, h * 0.1f, 3, ui_alpha(0xFF7BE02A, a), "ANEXO TÉCNICO");
		ui_text_center(w * 0.5f, h * 0.1f + 52, 1, ui_alpha(0xFFD0D4DC, a), "PC gamer e bancada de assistência técnica");
	}
	garage_hud(w, h);
	world_hud(w, h);
	if (rm.raim && !rm.paused) {
		ui_rect(w * 0.5f - 150, h * 0.62f, 300, 40, 0xB0000000);
		ui_rect(w * 0.5f - 150, h * 0.62f, 300, 2, 0xFF7FD8FF);
		ui_text_center(w * 0.5f, h * 0.62f + 14, 1, 0xFFE8FFD0, "A  Ouvir o rádio");
	}
	if (rm.gaim && !rm.paused) {
		ui_rect(w * 0.5f - 190, h * 0.62f, 380, 40, 0xB0000000);
		ui_rect(w * 0.5f - 190, h * 0.62f, 380, 2, 0xFF6ACB1B);
		ui_text_center(w * 0.5f, h * 0.62f + 14, 1, 0xFFE8FFD0, gown > 1 ? "A  Tocar    Y  Cor    Dir  Formato" : "A  Tocar    Y  Cor");
	}
	if (rm.gmode == G_TAKE || rm.gmode == G_PUT) {
		ui_rect(w * 0.5f - 230, h * 0.84f, 460, 40, 0xB0000000);
		ui_text_center(w * 0.5f, h * 0.84f + 14, 1, 0xFFE8FFD0, rm.gmode == G_TAKE ? "Preparando a guitarra..." : "Verificando e guardando a guitarra...");
	}
	if (rm.tv_near && !rm.paused) {
		ui_rect(w * 0.5f - 150, h * 0.62f, 300, 40, 0xB0000000);
		ui_rect(w * 0.5f - 150, h * 0.62f, 300, 2, 0xFF6ACB1B);
		ui_text_center(w * 0.5f, h * 0.62f + 14, 1, 0xFFE8FFD0, rm.tv_on ? "A  Desligar a TV" : "A  Ligar a TV de tubo");
	}
	if ((rm.aim >= 0 || rm.aim_return || rm.aim_platter) && !rm.paused) { // ficha do disco: capa, nome e artista
		RoomAlbum info;
		album_info(rm.aim >= 0 ? rm.aim : rm.on_album, &info);
		const float bx = w * 0.5f - 290, by = h * 0.69f;
		char name[96], artist[96];
		clip_text(name, sizeof name, info.name, 26);
		clip_text(artist, sizeof artist, info.artist, 44);
		ui_rect(bx, by, 580, 144, 0xD8101114);
		ui_rect(bx, by, 580, 2, 0xFF6ACB1B);
		if (info.cover)
			ui_image(info.cover, bx + 12, by + 12, 120, 120, 0xFFFFFFFF);
		else
			ui_rect(bx + 12, by + 12, 120, 120, info.color);
		ui_text(bx + 150, by + 20, 2, 0xFFFFFFFF, name);
		ui_text(bx + 150, by + 70, 1, 0xFFB8BCC6, artist);
		ui_text(bx + 150, by + 108, 1, 0xFF9CFF48,
			rm.aim_platter ? (rm.needle ? "A  Levantar a agulha" : "A  Colocar a agulha")
			: rm.aim_return ? "A  Devolver o disco" : (rm.disc_on && rm.on_album >= 0 ? "A  Trocar por este disco" : "A  Pegar este disco"));
		if (rm.aim_platter && rown > 1)
			ui_text(bx + 150, by + 128, 1, 0xFFFFD040, "Esq/Dir  Trocar vinil raro");
		if (lib_count > SHELF_SLOTS)
			ui_text(bx + 440, by + 108, 1, 0xFF8C9099, "Y  Mais discos");
	}
	if (rm.hints && !world_on) {
		ui_rect(0, h - 44, w, 44, 0xA0000000);
		ui_rect(0, h - 44, w, 2, 0xFF6ACB1B);
		ui_text_center(w * 0.5f, h - 31, 1, 0xFFD0D4DC, "D-pad Andar / Girar    LB RB Lado    LT RT Olhar    A Usar    Y Celular    B Menu");
	}
	if (rm.frame < 45)
		ui_rect(0, 0, w, h, ui_alpha(0xFF000000, 255u - rm.frame * 255u / 45u));
}

static void draw_editor(void) { deco_ui(); }

static void draw_pause(void)
{
	const float w = rm.w, h = rm.h, pw = 380, ph = 292, x = (w - pw) * 0.5f, y = (h - ph) * 0.5f;
	ui_rect(0, 0, w, h, 0xB0000000);
	ui_rect(x - 2, y - 2, pw + 4, ph + 4, 0xFF6ACB1B);
	ui_gradient(x, y, pw, ph, 0xFF202226, 0xFF0C0C0E);
	ui_gradient(x, y, pw, 44, 0x50FFFFFF, 0x00FFFFFF);
	ui_text_center(w * 0.5f, y + 22, 2, 0xFF7BE02A, "PAUSA");
	static const char *const item[3] = { "Continuar", "Decorar quarto", "Sair do quarto" };
	for (int i = 0; i < 3; i++) {
		const float iy = y + 82 + (float)i * 56;
		if (i == rm.sel) {
			ui_rect(x + 28, iy - 2, pw - 56, 46, 0xFFB8FF70);
			ui_gradient(x + 30, iy, pw - 60, 42, 0xFF8BE02F, 0xFF4F9A12);
			ui_text_center(w * 0.5f, iy + 13, 1, 0xFF1A1208, item[i]);
		} else {
			ui_text_center(w * 0.5f, iy + 13, 1, 0xFFC8BCA6, item[i]);
		}
	}
	ui_text_center(w * 0.5f, y + ph - 28, 1, 0xFF8C826E, "A escolher    B continuar");
}

#define FIX_X (-4.55f)
#define FIX_Z (-1.45f)
static void fix_box(float x, float z, float hx, float hz, float y, float hy, uint32_t c)
{
	box(x - hx, y, z - hz, x + hx, y + hy, z + hz, c, 1);
}

#include "shop_models.h"
// Casca do aparelho com os detalhes do modelo, centrada em (x, z).
static void fix_shell(const Model *m, float x, float z, float y, float h, bool lit)
{
	const float u = 0.005f;
	fix_box(x - 0.008f, z + 0.008f, u * (float)m->w, u * (float)m->d, y - 0.002f, 0.001f, 0xFF0C2438); // sombra
	fix_box(x, z, u * (float)m->w, u * (float)m->d, y, h, mpal[m->c]);
	for (int i = 0; i < 9 && m->bit[i].w; i++) {
		const MBit *b = &m->bit[i];
		fix_box(x - u * (float)b->x, z + u * (float)b->z, u * (float)b->w, u * (float)b->d, y + h, 0.002f + 0.0007f * (float)i,
			lit && b->c == S ? 0xFF50C8FF : mpal[b->c]);
		if (b->c == S) // reflexo no vidro
			fix_box(x - u * (float)b->x + u * (float)b->w * 0.5f, z + u * (float)b->z, u * (float)b->w * 0.12f, u * (float)b->d * 0.9f,
				y + h + 0.003f + 0.0007f * (float)i, 0.0005f, lit ? 0xFFE0F8FF : 0xFF34506E);
	}
}

// Aparelho aberto/fechado sobre um tapete na bancada, desenhado de baixo para cima (sem z-buffer).
static void draw_repair(const ShopView *sv)
{
	const Model *m = &model[sv->item];
	const float y = BENCH_Y + 0.004f;
	const float hx = 0.005f * (float)m->w, hz = 0.005f * (float)m->d, h = 0.01f + 0.003f * (float)m->h;
	fix_box(FIX_X - 0.1f, FIX_Z, 0.42f, 0.24f, y, 0.006f, 0xFF1E4F7A); // tapete antiestático
	if (sv->item == 11 || sv->item == 19) // tela do notebook, em pé atrás
		fix_box(FIX_X, FIX_Z - hz - 0.01f, hx, 0.006f, y + 0.008f, 0.19f, mpal[m->c]);
	const float top = y + 0.008f + h;
	if (!sv->opened || sv->closed) {
		fix_shell(m, FIX_X, FIX_Z, y + 0.008f, h, sv->closed); // consertado: a tela acende
	} else {
		fix_box(FIX_X, FIX_Z, hx, hz, y + 0.008f, h, mpal[m->c]);
		fix_shell(m, FIX_X - 2.0f * hx - 0.02f, FIX_Z, y + 0.008f, 0.012f, false); // tampa ao lado
		fix_box(FIX_X, FIX_Z, hx - 0.008f, hz - 0.008f, top, 0.003f, 0xFF1F7A38); // placa
		for (int p = 0, k = 0; p < 8; p++)
			if (sv->need & (1u << p))
				fix_box(FIX_X, FIX_Z - hz * 0.4f + hz * 0.8f * (float)k++, hx * 0.55f, hz * 0.25f, top + 0.004f, 0.012f,
					(sv->fitted & (1u << p)) ? 0xFF3A80E0 : 0xFFC03828);
		if (!sv->cleaned) // poeira
			for (int i = 0; i < 18; i++)
				fix_box(FIX_X + (hash01((uint32_t)i + 900u) - 0.5f) * 1.7f * hx, FIX_Z + (hash01((uint32_t)i + 930u) - 0.5f) * 1.7f * hz,
					0.007f, 0.007f, top + 0.018f, 0.002f, 0xFFB0A088);
	}
	if (sv->working) // faíscas
		for (uint32_t i = 0; i < 10; i++) {
			const uint32_t k = i * 37u + rm.frame / 4u;
			fix_box(FIX_X + (hash01(k) - 0.5f) * 2.0f * hx, FIX_Z + (hash01(k + 71u) - 0.5f) * hz, 0.004f, 0.004f,
				top + 0.03f + 0.06f * hash01(k + 9u), 0.004f, (i & 1u) ? 0xFFFFF080 : 0xFFFF9020);
		}
	// ferramenta: parada ao lado; em uso, mexe sobre o aparelho
	const float tx = sv->working ? FIX_X + sinf((float)rm.frame * 0.15f) * hx * 0.7f : FIX_X + hx + 0.05f;
	const float ty = sv->working ? top + 0.03f : y + 0.008f;
	fix_box(tx, FIX_Z, 0.006f, 0.04f, ty, 0.01f, 0xFFD8DCE4);
	fix_box(tx, FIX_Z + 0.09f, 0.016f, 0.05f, ty, 0.025f, 0xFFE08020);
}

void room_draw(float width, float height)
{
	if (!rm.open)
		return;
	rm.w = width;
	rm.h = height;
	rm.focal = height * 0.95f;
	const float bob = sinf(rm.bob) * 0.016f * rm.bob_amp;
	const float sway = sinf(rm.bob * 0.5f) * 0.007f * rm.bob_amp; // v39: balanço de lado, metade da frequência do passo
	rm.ex = rm.x + cosf(rm.yaw) * sway;
	rm.ey = EYE + bob - rm.crouch;
	rm.ez = rm.z - sinf(rm.yaw) * sway;
	sky_update();
	rm.sy = sinf(rm.yaw);
	rm.cy = cosf(rm.yaw);
	rm.sp = sinf(rm.pitch);
	rm.cp = cosf(rm.pitch);
	ShopView sv;
	const bool repair = shop_view(&sv);
	if (repair) { // câmera debruçada na bancada; o aparelho fica à direita do painel
		rm.ex = FIX_X + 0.14f;
		rm.ey = BENCH_Y + 0.62f;
		rm.ez = FIX_Z + 0.42f;
		rm.sy = 0.0f;
		rm.cy = -1.0f;
		rm.sp = sinf(-0.94f);
		rm.cp = cosf(-0.94f);
	}
	if (shop_active() && !repair) { // PC e lista da bancada cobrem a tela: não calcula o 3D por baixo
		shop_draw(width, height);
		return;
	}
	ui_rect(0, 0, width, height, 0xFF0B0705);
	draw_scene();
	if (rm.gmode == G_PLAY) { // luzes de palco: a cor segue o traste apertado
		static const uint32_t lc[5] = { 0x007BE02A, 0x00FF4040, 0x00FFE040, 0x003AA0FF, 0x00FF8020 };
		for (int i = 0; i < 5; i++) {
			const bool on = (rm.gheld & (1u << i)) != 0;
			const float top = width * (0.1f + 0.2f * (float)i), end = top + sinf((float)rm.frame * 0.03f + (float)i * 1.7f) * width * 0.15f;
			const float xy[8] = { top - 10, 0, top + 10, 0, end + width * 0.08f, height, end - width * 0.08f, height };
			const uint32_t hi = lc[i] | (on ? 0x70000000u : 0x28000000u);
			const uint32_t col[4] = { hi, hi, lc[i], lc[i] };
			ui_quad4(NULL, xy, NULL, col);
		}
	}
	if (repair) {
		draw_repair(&sv);
		shop_draw(width, height);
		return;
	}
	draw_hand();
	draw_held();
	draw_guitar_front();
	draw_radio_hand();
	if (rm.editing)
		draw_editor();
	else if (dv.dev == DEV_NONE && rm.gmode != G_PLAY && !rm.rmode && toy.mode == TOY_NONE)
		draw_hud();
	if (!rm.paused && !rm.editing && dv.dev == DEV_NONE && !rm.sit && toy.mode == TOY_NONE) {
		static const char *const hint[3] = { "A  Usar o PC", "A  Usar a bancada", "A  Abrir a caixa" };
		if (rm.oaim) {
			ui_rect(width * 0.5f - 160, height * 0.68f, 320, 36, 0xC0000000);
			ui_text_center(width * 0.5f, height * 0.68f + 8, 1, 0xFFE8FFD0, hint[rm.oaim - 1]);
		}
		if (life_aim) {
			static const char *const clima[3] = { "A  Clima: automático", "A  Clima: chovendo", "A  Clima: sem chuva" };
			ui_rect(width * 0.5f - 160, height * 0.74f, 320, 36, 0xC0000000);
			ui_text_center(width * 0.5f, height * 0.74f + 8, 1, 0xFFE8FFD0,
				life_aim == 1 ? clima[weather] : life_aim == 2 ? "A  Dormir" : life_aim == 4 ? (bowl_food > 0 ? "Tigela cheia" : ration > 0 ? "A  Colocar ração na tigela" : "Sem ração: compre no PC (Loja)")
				: life_aim == 5 ? "A  Limpar a sujeirinha" : pet_t ? (pet_kind ? "Au au! <3" : "Ronronando... <3") : pet_kind ? "A  Fazer carinho no cachorro" : "A  Fazer carinho no gato");
		}
		if (sleep_t > 0) {
			const uint32_t a = (uint32_t)(255 - (sleep_t > 90 ? sleep_t - 90 : 90 - sleep_t) * 255 / 90);
			ui_rect(0, 0, width, height, a << 24);
			ui_text_center(width * 0.5f, height * 0.5f, 3, ui_alpha(0xFFB8D0FF, a), "Zzz...");
		}
		if (shop_notice())
			ui_text_center(width * 0.5f, height * 0.2f, 2, 0xFFFFE070, shop_notice());
	}
	if (!rm.editing && !rm.gmode && !rm.rmode)
		toy_draw(width, height);
	if (toy_arcade && toy.mode == TOY_SWITCH) { // moldura de gabinete de fliperama
		const float side = width * 0.07f;
		ui_gradient(0, 0, side, height, 0xFF4A2080, 0xFF1A0830);
		ui_gradient(width - side, 0, side, height, 0xFF4A2080, 0xFF1A0830);
		ui_rect(side, 0, width - 2 * side, 44, 0xFF16081F);
		ui_text_center(width * 0.5f, 2, 2, (rm.frame / 20u) & 1u ? 0xFFFF3AA0 : 0xFF3AD0FF, "* FLIPERAMA *");
		for (int i = 0; i < 12; i++) { // lâmpadas correndo
			const uint32_t c = ((uint32_t)i + rm.frame / 10u) % 3u == 0u ? 0xFFFFE040 : 0xFF605018;
			ui_rect(side * 0.4f, height * (0.04f + 0.08f * (float)i), 12, 12, c);
			ui_rect(width - side * 0.4f - 12, height * (0.04f + 0.08f * (float)i), 12, 12, c);
		}
	}
	if (toy.mode != TOY_SWITCH)
		toy_arcade = false;
	if (rm.laim && !rm.sit && toy.mode == TOY_NONE && dv.dev == DEV_NONE && !rm.paused && !rm.editing) {
		static const char *const mode[3] = { "Automático", "Dia", "Noite" };
		char s[96];
		if (clock_min >= 0)
			snprintf(s, sizeof s, "%02d:%02d    A %s    Y  %s", clock_min / 60 % 24, clock_min % 60, lamp_off ? "Acender" : "Apagar", mode[day_mode]);
		else
			snprintf(s, sizeof s, "--:--    A %s    Y  %s", lamp_off ? "Acender" : "Apagar", mode[day_mode]);
		ui_rect(width * 0.5f - 240, height * 0.80f, 480, 36, 0xC0000000);
		ui_text_center(width * 0.5f, height * 0.80f + 12, 1, 0xFFE8FFD0, s);
	}
	if ((rm.caim || rm.sit == 2) && toy.mode == TOY_NONE && dv.dev == DEV_NONE && !rm.paused && !rm.editing) {
		ui_rect(width * 0.5f - 160, height * 0.80f, 320, 36, 0xC0000000);
		ui_text_center(width * 0.5f, height * 0.80f + 12, 1, 0xFFE8FFD0, rm.sit == 2 ? "A ou B  Levantar" : "A  Sentar na cadeira");
	}
	if (exit_aim && exit_t == 0 && !rm.paused && !rm.editing && dv.dev == DEV_NONE && toy.mode == TOY_NONE) {
		ui_rect(width * 0.5f - 150, height * 0.62f, 300, 40, 0xB0000000);
		ui_rect(width * 0.5f - 150, height * 0.62f, 300, 2, 0xFF6ACB1B);
		ui_text_center(width * 0.5f, height * 0.62f + 14, 1, 0xFFE8FFD0, "A  Sair do quarto");
	}
	if (rm.rmode == R_VIEW)
		draw_radio_panel(width, height);
	if (dv.dev != DEV_NONE) {
		RoomAlbum info;
		album_info(rm.disc_on ? rm.on_album : -1, &info);
		char disc_name[32];
		clip_text(disc_name, sizeof disc_name, info.name[0] ? info.name : "Sem disco", 20);
		dev_draw(width, height, light_name[light_mode], disc_name);
	}
	if (rm.paused)
		draw_pause();
	if (exit_t > 44) { // clareia ao sair
		const uint32_t a = (uint32_t)clampf((float)(exit_t - 44) * 255.0f / 40.0f, 0.0f, 255.0f);
		ui_rect(0, 0, width, height, ui_alpha(night ? 0xFFB8C8F0 : 0xFFFFF6E0, a));
	}
}

#ifdef ROOM_PREVIEW
void room_preview_printer(int model, int big, float prog, int busy)
{
	memset(decos, 0, sizeof decos);
	int pid = 0;
	while (pid < NDC && dcat[pid].shape != DS_PRINTER)
		pid++;
	decos[0] = (Deco){ (uint8_t)pid, true, 0.8f, surf_top[0].y, 1.45f, 0.0f };
	decos[1] = (Deco){ (uint8_t)pr_id(model, 0), true, 0.3f, 0.0f, 0.9f, 0.4f };
	decos[2] = (Deco){ (uint8_t)pr_id((model + 1) % 6, 1), true, -0.6f, 0.0f, 0.3f, 0.0f };
	pr.model = model;
	pr.big = big;
	pr.total = 1000;
	pr.left = (int)(1000.0f * (1.0f - prog));
	pr.busy = busy != 0;
	pr.done = !busy && prog >= 1.0f;
}
void room_preview_games(void) { dev_open(DEV_GAMES); }
void room_preview_pet(int kind, int dip, int food, int mess_kind, float x, float z, int face)
{
	pet_kind = kind, pet_dip = dip, bowl_food = food, pet_face = face, cat_x = x, cat_z = z;
	memset(mess, 0, sizeof mess);
	if (mess_kind >= 0) {
		mess[0] = (typeof(mess[0])){ -0.2f, 0.0f, mess_kind, true };
		mess[1] = (typeof(mess[0])){ -0.4f, 0.15f, 1 - mess_kind, true };
	}
}
void room_preview_petinfo(int *st, int *hunger, int *n, int *food) { *st = pet_state, *hunger = pet_hunger, *n = mess_count(), *food = bowl_food; }
void room_preview_vars(int shape, int skin)
{
	gshape = shape, rskin = skin;
	rm.disc_on = true, rm.on_album = 0;
}
void room_preview_set(float x, float z, float yaw, float pitch, bool paused, uint32_t frame)
{
	rm.x = x;
	rm.z = z;
	rm.yaw = yaw;
	rm.pitch = pitch;
	rm.paused = paused;
	rm.frame = frame;
}
#endif
