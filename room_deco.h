// MY ROOM 2000s, Fases 4 e 5: acervo de 64 itens, inventário, pontos de encaixe e editor completo
// (papel de parede, adesivos, itens novos, mover, guardar, desfazer e refazer). Incluído por room.c.
#ifndef ROOM_DECO_H
#define ROOM_DECO_H

#ifndef ROOM_DECO_PATH
#define ROOM_DECO_PATH "game:/xplayer_deco.dat"
#endif

enum { DC_FLOOR, DC_TABLE, DC_WALL, DCATS };
enum { DS_BOX, DS_CYL, DS_PLANT, DS_CACTUS, DS_STACK, DS_LAMP, DS_SPEAKER, DS_BALL, DS_BOARD, DS_TV, DS_FAN, DS_FRAME, DS_CLOCK,
	DS_MIRROR, DS_SHELF, DS_FLAG, DS_NEON, DS_DISCO, DS_TARGET, DS_BOLT, DS_SKULL, DS_STAR, DS_HEART, DS_SMILE, DS_XMARK,
	DS_NOTE, DS_FLAME, DS_EYE, DS_TRASH, DS_VR, DS_GUN, DS_STAND, DS_CAN, DS_SWITCH, DS_ARCADE, DS_AQUA, DS_JUKE,
	DS_PRINTER, DS_P0, DS_P1, DS_P2, DS_P3, DS_P4, DS_P5, DS_TURBO }; // v39: impressora 3D e os 6 objetos impressos (P0..P5)

typedef struct {
	const char *name;
	uint8_t cat, shape;
	float w, d, h; // chão e mesa: base no centro; parede: centro do item, d = espessura
	uint32_t a, b, c;
} DCat;

#define K(n, c, s, w, d, h, a, b, cc) { n, c, s, w, d, h, a, b, cc }
static const DCat dcat[] = {
	// Chão (22)
	K("Pufe preto", DC_FLOOR, DS_CYL, .5f, .5f, .38f, 0xFF1B1C20, 0xFF6ACB1B, 0), K("Pufe verde", DC_FLOOR, DS_CYL, .5f, .5f, .38f, 0xFF3E8F14, 0xFF111214, 0),
	K("Pufe vermelho", DC_FLOOR, DS_CYL, .5f, .5f, .38f, 0xFFA01818, 0xFF111214, 0),
	K("Caixa de som grande", DC_FLOOR, DS_SPEAKER, .42f, .36f, 1.0f, 0xFF121214, 0xFF2A2C32, 0xFF7BE02A),
	K("Caixa de som pequena", DC_FLOOR, DS_SPEAKER, .3f, .26f, .55f, 0xFF121214, 0xFF2A2C32, 0xFF7BE02A),
	K("Amp de guitarra", DC_FLOOR, DS_SPEAKER, .55f, .28f, .48f, 0xFF0E0E10, 0xFF3A3A40, 0xFFE0A020),
	K("Planta", DC_FLOOR, DS_PLANT, .45f, .45f, .9f, 0xFF2A2C32, 0xFF2F8A24, 0), K("Cacto", DC_FLOOR, DS_CACTUS, .4f, .4f, .8f, 0xFFB5651D, 0xFF3A9A30, 0),
	K("Vaso grande", DC_FLOOR, DS_PLANT, .6f, .6f, 1.2f, 0xFF5A2A18, 0xFF1F6A28, 0), K("Abajur de chão", DC_FLOOR, DS_LAMP, .38f, .38f, 1.5f, 0xFF202226, 0xFFE8D090, 0),
	K("Pilha de revistas", DC_FLOOR, DS_STACK, .32f, .42f, .2f, 0xFFC02020, 0xFF2050B0, 0xFFE0C020), K("Skate", DC_FLOOR, DS_BOARD, .8f, .22f, .14f, 0xFF1B1C20, 0xFF0A0A0C, 0xFFE8E8E0),
	K("Mochila", DC_FLOOR, DS_BOX, .34f, .2f, .46f, 0xFF1E3A8A, 0xFF111214, 0xFFE0C020), K("Frigobar", DC_FLOOR, DS_BOX, .5f, .5f, .85f, 0xFFD8DCE2, 0xFF8C9099, 0xFF4A4D56),
	K("Caixa de papelão", DC_FLOOR, DS_BOX, .45f, .35f, .3f, 0xFFA67C45, 0xFF8A6430, 0xFFD8C8A0), K("Cesto de roupa", DC_FLOOR, DS_CYL, .44f, .44f, .55f, 0xFF3A6EA8, 0xFFE8E8E8, 0),
	K("Ventilador", DC_FLOOR, DS_FAN, .5f, .3f, 1.0f, 0xFF202226, 0xFF9CA3AE, 0xFFC0C6D0), K("Lixeira", DC_FLOOR, DS_CYL, .3f, .3f, .42f, 0xFF6C7078, 0xFF3A3D42, 0),
	K("Baú", DC_FLOOR, DS_BOX, .6f, .38f, .38f, 0xFF6B3A1A, 0xFF2A1408, 0xFFE0B040), K("TV pequena", DC_FLOOR, DS_TV, .5f, .42f, .42f, 0xFF22242A, 0xFF0C1620, 0xFF7FD8FF),
	K("Bola de basquete", DC_FLOOR, DS_BALL, .24f, .24f, .24f, 0xFFD2691E, 0xFF111214, 0), K("Bola de futebol", DC_FLOOR, DS_BALL, .22f, .22f, .22f, 0xFFF2F2F2, 0xFF111214, 0),
	// Mesa (22)
	K("Pilha de livros", DC_TABLE, DS_STACK, .22f, .3f, .14f, 0xFF8A1A1A, 0xFF1A3A7A, 0xFF2E6A2E), K("Pilha de CDs", DC_TABLE, DS_STACK, .13f, .13f, .08f, 0xFFC0C6D0, 0xFF8C9099, 0xFFE0E4EA),
	K("Despertador", DC_TABLE, DS_BOX, .12f, .06f, .1f, 0xFF1B1C20, 0xFFC0C6D0, 0xFF9CFF48), K("Luminária de mesa", DC_TABLE, DS_LAMP, .16f, .16f, .38f, 0xFF202226, 0xFFE8D090, 0),
	K("Lava lamp", DC_TABLE, DS_CYL, .09f, .09f, .3f, 0xFFC02020, 0xFF202226, 0), K("Globo", DC_TABLE, DS_BALL, .16f, .16f, .16f, 0xFF2F6FB0, 0xFF3A9A30, 0),
	K("Troféu", DC_TABLE, DS_CYL, .08f, .08f, .2f, 0xFFE0B040, 0xFF8A6A20, 0), K("Câmera", DC_TABLE, DS_SPEAKER, .14f, .08f, .09f, 0xFF1B1C20, 0xFF4A4D56, 0xFFC0C6D0),
	K("Lata de refri", DC_TABLE, DS_CYL, .065f, .065f, .12f, 0xFFC02020, 0xFFE8E8E8, 0), K("Pote de lanche", DC_TABLE, DS_CYL, .2f, .2f, .08f, 0xFF2E6A2E, 0xFFE0C020, 0),
	K("Fones de ouvido", DC_TABLE, DS_BOX, .16f, .14f, .04f, 0xFF1B1C20, 0xFF6ACB1B, 0), K("Caderno", DC_TABLE, DS_STACK, .16f, .22f, .03f, 0xFF7BE02A, 0xFF1B1C20, 0xFF2050B0),
	K("Vasinho", DC_TABLE, DS_PLANT, .14f, .14f, .22f, 0xFFB5651D, 0xFF3A9A30, 0), K("Cubo mágico", DC_TABLE, DS_BOX, .06f, .06f, .06f, 0xFFC02020, 0xFF2050B0, 0xFFE0C020),
	K("Bolinha antiestresse", DC_TABLE, DS_BALL, .07f, .07f, .07f, 0xFF6ACB1B, 0xFF111214, 0), K("Disquetes", DC_TABLE, DS_STACK, .09f, .09f, .05f, 0xFF2050B0, 0xFFC02020, 0xFFE0C020),
	K("Walkman", DC_TABLE, DS_SPEAKER, .1f, .04f, .13f, 0xFFC0C6D0, 0xFF2A2C32, 0xFFE0A020), K("Óculos escuros", DC_TABLE, DS_BOX, .14f, .05f, .035f, 0xFF111214, 0xFF111214, 0xFF7FD8FF),
	K("Troféu pequeno", DC_TABLE, DS_CYL, .06f, .06f, .14f, 0xFFC0C6D0, 0xFF8A6A20, 0), K("Porta-retrato", DC_TABLE, DS_BOX, .14f, .02f, .18f, 0xFF202226, 0xFF202226, 0xFFB8D8FF),
	K("Radinho", DC_TABLE, DS_SPEAKER, .2f, .1f, .12f, 0xFF3A3D42, 0xFF111214, 0xFFE0A020), K("Pote de canetas", DC_TABLE, DS_CYL, .07f, .07f, .1f, 0xFF2A2C32, 0xFF7BE02A, 0),
	// Parede (20): quadros, objetos e adesivos
	K("Relógio de parede", DC_WALL, DS_CLOCK, .36f, .04f, .36f, 0xFF111214, 0xFFE8E8E0, 0xFFC02020), K("Espelho", DC_WALL, DS_MIRROR, .5f, .03f, .8f, 0xFF2A2C32, 0xFFB8D0E0, 0x50FFFFFF),
	K("Prateleira", DC_WALL, DS_SHELF, .8f, .2f, .05f, 0xFF1B1C20, 0xFF6ACB1B, 0), K("Bandeira", DC_WALL, DS_FLAG, .9f, .02f, .6f, 0xFFC02020, 0xFFF2F2F2, 0xFF2050B0),
	K("Quadro verde", DC_WALL, DS_FRAME, .6f, .04f, .8f, 0xFF111214, 0xFF0C1A0C, 0xFF7BE02A), K("Quadro retrô", DC_WALL, DS_FRAME, .7f, .04f, .5f, 0xFF8A6A30, 0xFF1E2A44, 0xFFE0A020),
	K("Placa de neon", DC_WALL, DS_NEON, .6f, .03f, .3f, 0xFF111214, 0xFFFF3AA0, 0xFF3AD0FF), K("Bola de espelhos", DC_WALL, DS_DISCO, .3f, .3f, .3f, 0xFFB8BCC6, 0xFF8C9099, 0),
	K("Alvo de dardos", DC_WALL, DS_TARGET, .4f, .03f, .4f, 0xFF111214, 0xFFC02020, 0xFFF2F2F2), K("Adesivo: raio", DC_WALL, DS_BOLT, .3f, .01f, .3f, 0xFFFFD020, 0xFF111214, 0),
	K("Adesivo: caveira", DC_WALL, DS_SKULL, .3f, .01f, .3f, 0xFFF2F2F2, 0xFF111214, 0), K("Adesivo: estrela", DC_WALL, DS_STAR, .3f, .01f, .3f, 0xFFFFD020, 0xFFC02020, 0),
	K("Adesivo: coração", DC_WALL, DS_HEART, .3f, .01f, .3f, 0xFFE02050, 0xFFFFA0B8, 0), K("Adesivo: carinha", DC_WALL, DS_SMILE, .3f, .01f, .3f, 0xFFFFD020, 0xFF111214, 0),
	K("Adesivo: X verde", DC_WALL, DS_XMARK, .3f, .01f, .3f, 0xFF7BE02A, 0xFF4FA812, 0), K("Adesivo: nota", DC_WALL, DS_NOTE, .3f, .01f, .3f, 0xFF7FD8FF, 0xFF111214, 0),
	K("Adesivo: chama", DC_WALL, DS_FLAME, .3f, .01f, .3f, 0xFFFF7A18, 0xFFFFD020, 0), K("Adesivo: olho", DC_WALL, DS_EYE, .36f, .01f, .22f, 0xFFF2F2F2, 0xFF3AA0FF, 0xFF111214),
	K("Adesivo: alvo", DC_WALL, DS_TARGET, .24f, .01f, .24f, 0xFF111214, 0xFF6ACB1B, 0xFFF2F2F2), K("Adesivo: faixas", DC_WALL, DS_FLAG, .5f, .01f, .12f, 0xFF6ACB1B, 0xFF111214, 0xFF111214),
	// v11: no fim, para não mudar os números já salvos
	K("Lixeira", DC_FLOOR, DS_TRASH, .28f, .28f, .36f, 0xFF4A5058, 0xFF6ACB1B, 0xFFE8E8E8), K("Óculos VR", DC_TABLE, DS_VR, .20f, .13f, .10f, 0xFF16181C, 0xFF3AA0FF, 0xFF50545C),
	K("Arminha de brinquedo", DC_TABLE, DS_GUN, .22f, .07f, .13f, 0xFFFF7A18, 0xFF2E86D8, 0xFFFFD020), K("Alvo de pé", DC_FLOOR, DS_STAND, .34f, .20f, .80f, 0xFF50545C, 0xFFD02830, 0xFFF2F2F2),
	K("Alvo: lata", DC_TABLE, DS_CAN, .08f, .08f, .14f, 0xFFD02830, 0xFFC8CCD4, 0xFFF2F2F2),
	K("Nintendo Switch", DC_TABLE, DS_SWITCH, .24f, .10f, .016f, 0xFF18191C, 0xFF14B4E8, 0xFFF04048),
	// v31: também no fim, pelo mesmo motivo
	K("Disco de ouro", DC_WALL, DS_TARGET, .4f, .03f, .4f, 0xFF3A2A10, 0xFFE0B040, 0xFFFFE070), K("Neon: nota musical", DC_WALL, DS_NOTE, .6f, .02f, .6f, 0xFFFF3AA0, 0xFF111214, 0),
	K("Fliperama", DC_FLOOR, DS_ARCADE, .55f, .5f, 1.4f, 0xFF3A1A6A, 0xFF0C1620, 0xFFFF3AA0), K("Mini amplificador", DC_TABLE, DS_SPEAKER, .2f, .11f, .16f, 0xFF0E0E10, 0xFF3A3A40, 0xFFE0A020),
	K("Aquário", DC_TABLE, DS_AQUA, .4f, .2f, .26f, 0xFF16181C, 0xFF1C6AA8, 0xFFFF8020), K("Jukebox", DC_FLOOR, DS_JUKE, .6f, .4f, 1.2f, 0xFF6B2A1A, 0xFFE0B040, 0xFF3AD0FF),
	// v39: impressora 3D e objetos impressos (pequeno = mesa ou chão; grande = chão). Só saem da impressora, não da Loja.
	K("Impressora 3D", DC_TABLE, DS_PRINTER, .36f, .36f, .42f, 0xFF5A5E68, 0xFFFF7A18, 0xFF3AD0FF),
	K("Robô 3D", DC_TABLE, DS_P0, .14f, .14f, .20f, 0xFFC8CCD4, 0xFF3AA0FF, 0xFFFF7A18), K("Foguete 3D", DC_TABLE, DS_P1, .12f, .12f, .24f, 0xFFE8EAEE, 0xFFD02830, 0xFF3AD0FF),
	K("Vaso espiral 3D", DC_TABLE, DS_P2, .14f, .14f, .18f, 0xFF7B4AA0, 0xFFB88AD8, 0), K("Torre Eiffel 3D", DC_TABLE, DS_P3, .14f, .14f, .26f, 0xFF8A8F98, 0xFFB0B6C0, 0),
	K("Gatinho 3D", DC_TABLE, DS_P4, .14f, .14f, .17f, 0xFFFF9A30, 0xFFFFD090, 0xFF111214), K("Engrenagem 3D", DC_TABLE, DS_P5, .16f, .16f, .06f, 0xFFE0B040, 0xFF8A6A20, 0),
	K("Robô 3D grande", DC_FLOOR, DS_P0, .5f, .5f, .9f, 0xFFC8CCD4, 0xFF3AA0FF, 0xFFFF7A18), K("Foguete 3D grande", DC_FLOOR, DS_P1, .4f, .4f, 1.1f, 0xFFE8EAEE, 0xFFD02830, 0xFF3AD0FF),
	K("Vaso espiral grande", DC_FLOOR, DS_P2, .45f, .45f, .8f, 0xFF7B4AA0, 0xFFB88AD8, 0), K("Torre Eiffel grande", DC_FLOOR, DS_P3, .5f, .5f, 1.3f, 0xFF8A8F98, 0xFFB0B6C0, 0),
	K("Gatinho grande", DC_FLOOR, DS_P4, .5f, .5f, .7f, 0xFFFF9A30, 0xFFFFD090, 0xFF111214), K("Engrenagem grande", DC_FLOOR, DS_P5, .6f, .6f, .2f, 0xFFE0B040, 0xFF8A6A20, 0),
	// v43: turbo de carro (decoração), no fim: o save guarda o número do item
	K("Turbo de carro", DC_TABLE, DS_TURBO, .16f, .16f, .22f, 0xFF7A5238, 0xFFB8BEC8, 0xFF3AD0FF),
	K("Turbo de carro grande", DC_FLOOR, DS_TURBO, .5f, .5f, .9f, 0xFF8A3A28, 0xFFC8CCD4, 0xFFFF7A18),
};
#undef K
#define NDC ((int)(sizeof dcat / sizeof dcat[0]))
#define MAXD 96
#define INV_MAX 3 // quantas peças de cada item o jogador tem

typedef struct {
	uint8_t id;
	bool used;
	float x, y, z, rot; // parede: y = altura do centro
} Deco;
static Deco decos[MAXD];
static uint16_t down[MAXD]; // quadros até o alvo atingido voltar
static struct { int mode, aim, score, shot, scene, bin, deleted; } toy; // room_toys.h

static bool is_target(int shape) { return shape == DS_TARGET || shape == DS_STAND || shape == DS_CAN; }
static bool is_printed(int shape) { return shape >= DS_P0 && shape <= DS_P5; }
// v39: estado da impressora 3D (lógica em room_print.h)
static struct { int model, big, total, left; bool busy, done, given, menu, confirm; int sel; } pr;

// ---------------------------------------------------------------------------------------------------------------
// Papel de parede (parte de cima das paredes; o lambri preto fica).
#define PAPERS 11
static const struct {
	const char *name;
	uint32_t a, b;
	uint8_t pat; // 1 liso, 2 listras verticais, 3 xadrez, 4 bolinhas, 5 listras horizontais
} paper_def[PAPERS] = { { "Original", 0, 0, 0 }, { "Preto liso", 0xFF141416, 0xFF141416, 1 }, { "Verde listrado", 0xFF1E4012, 0xFF2C5A1A, 2 },
	{ "Azul xadrez", 0xFF111C36, 0xFF1B2C58, 3 }, { "Vermelho listrado", 0xFF3C0F12, 0xFF5A1519, 2 }, { "Roxo bolinhas", 0xFF241236, 0xFF4A2A70, 4 },
	{ "Laranja listrado", 0xFF3A2008, 0xFF58320D, 5 }, { "Concreto", 0xFF3A3C42, 0xFF3A3C42, 1 }, { "Xadrez cinza", 0xFF121214, 0xFF28292E, 3 },
	{ "Rosa bolinhas", 0xFF35111F, 0xFF7A2850, 4 }, { "Gelo", 0xFFB4B8C0, 0xFFB4B8C0, 1 } };
static int paper;

static bool deco_paper(V3 o, V3 u, float len)
{
	if (paper <= 0 || paper >= PAPERS)
		return false;
	const uint32_t a = paper_def[paper].a, b = paper_def[paper].b;
	const float y0 = 1.045f, y1 = RH - 0.14f;
	switch (paper_def[paper].pat) {
	case 2: {
		const int n = (int)(len / 0.22f);
		for (int i = 0; i < n; i++)
			band(o, u, len * (float)i / (float)n, len * (float)(i + 1) / (float)n, y0, y1, (i & 1) ? b : a, (i & 1) ? b : a, 1, 2);
		break;
	}
	case 3: {
		const int n = (int)(len / 0.4f);
		const float ch = (y1 - y0) / 4.0f;
		for (int i = 0; i < n; i++)
			for (int j = 0; j < 4; j++) {
				const uint32_t c = ((i + j) & 1) ? b : a;
				band(o, u, len * (float)i / (float)n, len * (float)(i + 1) / (float)n, y0 + ch * (float)j, y0 + ch * (float)(j + 1), c, c, 1, 1);
			}
		break;
	}
	case 5:
		for (int j = 0; j < 7; j++) {
			const uint32_t c = (j & 1) ? b : a;
			band(o, u, 0, len, y0 + (y1 - y0) * (float)j / 7.0f, y0 + (y1 - y0) * (float)(j + 1) / 7.0f, c, c, 2, 1);
		}
		break;
	default:
		band(o, u, 0, len, y0, y1, a, a, 2, 3);
		if (paper_def[paper].pat == 4) {
			const int n = (int)(len / 0.5f);
			for (int i = 0; i < n; i++)
				for (int j = 0; j < 3; j++) {
					const float s = len * ((float)i + 0.5f) / (float)n, h = y0 + (y1 - y0) * ((float)j + 0.5f + ((i & 1) ? 0.5f : 0.0f) * 0.0f) / 3.0f;
					disc(wp(o, u, s, h), v3(u.x * 0.07f, 0, u.z * 0.07f), v3(0, 0.07f, 0), b, 1.0f);
				}
		}
	}
	return true;
}

// ---------------------------------------------------------------------------------------------------------------
// Desenho dos itens (coordenadas locais; câmera já levada para o espaço local por draw_deco).
static void dseg(float x0, float y0, float x1, float y1, float t, uint32_t col, float z, float lit)
{
	float nx = -(y1 - y0), ny = x1 - x0;
	const float l = sqrtf(nx * nx + ny * ny) + 1e-6f;
	nx *= t * 0.5f / l;
	ny *= t * 0.5f / l;
	quad(v3(x0 + nx, y0 + ny, z), v3(x1 + nx, y1 + ny, z), v3(x1 - nx, y1 - ny, z), v3(x0 - nx, y0 - ny, z), col, lit);
}

static void dpoly(const float (*pt)[2], int n, float rx, float ry, float oy, uint32_t col, float z)
{
	V3 p[12];
	for (int i = 0; i < n && i < 12; i++)
		p[i] = v3(pt[i][0] * rx, pt[i][1] * ry + oy, z);
	poly(p, n, col, 1.0f);
}

static void ddisc(float x, float y, float z, float rx, float ry, uint32_t col, float lit)
{
	disc(v3(x, y, z), v3(rx, 0, 0), v3(0, ry, 0), col, lit);
}

static int pr_id(int m, int big) // índice no acervo do objeto m (0 a 5), pequeno ou grande
{
	for (int i = 0; i < NDC; i++)
		if (dcat[i].shape == DS_P0 + m && dcat[i].cat == (big ? DC_FLOOR : DC_TABLE))
			return i;
	return 0;
}
static uint32_t pr_color_a(void) { return dcat[pr_id(pr.model, 0)].a; }
static uint32_t pr_color_b(void) { return dcat[pr_id(pr.model, 0)].b; }
static uint32_t pr_color_c(void) { return dcat[pr_id(pr.model, 0)].c; }

// v39: objetos impressos. Modelo m (0 a 5) com largura w, altura h, base em (ox, y0, oz). Também serve para a peça crescendo na mesa.
static void pmodel(int m, float ox, float y0, float oz, float w, float h, uint32_t a, uint32_t b, uint32_t c)
{
	const float hw = w * 0.5f;
	switch (m) {
	case 0: // robô: pernas, tronco, cabeça com olhos e antena, braços
		box(ox - 0.26f * w, y0, oz - 0.14f * w, ox - 0.06f * w, y0 + 0.25f * h, oz + 0.14f * w, b, 1);
		box(ox + 0.06f * w, y0, oz - 0.14f * w, ox + 0.26f * w, y0 + 0.25f * h, oz + 0.14f * w, b, 1);
		box(ox - 0.34f * w, y0 + 0.25f * h, oz - 0.22f * w, ox + 0.34f * w, y0 + 0.62f * h, oz + 0.22f * w, a, 2);
		box(ox - 0.5f * w, y0 + 0.30f * h, oz - 0.07f * w, ox - 0.34f * w, y0 + 0.58f * h, oz + 0.07f * w, b, 1);
		box(ox + 0.34f * w, y0 + 0.30f * h, oz - 0.07f * w, ox + 0.5f * w, y0 + 0.58f * h, oz + 0.07f * w, b, 1);
		box(ox - 0.24f * w, y0 + 0.64f * h, oz - 0.2f * w, ox + 0.24f * w, y0 + 0.86f * h, oz + 0.2f * w, a, 2);
		qz(ox - 0.17f * w, ox - 0.07f * w, y0 + 0.72f * h, y0 + 0.78f * h, oz + 0.2f * w + 0.002f, 1, b, -1.0f);
		qz(ox + 0.07f * w, ox + 0.17f * w, y0 + 0.72f * h, y0 + 0.78f * h, oz + 0.2f * w + 0.002f, 1, b, -1.0f);
		qz(ox - 0.14f * w, ox + 0.14f * w, y0 + 0.43f * h, y0 + 0.52f * h, oz + 0.22f * w + 0.002f, 1, c, 1.0f);
		tube_y(ox, oz, 0.02f * w, 0.02f * w, y0 + 0.86f * h, y0 + 0.96f * h, b, 4, 1.0f);
		box(ox - 0.04f * w, y0 + 0.96f * h, oz - 0.04f * w, ox + 0.04f * w, y0 + h, oz + 0.04f * w, c, 1);
		break;
	case 1: // foguete: corpo, nariz, 4 aletas e janela
		tube_y(ox, oz, 0.26f * w, 0.26f * w, y0 + 0.06f * h, y0 + 0.64f * h, a, 10, 1.0f);
		tube_y(ox, oz, 0.26f * w, 0.02f * w, y0 + 0.64f * h, y0 + h, b, 10, 1.0f);
		for (int i = 0; i < 2; i++) {
			const float t = i ? 1.0f : -1.0f;
			box(ox + t * 0.26f * w, y0, oz - 0.04f * w, ox + t * 0.5f * w, y0 + 0.3f * h, oz + 0.04f * w, b, 1);
			box(ox - 0.04f * w, y0, oz + t * 0.26f * w, ox + 0.04f * w, y0 + 0.3f * h, oz + t * 0.5f * w, b, 1);
		}
		tube_y(ox, oz, 0.2f * w, 0.14f * w, y0, y0 + 0.06f * h, c, 8, 1.0f);
		qz(ox - 0.08f * w, ox + 0.08f * w, y0 + 0.44f * h, y0 + 0.56f * h, oz + 0.26f * w, 1, c, 1.0f);
		break;
	case 2: // vaso espiral: anéis que oscilam de tamanho
		for (int i = 0; i < 8; i++) {
			const float r0 = hw * (0.62f + 0.3f * sinf((float)i * 0.9f)), r1 = hw * (0.62f + 0.3f * sinf((float)(i + 1) * 0.9f));
			tube_y(ox, oz, r0, r1, y0 + h * (float)i / 8.0f, y0 + h * (float)(i + 1) / 8.0f, (i & 1) ? b : a, 12, 1.0f);
		}
		break;
	case 3: // torre Eiffel: três lances e duas plataformas
		tube_y(ox, oz, 0.5f * w, 0.3f * w, y0, y0 + 0.3f * h, a, 4, 1.0f);
		box(ox - 0.33f * w, y0 + 0.3f * h, oz - 0.33f * w, ox + 0.33f * w, y0 + 0.34f * h, oz + 0.33f * w, b, 1);
		tube_y(ox, oz, 0.22f * w, 0.14f * w, y0 + 0.34f * h, y0 + 0.7f * h, a, 4, 1.0f);
		box(ox - 0.17f * w, y0 + 0.7f * h, oz - 0.17f * w, ox + 0.17f * w, y0 + 0.73f * h, oz + 0.17f * w, b, 1);
		tube_y(ox, oz, 0.1f * w, 0.02f * w, y0 + 0.73f * h, y0 + h, a, 4, 1.0f);
		break;
	case 4: // gatinho: corpo, cabeça, orelhas, rabo e olhos
		tube_y(ox, oz, 0.34f * w, 0.28f * w, y0, y0 + 0.46f * h, a, 10, 1.0f);
		tube_y(ox, oz + 0.04f * w, 0.28f * w, 0.24f * w, y0 + 0.46f * h, y0 + 0.78f * h, a, 10, 1.0f);
		tube_y(ox - 0.17f * w, oz + 0.04f * w, 0.09f * w, 0.01f * w, y0 + 0.74f * h, y0 + h, a, 4, 1.0f);
		tube_y(ox + 0.17f * w, oz + 0.04f * w, 0.09f * w, 0.01f * w, y0 + 0.74f * h, y0 + h, a, 4, 1.0f);
		tube_y(ox + 0.36f * w, oz - 0.1f * w, 0.06f * w, 0.04f * w, y0 + 0.06f * h, y0 + 0.62f * h, b, 6, 1.0f);
		qz(ox - 0.14f * w, ox - 0.06f * w, y0 + 0.58f * h, y0 + 0.66f * h, oz + 0.28f * w + 0.002f, 1, c, -1.0f);
		qz(ox + 0.06f * w, ox + 0.14f * w, y0 + 0.58f * h, y0 + 0.66f * h, oz + 0.28f * w + 0.002f, 1, c, -1.0f);
		qz(ox - 0.14f * w, ox + 0.14f * w, y0 + 0.15f * h, y0 + 0.4f * h, oz + 0.33f * w, 1, b, 1.0f);
		break;
	default: // engrenagem: disco com dentes e furo
		tube_y(ox, oz, 0.34f * w, 0.34f * w, y0, y0 + h, a, 14, 1.0f);
		for (int i = 0; i < 8; i++) {
			const float an = (float)i * 0.7854f, tx = ox + cosf(an) * 0.42f * w, tz = oz + sinf(an) * 0.42f * w;
			box(tx - 0.07f * w, y0, tz - 0.07f * w, tx + 0.07f * w, y0 + h, tz + 0.07f * w, b, 1);
		}
		if (rm.ey > y0 + h)
			disc(v3(ox, y0 + h + 0.001f, oz), v3(0.12f * w, 0, 0), v3(0, 0, 0.12f * w), 0xFF101114, 1.0f);
		break;
	}
}

// v39: impressora 3D (cartesiana). O pórtico sobe com a camada, o bico anda em vaivém, a peça cresce na mesa e a tela mostra o progresso.
static void printer_draw(const DCat *k)
{
	const float w = k->w, d = k->d, h = k->h, hw = w * 0.5f, hd = d * 0.5f;
	const float prog = pr.busy ? 1.0f - (float)pr.left / (float)(pr.total > 0 ? pr.total : 1) : (pr.done ? 1.0f : 0.0f);
	const bool shown = pr.busy || pr.done;
	const DCat *const small = &dcat[pr_id(pr.model, 0)]; // a peça no leito tem o tamanho da versão pequena
	const float obj_h = small->h, obj_w = small->w, bed = 0.062f;
	const uint32_t fil = shown ? pr_color_a() : 0xFF8A8F98;
	box(-hw, 0, -hd, hw, 0.05f, hd, k->a, 2);
	box(-hw * 0.96f, 0.05f, -hd * 0.96f, hw * 0.96f, 0.058f, hd * 0.96f, shade(k->a, 0.8f), 1);
	qz(-hw * 0.5f, hw * 0.5f, 0.008f, 0.044f, hd + 0.003f, 1, 0xFF101820, 1.0f);
	if (shown) {
		qz(-hw * 0.45f, -hw * 0.45f + hw * 0.9f * prog, 0.016f, 0.036f, hd + 0.004f, 1, pr.done ? 0xFF58E040 : k->c, -1.0f);
		if (pr.done)
			qz(hw * 0.62f, hw * 0.84f, 0.014f, 0.038f, hd + 0.004f, 1, 0xFF58E040, -1.0f);
	} else {
		qz(-hw * 0.45f, hw * 0.45f, 0.022f, 0.03f, hd + 0.004f, 1, shade(k->c, 0.35f), -1.0f);
	}
	box(-hw * 0.86f, bed, -hd * 0.86f, hw * 0.86f, bed + 0.006f, hd * 0.7f, 0xFF1C1E24, 1); // mesa de impressão
	box(-hw * 0.8f, 0.05f, -hd * 0.94f, -hw * 0.68f, h, -hd * 0.74f, k->a, 1);
	box(hw * 0.68f, 0.05f, -hd * 0.94f, hw * 0.8f, h, -hd * 0.74f, k->a, 1);
	box(-hw * 0.8f, h - 0.035f, -hd * 0.94f, hw * 0.8f, h, -hd * 0.74f, k->a, 1);
	if (shown) // peça: cresce por camadas
		pmodel(pr.model, 0.0f, bed + 0.006f, -hd * 0.08f, obj_w, obj_h * (prog < 0.02f ? 0.02f : prog), pr_color_a(), pr_color_b(), pr_color_c());
	const float top = bed + 0.006f + obj_h * prog;
	const float yg = pr.busy ? top + 0.04f : h - 0.075f;
	box(-hw * 0.8f, yg, -hd * 0.9f, hw * 0.8f, yg + 0.022f, -hd * 0.76f, k->b, 1); // pórtico
	float cx = hw * 0.62f, cz = -hd * 0.5f;
	if (pr.busy) {
		const float t = (float)rm.frame;
		const float tri = fabsf(fmodf(t * 0.014f, 2.0f) - 1.0f) * 2.0f - 1.0f; // vaivém rápido
		const float tri2 = fabsf(fmodf(t * 0.0021f, 2.0f) - 1.0f) * 2.0f - 1.0f; // avança devagar
		cx = tri * obj_w * 0.5f;
		cz = -hd * 0.08f + tri2 * obj_w * 0.4f;
	}
	box(cx - 0.03f, yg - 0.012f, -hd * 0.9f, cx + 0.03f, yg + 0.03f, -hd * 0.74f, k->a, 1); // carro do bico
	box(cx - 0.012f, yg - 0.008f, -hd * 0.74f, cx + 0.012f, yg + 0.012f, cz, k->a, 1);
	tube_y(cx, cz, 0.014f, 0.004f, yg - 0.03f, yg - 0.004f, pr.busy ? 0xFFFF7A18 : 0xFF8A8F98, 6, pr.busy ? -1.0f : 1.0f);
	tube_y(0, -hd * 0.8f, 0.07f, 0.07f, h, h + 0.05f, fil, 12, 1.0f); // carretel de filamento
	tube_y(0, -hd * 0.8f, 0.02f, 0.02f, h + 0.0005f, h + 0.051f, 0xFF101114, 6, 1.0f);
}

static void dshape(const DCat *k)
{
	const float w = k->w, d = k->d, h = k->h, hw = w * 0.5f, hd = d * 0.5f;
	const uint32_t a = k->a, b = k->b, c = k->c;
	const float z = d + 0.004f, r = fminf(w, h) * 0.5f; // z: frente dos itens de parede
	switch (k->shape) {
	case DS_BOX:
		box(-hw, 0, -hd, hw, h, hd, a, 2);
		if (b != a)
			box(-hw - 0.004f, h * 0.9f, -hd - 0.004f, hw + 0.004f, h, hd + 0.004f, b, 1);
		if (c)
			qz(-hw * 0.45f, hw * 0.45f, h * 0.42f, h * 0.55f, hd + 0.003f, 1, c, 1.0f);
		break;
	case DS_CYL:
		tube_y(0, 0, hw, hw, 0, h, a, 10, 1.0f);
		tube_y(0, 0, hw + 0.004f, hw + 0.004f, h * 0.42f, h * 0.56f, b, 10, 1.0f);
		break;
	case DS_PLANT:
		tube_y(0, 0, w * 0.36f, w * 0.46f, 0, h * 0.3f, a, 8, 1.0f);
		for (int i = 0; i < 7; i++) {
			const float an = (float)i * 0.8976f, ca = cosf(an), sa = sinf(an);
			const V3 base = v3(0, h * 0.3f, 0), tip = v3(ca * w * 0.8f, h, sa * w * 0.8f);
			poly((V3[]){ v3(-sa * w * 0.14f, h * 0.3f, ca * w * 0.14f), tip, v3(sa * w * 0.14f, h * 0.3f, -ca * w * 0.14f), base }, 3, (i & 1) ? shade(b, 0.8f) : b, 1.0f);
		}
		break;
	case DS_CACTUS:
		tube_y(0, 0, w * 0.34f, w * 0.42f, 0, h * 0.24f, a, 8, 1.0f);
		tube_y(0, 0, w * 0.2f, w * 0.2f, h * 0.24f, h, b, 8, 1.0f);
		tube_y(w * 0.26f, 0, w * 0.07f, w * 0.07f, h * 0.5f, h * 0.78f, b, 6, 1.0f);
		box(w * 0.07f, h * 0.5f, -w * 0.06f, w * 0.26f, h * 0.58f, w * 0.06f, b, 1);
		break;
	case DS_STACK: {
		const int n = (int)fmaxf(1.0f, fminf(8.0f, h / 0.03f));
		const float lh = h / (float)n;
		for (int i = 0; i < n; i++) {
			const float off = (hash01((uint32_t)i * 7u + (uint32_t)(k->a & 255u)) - 0.5f) * w * 0.12f;
			box(-hw + off, lh * (float)i, -hd, hw + off, lh * (float)(i + 1), hd, i % 3 == 0 ? a : (i % 3 == 1 ? b : c), 1);
		}
		break;
	}
	case DS_LAMP:
		tube_y(0, 0, hw * 0.55f, hw * 0.45f, 0, h * 0.05f, a, 8, 1.0f);
		tube_y(0, 0, 0.012f, 0.012f, h * 0.05f, h * 0.74f, a, 5, 1.0f);
		tube_y(0, 0, hw, hw * 0.6f, h * 0.7f, h, b, 10, -1.0f);
		break;
	case DS_SPEAKER:
		box(-hw, 0, -hd, hw, h, hd, a, 2);
		if (w > 0.3f) {
			dz(0, h * 0.3f, hd + 0.004f, fminf(w, h) * 0.32f, 1, b, 1.0f);
			dz(0, h * 0.72f, hd + 0.004f, fminf(w, h) * 0.17f, 1, b, 1.0f);
			dz(0, h * 0.3f, hd + 0.006f, fminf(w, h) * 0.09f, 1, c, 1.0f);
		} else {
			dz(0, h * 0.5f, hd + 0.004f, fminf(w, h) * 0.34f, 1, b, 1.0f);
			dz(0, h * 0.5f, hd + 0.006f, fminf(w, h) * 0.14f, 1, c, 1.0f);
		}
		break;
	case DS_BALL:
		ball(v3(0, hw, 0), hw, a);
		tube_y(0, 0, hw * 0.98f, hw * 0.98f, hw * 0.94f, hw * 1.06f, b, 12, 1.0f);
		break;
	case DS_BOARD:
		box(-hw, 0.04f, -hd, hw, 0.055f, hd, a, 1);
		box(-hw, 0.055f, -hd, hw, 0.058f, hd, b, 1);
		for (int i = 0; i < 4; i++)
			box((i & 1 ? 1 : -1) * hw * 0.66f - 0.025f, 0, (i & 2 ? 1 : -1) * hd * 0.7f - 0.025f, (i & 1 ? 1 : -1) * hw * 0.66f + 0.025f, 0.04f,
				(i & 2 ? 1 : -1) * hd * 0.7f + 0.025f, c, 1);
		break;
	case DS_TV:
		box(-hw, 0, -hd, hw, h, hd, a, 2);
		qz(-hw * 0.78f, hw * 0.78f, h * 0.18f, h * 0.88f, hd + 0.003f, 1, b, 1.0f);
		qz(-hw * 0.7f, -hw * 0.2f, h * 0.55f, h * 0.82f, hd + 0.005f, 1, 0x28FFFFFF, -1.0f);
		qz(hw * 0.3f, hw * 0.7f, h * 0.06f, h * 0.12f, hd + 0.003f, 1, c, -1.0f);
		break;
	case DS_ARCADE: // gabinete com letreiro, tela com jogo animado, manche e botões
		box(-hw, 0, -hd, hw, h * 0.5f, hd, a, 2);
		box(-hw, h * 0.5f, -hd, hw, h, hd * 0.4f, a, 2);
		box(-hw, h * 0.5f, hd * 0.4f, hw, h * 0.56f, hd, 0xFF16181C, 1);
		qz(-hw * 0.9f, hw * 0.9f, h * 0.86f, h * 0.97f, hd * 0.4f + 0.003f, 1, c, -1.0f);
		qz(-hw * 0.8f, hw * 0.8f, h * 0.60f, h * 0.83f, hd * 0.4f + 0.003f, 1, b, -1.0f);
		{
			const float k = (float)(rm.frame % 120u) / 120.0f, bx = -hw * 0.7f + hw * 1.3f * (k < 0.5f ? 2.0f * k : 2.0f - 2.0f * k);
			qz(bx, bx + 0.03f, h * 0.70f, h * 0.70f + 0.03f, hd * 0.4f + 0.005f, 1, 0xFF9CFF48, -1.0f);
		}
		box(-hw * 0.5f, h * 0.56f, hd * 0.68f, -hw * 0.4f, h * 0.62f, hd * 0.76f, 0xFFD02830, 1);
		box(hw * 0.1f, h * 0.56f, hd * 0.65f, hw * 0.3f, h * 0.575f, hd * 0.8f, 0xFFFFD020, 1);
		box(hw * 0.45f, h * 0.56f, hd * 0.65f, hw * 0.65f, h * 0.575f, hd * 0.8f, 0xFF3AD0FF, 1);
		break;
	case DS_AQUA: // peixes nadando
		box(-hw, 0, -hd, hw, h * 0.12f, hd, a, 1);
		qz(-hw, hw, h * 0.12f, h * 0.9f, hd * 0.9f, 1, b, -1.0f);
		for (int i = 0; i < 3; i++) {
			const float k = (float)((rm.frame + (uint32_t)i * 137u) % 400u) / 400.0f;
			const float x = -hw * 0.8f + hw * 1.4f * (k < 0.5f ? 2.0f * k : 2.0f - 2.0f * k), y = h * (0.25f + 0.2f * (float)i);
			qz(x, x + hw * 0.22f, y, y + h * 0.09f, hd * 0.9f + 0.003f, 1, i == 1 ? 0xFFFFE040 : c, -1.0f);
		}
		box(-hw, h * 0.9f, -hd, hw, h, hd, a, 1);
		break;
	case DS_TURBO: // v43: turbina (quente) embaixo, cartucho, compressor polido e entrada com anel colorido
		box(-hw, 0, -hd, hw, h * 0.06f, hd, 0xFF2A2C32, 1);
		tube_y(0, 0, hw * 0.78f, hw * 0.78f, h * 0.06f, h * 0.38f, a, 12, 1.0f);
		tube_y(0, 0, hw * 0.84f, hw * 0.84f, h * 0.30f, h * 0.34f, 0xFF8A8F98, 12, 1.0f);
		box(hw * 0.5f, h * 0.14f, -hd * 0.25f, hw, h * 0.28f, hd * 0.25f, 0xFF3A3C42, 1);
		tube_y(0, 0, hw * 0.30f, hw * 0.30f, h * 0.38f, h * 0.52f, 0xFF30323A, 10, 1.0f);
		tube_y(0, 0, hw * 0.92f, hw * 0.62f, h * 0.52f, h * 0.80f, b, 12, 1.0f);
		tube_y(0, 0, hw * 0.95f, hw * 0.95f, h * 0.62f, h * 0.65f, c, 12, -1.0f);
		tube_y(0, 0, hw * 0.38f, hw * 0.38f, h * 0.80f, h * 0.96f, b, 10, 1.0f);
		disc(v3(0, h * 0.96f, 0), v3(hw * 0.38f, 0, 0), v3(0, 0, hw * 0.38f), 0xFF050506, 1.0f);
		break;
	case DS_PRINTER:
		printer_draw(k);
		break;
	case DS_P0: case DS_P1: case DS_P2: case DS_P3: case DS_P4: case DS_P5:
		pmodel(k->shape - DS_P0, 0.0f, 0.0f, 0.0f, w, h, a, b, c);
		break;
	case DS_JUKE: // luzes que correm
		box(-hw, 0, -hd, hw, h * 0.85f, hd, a, 2);
		box(-hw * 0.75f, h * 0.85f, -hd, hw * 0.75f, h, hd, b, 1);
		qz(-hw * 0.65f, hw * 0.65f, h * 0.55f, h * 0.8f, hd + 0.003f, 1, 0xFF101820, 1.0f);
		for (int i = 0; i < 7; i++) {
			const float y = h * (0.1f + 0.1f * (float)i);
			const uint32_t on = ((uint32_t)i + rm.frame / 12u) % 3u == 0u ? c : ((uint32_t)i + rm.frame / 12u) % 3u == 1u ? 0xFFFF3AA0 : b;
			qz(-hw * 0.92f, -hw * 0.76f, y, y + h * 0.07f, hd + 0.004f, 1, on, -1.0f);
			qz(hw * 0.76f, hw * 0.92f, y, y + h * 0.07f, hd + 0.004f, 1, on, -1.0f);
		}
		for (int i = 0; i < 4; i++)
			qz(-hw * 0.5f, hw * 0.5f, h * (0.12f + 0.09f * (float)i), h * (0.15f + 0.09f * (float)i), hd + 0.004f, 1, b, 1.0f);
		break;
	case DS_FAN: {
		tube_y(0, 0, hw * 0.4f, hw * 0.4f, 0, 0.03f, a, 8, 1.0f);
		tube_y(0, 0, 0.014f, 0.014f, 0.03f, h * 0.72f, a, 5, 1.0f);
		const float cy = h * 0.82f, rr = hw * 0.92f, an = (float)rm.frame * 0.35f;
		ddisc(0, cy, 0.0f, rr, rr, 0x40C0C6D0, 1.0f);
		for (int i = 0; i < 3; i++) {
			const float t = an + (float)i * 2.0944f;
			poly((V3[]){ v3(0, cy, 0.01f), v3(cosf(t - 0.4f) * rr * 0.9f, cy + sinf(t - 0.4f) * rr * 0.9f, 0.01f), v3(cosf(t + 0.4f) * rr * 0.9f, cy + sinf(t + 0.4f) * rr * 0.9f, 0.01f) }, 3, c, 1.0f);
		}
		ddisc(0, cy, 0.02f, 0.03f, 0.03f, b, 1.0f);
		break;
	}
	case DS_FRAME:
		box(-hw, -h * 0.5f, 0, hw, h * 0.5f, d, a, 1);
		qz(-hw + 0.03f, hw - 0.03f, -h * 0.5f + 0.03f, h * 0.5f - 0.03f, d + 0.002f, 1, b, 1.0f);
		ddisc(0, 0.02f, d + 0.004f, r * 0.45f, r * 0.45f, c, -1.0f);
		qz(-hw * 0.6f, hw * 0.6f, -h * 0.36f, -h * 0.3f, d + 0.004f, 1, c, -1.0f);
		break;
	case DS_CLOCK: {
		ddisc(0, 0, z, hw, hw, a, 1.0f);
		ddisc(0, 0, z + 0.002f, hw * 0.88f, hw * 0.88f, b, 1.0f);
		for (int i = 0; i < 12; i++)
			ddisc(sinf((float)i * 0.5236f) * hw * 0.76f, cosf((float)i * 0.5236f) * hw * 0.76f, z + 0.004f, 0.012f, 0.012f, a, 1.0f);
		dseg(0, 0, sinf(5.32f) * hw * 0.5f, cosf(5.32f) * hw * 0.5f, 0.022f, a, z + 0.006f, 1.0f);
		dseg(0, 0, sinf(1.05f) * hw * 0.75f, cosf(1.05f) * hw * 0.75f, 0.014f, a, z + 0.007f, 1.0f);
		{
			const float sa = (float)(rm.frame % 3600u) * 0.01047f;
			dseg(0, 0, sinf(sa) * hw * 0.8f, cosf(sa) * hw * 0.8f, 0.006f, c, z + 0.008f, 1.0f);
		}
		break;
	}
	case DS_MIRROR:
		box(-hw, -h * 0.5f, 0, hw, h * 0.5f, d, a, 1);
		qz(-hw + 0.03f, hw - 0.03f, -h * 0.5f + 0.03f, h * 0.5f - 0.03f, d + 0.002f, 1, b, 1.0f);
		poly((V3[]){ v3(-hw * 0.7f, -h * 0.1f, d + 0.004f), v3(-hw * 0.2f, -h * 0.1f, d + 0.004f), v3(hw * 0.55f, h * 0.38f, d + 0.004f), v3(hw * 0.05f, h * 0.38f, d + 0.004f) }, 4, c, -1.0f);
		break;
	case DS_SHELF:
		box(-hw, -h * 0.5f, 0, hw, h * 0.5f, d, a, 1);
		qz(-hw, hw, -h * 0.5f, -h * 0.5f + 0.012f, d + 0.002f, 1, b, -1.0f);
		box(-hw * 0.7f, -h * 0.5f - 0.07f, 0, -hw * 0.7f + 0.03f, -h * 0.5f, d * 0.85f, b, 1);
		box(hw * 0.7f - 0.03f, -h * 0.5f - 0.07f, 0, hw * 0.7f, -h * 0.5f, d * 0.85f, b, 1);
		break;
	case DS_FLAG: {
		const int n = h > 0.3f ? 5 : 3;
		for (int i = 0; i < n; i++)
			qz(-hw, hw, h * 0.5f - h * (float)(i + 1) / (float)n, h * 0.5f - h * (float)i / (float)n, z, 1, (i & 1) ? b : a, 1.0f);
		if (h > 0.3f)
			qz(-hw, -hw + w * 0.4f, h * 0.5f - h * 0.55f, h * 0.5f, z + 0.002f, 1, c, 1.0f);
		break;
	}
	case DS_NEON:
		box(-hw, -h * 0.5f, 0, hw, h * 0.5f, d, a, 1);
		qz(-hw, hw, -h * 0.5f, h * 0.5f, d + 0.002f, 1, (b & 0x00FFFFFFu) | 0x40000000u, -1.0f);
		dseg(-hw * 0.85f, -h * 0.36f, hw * 0.85f, -h * 0.36f, 0.02f, b, z, -1.0f);
		dseg(-hw * 0.85f, h * 0.36f, hw * 0.85f, h * 0.36f, 0.02f, b, z, -1.0f);
		dseg(-hw * 0.6f, -h * 0.2f, hw * 0.1f, h * 0.2f, 0.024f, c, z, -1.0f);
		dseg(-hw * 0.1f, -h * 0.2f, hw * 0.6f, h * 0.2f, 0.024f, c, z, -1.0f);
		break;
	case DS_DISCO:
		ball(v3(0, 0, d * 0.5f), hw, a);
		for (int i = -1; i <= 1; i++)
			tube_y(0, d * 0.5f, hw * sqrtf(1.0f - 0.5f * (float)(i * i)) + 0.003f, hw * sqrtf(1.0f - 0.5f * (float)(i * i)) + 0.003f, (float)i * hw * 0.55f - 0.03f,
				(float)i * hw * 0.55f + 0.03f, b, 12, 1.0f);
		break;
	case DS_TRASH:
		tube_y(0, 0, hw * 0.8f, hw, 0, h * 0.9f, a, 10, 1.0f);
		tube_y(0, 0, hw * 1.08f, hw * 1.08f, h * 0.9f, h, b, 10, 1.0f);
		disc(v3(0, h, 0), v3(hw * 1.08f, 0, 0), v3(0, 0, hw * 1.08f), c, 0.5f);
		break;
	case DS_VR:
		box(-hw, 0.02f, -hd * 0.4f, hw, h, hd, a, 1);
		box(-hw * 0.8f, 0.04f, hd, hw * 0.8f, h * 0.75f, hd + 0.006f, b, 1);
		box(-hw * 0.9f, 0.03f, -hd, -hw * 0.7f, h * 0.6f, -hd * 0.4f, c, 1);
		box(hw * 0.7f, 0.03f, -hd, hw * 0.9f, h * 0.6f, -hd * 0.4f, c, 1);
		break;
	case DS_GUN:
		box(-hw * 0.6f, h * 0.5f, -hd, hw * 0.7f, h, hd, a, 1);
		box(hw * 0.7f, h * 0.65f, -hd * 0.6f, hw, h * 0.9f, hd * 0.6f, b, 1);
		box(-hw * 0.5f, 0, -hd * 0.8f, -hw * 0.15f, h * 0.5f, hd * 0.8f, b, 1);
		box(-hw * 0.1f, h * 0.3f, -hd * 0.2f, hw * 0.05f, h * 0.5f, hd * 0.2f, c, 1);
		break;
	case DS_STAND:
		box(-hw * 0.6f, 0, -hd, hw * 0.6f, 0.03f, hd, a, 1);
		box(-0.02f, 0.03f, -0.02f, 0.02f, h - w, 0.02f, a, 1);
		for (int i = 0; i < 4; i++)
			disc(v3(0, h - hw, 0.025f + 0.001f * (float)i), v3(hw * (1.0f - 0.25f * (float)i), 0, 0), v3(0, hw * (1.0f - 0.25f * (float)i), 0), i & 1 ? c : b, 1.0f);
		break;
	case DS_CAN:
		tube_y(0, 0, hw, hw, 0, h, a, 8, 1.0f);
		tube_y(0, 0, hw * 1.03f, hw * 1.03f, h * 0.4f, h * 0.65f, c, 8, 1.0f);
		disc(v3(0, h, 0), v3(hw, 0, 0), v3(0, 0, hw), b, 1.0f);
		break;
	case DS_SWITCH: { // Switch portátil: tablet com tela e Joy-Cons com cantos redondos, analógicos e botões
		const float jx = hw * 0.64f, rr = 0.010f, hj = h * 0.96f;
		const uint32_t dk = 0xFF101114, bt = 0xFF2C2E36;
		box(-jx, 0, -hd, jx, h, hd, 0xFF202228, 1);
		box(-jx + 0.003f, h, -hd + 0.003f, jx - 0.003f, h + 0.0008f, hd - 0.003f, 0xFF08080C, 1); // moldura
		box(-jx + 0.008f, h + 0.0008f, -hd + 0.008f, jx - 0.008f, h + 0.0016f, hd - 0.008f, 0xFF241C4A, 1); // vidro
		box(-0.014f, h + 0.0016f, -0.010f, 0.014f, h + 0.0022f, 0.010f, 0xFFB890FF, 1); // brilho roxo (Elyndra)
		for (int sg = -1; sg <= 1; sg += 2) {
			const float s = (float)sg, lo = fminf(s * hw, s * jx), hi = fmaxf(s * hw, s * jx);
			const uint32_t jc = sg < 0 ? b : c;
			box(sg < 0 ? lo + rr : lo, 0, -hd, sg < 0 ? hi : hi - rr, hj, hd, jc, 1); // corpo
			box(sg < 0 ? lo : hi - rr, 0, -hd + rr, sg < 0 ? lo + rr : hi, hj, hd - rr, jc, 1); // lado de fora
			tube_y(s * (hw - rr), hd - rr, rr, rr, 0, hj, jc, 8, 1.0f); // cantos redondos
			tube_y(s * (hw - rr), -hd + rr, rr, rr, 0, hj, jc, 8, 1.0f);
			const float cx = s * hw * 0.82f, zu = hd * 0.38f, zd = -hd * 0.42f;
			const float sz = sg < 0 ? zu : zd, bz = sg < 0 ? zd : zu; // analógico: esquerdo em cima, direito embaixo
			tube_y(cx, sz, 0.0085f, 0.0085f, hj, hj + 0.0025f, dk, 8, 1.0f); // base
			tube_y(cx, sz, 0.0068f, 0.0068f, hj + 0.0025f, hj + 0.0045f, bt, 8, 1.0f); // tampa
			for (int i = 0; i < 4; i++) { // D-pad (esq.) ou A B X Y (dir.)
				const float ox = (i == 0 ? 1.0f : i == 1 ? -1.0f : 0.0f) * 0.0115f, oz = (i == 2 ? 1.0f : i == 3 ? -1.0f : 0.0f) * 0.0115f;
				if (sg < 0)
					box(cx + ox - 0.0035f, hj, bz + oz - 0.0035f, cx + ox + 0.0035f, hj + 0.0016f, bz + oz + 0.0035f, bt, 1);
				else
					tube_y(cx + ox, bz + oz, 0.0038f, 0.0038f, hj, hj + 0.0018f, 0xFF3A3C46, 6, 1.0f);
			}
			const float mx = s * hw * 0.72f, mz = hd * 0.78f;
			box(mx - 0.004f, hj, mz - 0.0012f, mx + 0.004f, hj + 0.0012f, mz + 0.0012f, dk, 1); // − e +
			if (sg > 0) {
				box(mx - 0.0012f, hj, mz - 0.004f, mx + 0.0012f, hj + 0.0012f, mz + 0.004f, dk, 1);
				tube_y(mx, -mz, 0.0042f, 0.0042f, hj, hj + 0.0014f, bt, 6, 1.0f); // Home
			} else {
				box(mx - 0.0035f, hj, -mz - 0.0035f, mx + 0.0035f, hj + 0.0014f, -mz + 0.0035f, bt, 1); // Captura
			}
		}
		break;
	}
	case DS_TARGET: {
		static const float rr[5] = { 1.0f, 0.8f, 0.6f, 0.4f, 0.2f };
		for (int i = 0; i < 5; i++)
			ddisc(0, 0, z + 0.001f * (float)i, hw * rr[i], hw * rr[i], i == 0 || i == 4 ? a : (i & 1 ? b : c), 1.0f);
		break;
	}
	case DS_BOLT: {
		static const float p1[4][2] = { { 0.1f, 1 }, { 0.5f, 1 }, { 0.15f, 0.05f }, { -0.25f, 0.05f } }, p2[4][2] = { { 0.55f, 0.1f }, { -0.25f, -1 }, { -0.2f, -0.1f }, { 0.05f, 0.1f } };
		dpoly(p1, 4, hw, hw, 0, a, z);
		dpoly(p2, 4, hw, hw, 0, a, z);
		break;
	}
	case DS_SKULL:
		ddisc(0, hw * 0.15f, z, hw * 0.85f, hw * 0.8f, a, 1.0f);
		qz(-hw * 0.4f, hw * 0.4f, -hw * 0.9f, -hw * 0.35f, z, 1, a, 1.0f);
		ddisc(-hw * 0.32f, hw * 0.1f, z + 0.002f, hw * 0.2f, hw * 0.22f, b, 1.0f);
		ddisc(hw * 0.32f, hw * 0.1f, z + 0.002f, hw * 0.2f, hw * 0.22f, b, 1.0f);
		poly((V3[]){ v3(0, -hw * 0.12f, z + 0.002f), v3(hw * 0.1f, -hw * 0.34f, z + 0.002f), v3(-hw * 0.1f, -hw * 0.34f, z + 0.002f) }, 3, b, 1.0f);
		for (int i = -1; i <= 1; i++)
			dseg((float)i * hw * 0.2f, -hw * 0.9f, (float)i * hw * 0.2f, -hw * 0.5f, 0.012f, b, z + 0.002f, 1.0f);
		break;
	case DS_STAR:
		for (int i = 0; i < 5; i++) {
			const float t = (float)i * 1.2566f, t0 = t - 0.6283f, t1 = t + 0.6283f;
			poly((V3[]){ v3(0, 0, z), v3(sinf(t0) * hw * 0.42f, cosf(t0) * hw * 0.42f, z), v3(sinf(t) * hw, cosf(t) * hw, z), v3(sinf(t1) * hw * 0.42f, cosf(t1) * hw * 0.42f, z) }, 4,
				i & 1 ? shade(a, 0.85f) : a, 1.0f);
		}
		ddisc(0, 0, z + 0.002f, hw * 0.22f, hw * 0.22f, b, 1.0f);
		break;
	case DS_HEART:
		ddisc(-hw * 0.42f, hw * 0.3f, z, hw * 0.46f, hw * 0.46f, a, 1.0f);
		ddisc(hw * 0.42f, hw * 0.3f, z, hw * 0.46f, hw * 0.46f, a, 1.0f);
		poly((V3[]){ v3(-hw * 0.87f, hw * 0.2f, z), v3(hw * 0.87f, hw * 0.2f, z), v3(0, -hw * 0.95f, z) }, 3, a, 1.0f);
		ddisc(-hw * 0.5f, hw * 0.45f, z + 0.002f, hw * 0.12f, hw * 0.12f, b, 1.0f);
		break;
	case DS_SMILE:
		ddisc(0, 0, z, hw, hw, a, 1.0f);
		ddisc(-hw * 0.35f, hw * 0.3f, z + 0.002f, hw * 0.12f, hw * 0.18f, b, 1.0f);
		ddisc(hw * 0.35f, hw * 0.3f, z + 0.002f, hw * 0.12f, hw * 0.18f, b, 1.0f);
		for (int i = 0; i < 6; i++) {
			const float t0 = -2.6f + (float)i * 0.35f, t1 = t0 + 0.35f;
			dseg(cosf(t0) * hw * 0.6f, sinf(t0) * hw * 0.6f, cosf(t1) * hw * 0.6f, sinf(t1) * hw * 0.6f, hw * 0.12f, b, z + 0.002f, 1.0f);
		}
		break;
	case DS_XMARK:
		dseg(-hw * 0.8f, -hw * 0.8f, hw * 0.8f, hw * 0.8f, hw * 0.34f, a, z, 1.0f);
		dseg(-hw * 0.8f, hw * 0.8f, hw * 0.8f, -hw * 0.8f, hw * 0.34f, a, z, 1.0f);
		dseg(-hw * 0.8f, hw * 0.8f, hw * 0.8f, -hw * 0.8f, hw * 0.1f, b, z + 0.002f, 1.0f);
		break;
	case DS_NOTE:
		ddisc(-hw * 0.3f, -hw * 0.6f, z, hw * 0.4f, hw * 0.28f, a, 1.0f);
		dseg(hw * 0.07f, -hw * 0.55f, hw * 0.07f, hw * 0.85f, hw * 0.16f, a, z, 1.0f);
		poly((V3[]){ v3(hw * 0.07f, hw * 0.85f, z), v3(hw * 0.75f, hw * 0.5f, z), v3(hw * 0.75f, hw * 0.15f, z), v3(hw * 0.07f, hw * 0.5f, z) }, 4, a, 1.0f);
		break;
	case DS_FLAME: {
		static const float f1[7][2] = { { 0, 1 }, { 0.45f, 0.25f }, { 0.5f, -0.4f }, { 0.2f, -0.9f }, { -0.2f, -0.9f }, { -0.5f, -0.4f }, { -0.45f, 0.25f } };
		dpoly(f1, 7, hw, hw, 0, a, z);
		dpoly(f1, 7, hw * 0.55f, hw * 0.55f, -hw * 0.3f, b, z + 0.002f);
		break;
	}
	case DS_EYE:
		ddisc(0, 0, z, hw, h * 0.5f, a, 1.0f);
		ddisc(0, 0, z + 0.002f, h * 0.42f, h * 0.42f, b, 1.0f);
		ddisc(0, 0, z + 0.004f, h * 0.18f, h * 0.18f, c, 1.0f);
		break;
	}
}

static void draw_deco(const DCat *k, const Deco *d)
{
	xf.c = cosf(d->rot);
	xf.s = sinf(d->rot);
	xf.hx = xf.hz = 0.0f;
	xf.x = d->x;
	xf.z = d->z;
	xf.dy = d->y;
	xf.ex = rm.ex;
	xf.ey = rm.ey;
	xf.ez = rm.ez;
	const float dx = rm.ex - d->x, dzz = rm.ez - d->z;
	rm.ex = xf.c * dx - xf.s * dzz;
	rm.ez = xf.s * dx + xf.c * dzz;
	rm.ey -= d->y;
	xf.on = true;
	dshape(k);
	xf.on = false;
	rm.ex = xf.ex;
	rm.ey = xf.ey;
	rm.ez = xf.ez;
}

// ---------------------------------------------------------------------------------------------------------------
// Estado do editor, encaixes e histórico.
enum { DM_MENU, DM_INV, DM_PLACE, DM_PICK, DM_PAPER };
enum { A_ADD, A_DEL, A_MOVE, A_PAPER };
typedef struct {
	uint8_t kind;
	int slot;
	Deco a, b;
	int pa, pb;
} DAct;
#define MAXACT 40
static DAct hist[MAXACT];
static int hn, hp;
static struct {
	bool active, has, ok, moving, confirm;
	int mode, cat, sel, cur, src_slot, aim, paper_old, msg_t;
	float rot;
	Deco g, src;
	char msg[56];
} dc;

static float dhr(const DCat *k) { return 0.5f * fmaxf(k->w, k->d); }

static int placed_n(int id)
{
	int n = 0;
	for (int i = 0; i < MAXD; i++)
		n += decos[i].used && decos[i].id == id;
	return n;
}

static uint8_t stock[256]; // v36: quantas peças de cada item o jogador comprou (loja do PC)

static int inv_left(int id)
{
	if (!is_target(dcat[id].shape)) {
		const int n = (int)stock[id] - placed_n(id);
		return n < 0 ? 0 : n;
	}
	int free_slots = 0;
	for (int i = 0; i < MAXD; i++)
		free_slots += !decos[i].used;
	return free_slots;
}

static int wall_of(const Deco *d)
{
	return d->z > RZ - 0.05f ? 0 : (d->z < -RZ + 0.05f ? 1 : (d->x < -RX + 0.05f ? 2 : 3));
}

static int dsurf(const Deco *d)
{
	for (int i = 0; i < SURFS; i++)
		if (fabsf(d->y - surf_top[i].y) < 0.005f && d->x >= surf_top[i].x0 && d->x <= surf_top[i].x1 && d->z >= surf_top[i].z0 && d->z <= surf_top[i].z1)
			return i;
	return -1;
}

static bool deco_hits(int surface, float x, float z, float r) // para os objetos antigos: tem item novo ali?
{
	for (int i = 0; i < MAXD; i++) {
		if (!decos[i].used || dcat[decos[i].id].cat != DC_TABLE || dsurf(&decos[i]) != surface)
			continue;
		const float ddx = x - decos[i].x, ddz = z - decos[i].z, m = (r + dhr(&dcat[decos[i].id])) * 0.9f;
		if (ddx * ddx + ddz * ddz < m * m)
			return true;
	}
	return false;
}

static bool deco_blocks(float x, float z)
{
	for (int i = 0; i < MAXD; i++) {
		if (!decos[i].used || dcat[decos[i].id].cat != DC_FLOOR || dcat[decos[i].id].h < 0.16f)
			continue;
		const float ddx = x - decos[i].x, ddz = z - decos[i].z, m = dhr(&dcat[decos[i].id]) + PLAYER_R * 0.8f;
		if (ddx * ddx + ddz * ddz < m * m)
			return true;
	}
	return false;
}

static bool floor_free(int id, float x, float z)
{
	const float r = dhr(&dcat[id]) * 0.9f;
	for (int i = 0; i < 9; i++)
		if (x + r > solid[i][0] && x - r < solid[i][1] && z + r > solid[i][2] && z - r < solid[i][3])
			return false;
	if (x - r < -RX + 0.5f && z > DOOR_ZA - 0.1f && z < DOOR_ZB + 0.1f) // porta
		return false;
	if (z + r > RZ - 0.03f && x > -0.3f && x < 1.5f && dcat[id].h > 0.9f) // janela
		return false;
	if ((x - rm.x) * (x - rm.x) + (z - rm.z) * (z - rm.z) < 0.16f)
		return false;
	for (int i = 0; i < MAXD; i++) {
		if (!decos[i].used || (dcat[decos[i].id].cat != DC_FLOOR && decos[i].y > 0.001f))
			continue;
		const float ddx = x - decos[i].x, ddz = z - decos[i].z, m = (r + dhr(&dcat[decos[i].id])) * 0.85f;
		if (ddx * ddx + ddz * ddz < m * m)
			return false;
	}
	return true;
}

static bool table_free(int id, int s, float x, float z)
{
	const float r = dhr(&dcat[id]);
	if (x - r < surf_top[s].x0 || x + r > surf_top[s].x1 || z - r < surf_top[s].z0 || z + r > surf_top[s].z1)
		return false;
	for (int i = 0; i < 6; i++) {
		if ((int)keep[i][0] != s)
			continue;
		const float ddx = x - clampf(x, keep[i][1], keep[i][2]), ddz = z - clampf(z, keep[i][3], keep[i][4]);
		if (ddx * ddx + ddz * ddz < r * r * 0.8f)
			return false;
	}
	for (int i = 0; i < ITEMS; i++) {
		if (surface_of(&place[i]) != s)
			continue;
		const float ddx = x - place[i].x, ddz = z - place[i].z, m = (r + item_def[i].radius) * 0.9f;
		if (ddx * ddx + ddz * ddz < m * m)
			return false;
	}
	return !deco_hits(s, x, z, r);
}

static bool wall_free(int id, const Deco *g)
{
	const DCat *k = &dcat[id];
	const int wl = wall_of(g);
	const float s = wl < 2 ? g->x : g->z;
	if (wl == 0 && s + k->w * 0.5f > -0.2f && s - k->w * 0.5f < 1.4f && g->y + k->h * 0.5f > 0.9f && g->y - k->h * 0.5f < 2.2f) // janela
		return false;
	if (wl == 2 && s + k->w * 0.5f > -1.6f && s - k->w * 0.5f < -0.5f && g->y - k->h * 0.5f < 2.15f) // porta
		return false;
	for (int i = 0; i < MAXD; i++) {
		if (!decos[i].used || dcat[decos[i].id].cat != DC_WALL || wall_of(&decos[i]) != wl)
			continue;
		const DCat *o = &dcat[decos[i].id];
		const float os = wl < 2 ? decos[i].x : decos[i].z;
		if (fabsf(s - os) < (k->w + o->w) * 0.4f && fabsf(g->y - decos[i].y) < (k->h + o->h) * 0.4f)
			return false;
	}
	return true;
}

static float snapf(float v, float step) { return roundf(v / step) * step; }

// Mira -> posição encaixada. Chão: grade de 10 cm e colado na parede; mesa: grade de 5 cm; parede: grade de 5 cm.
static void deco_target_c(int cat)
{
	dc.has = false;
	const DCat *k = &dcat[dc.cur];
	const float dx = sinf(rm.yaw) * cosf(rm.pitch), dy = sinf(rm.pitch), dzz = cosf(rm.yaw) * cosf(rm.pitch);
	const float rot = snapf(dc.rot, 0.2618f);
	if (cat == DC_FLOOR && dy < -0.03f) {
		const float t = -EYE / dy;
		if (t > 5.0f)
			return;
		const float r = dhr(k);
		float x = snapf(rm.x + dx * t, 0.1f), z = snapf(rm.z + dzz * t, 0.1f);
		x = clampf(x, -RX + r + 0.01f, RX - r - 0.01f);
		z = clampf(z, -RZ + r + 0.01f, RZ - r - 0.01f);
		dc.g = (Deco){ (uint8_t)dc.cur, true, x, 0.0f, z, rot };
		dc.ok = floor_free(dc.cur, x, z);
		dc.has = true;
	} else if (cat == DC_TABLE && dy < -0.05f) {
		float best = 2.6f;
		for (int i = 0; i < SURFS; i++) {
			const float t = (surf_top[i].y - EYE) / dy, x = rm.x + dx * t, z = rm.z + dzz * t;
			if (t > 0.0f && t < best && x >= surf_top[i].x0 && x <= surf_top[i].x1 && z >= surf_top[i].z0 && z <= surf_top[i].z1) {
				const float r = dhr(k), sx = clampf(snapf(x, 0.05f), surf_top[i].x0 + r, surf_top[i].x1 - r), sz = clampf(snapf(z, 0.05f), surf_top[i].z0 + r, surf_top[i].z1 - r);
				best = t;
				dc.g = (Deco){ (uint8_t)dc.cur, true, sx, surf_top[i].y, sz, rot };
				dc.ok = table_free(dc.cur, i, sx, sz);
				dc.has = true;
			}
		}
	} else if (cat == DC_WALL) {
		float best = 6.0f;
		for (int w = 0; w < 4; w++) {
			const float nrm = w == 0 ? dzz : (w == 1 ? -dzz : (w == 2 ? -dx : dx));
			if (nrm < 0.05f)
				continue;
			const float t = (w == 0 ? RZ - rm.z : (w == 1 ? RZ + rm.z : (w == 2 ? RX + rm.x : RX - rm.x))) / nrm;
			const float x = rm.x + dx * t, z = rm.z + dzz * t, y = EYE + dy * t, s = w < 2 ? x : z, lim = w < 2 ? RX : RZ;
			if (t <= 0.0f || t >= best || fabsf(s) > lim)
				continue;
			const float hs = k->w * 0.5f + 0.05f, sv = clampf(snapf(s, 0.05f), -lim + hs, lim - hs), yv = clampf(snapf(y, 0.05f), 0.35f + k->h * 0.5f, 2.4f - k->h * 0.5f);
			static const float rotw[4] = { 3.14159265f, 0.0f, 1.5707963f, -1.5707963f };
			const float off = 0.012f;
			best = t;
			dc.g = (Deco){ (uint8_t)dc.cur, true, w == 2 ? -RX + off : (w == 3 ? RX - off : sv), yv, w == 0 ? RZ - off : (w == 1 ? -RZ + off : sv), rotw[w] };
			dc.ok = wall_free(dc.cur, &dc.g);
			dc.has = true;
		}
	}
}

// v39: objeto impresso pequeno vai na mesa e, se a mira não está numa mesa, no chão.
static void deco_target(void)
{
	const DCat *k = &dcat[dc.cur];
	deco_target_c(k->cat);
	if (!dc.has && k->cat == DC_TABLE && is_printed(k->shape))
		deco_target_c(DC_FLOOR);
}

// Item novo sob a mira (para mover ou guardar).
static int deco_aim(void)
{
	const float dx = sinf(rm.yaw) * cosf(rm.pitch), dy = sinf(rm.pitch), dzz = cosf(rm.yaw) * cosf(rm.pitch);
	int best_i = -1;
	float best = 5.0f;
	for (int i = 0; i < MAXD; i++) {
		if (!decos[i].used)
			continue;
		const DCat *k = &dcat[decos[i].id];
		const float cy = decos[i].y + (k->cat == DC_WALL ? 0.0f : k->h * 0.5f), ox = decos[i].x - rm.x, oy = cy - EYE, oz = decos[i].z - rm.z;
		const float t = ox * dx + oy * dy + oz * dzz, mx = ox - dx * t, my = oy - dy * t, mz = oz - dzz * t;
		const float rr = 0.5f * fmaxf(fmaxf(k->w, k->h), 0.1f) + 0.04f;
		if (t > 0.0f && t < best && mx * mx + my * my + mz * mz < rr * rr)
			best_i = i, best = t;
	}
	return best_i;
}

static void deco_save(void)
{
	FILE *const f = fopen(ROOM_DECO_PATH, "w");
	bool ok = f != NULL;
	if (f) {
		ok = fprintf(f, "%d\n", paper) > 0;
		for (int i = 0; i < MAXD; i++)
			if (decos[i].used)
				ok = fprintf(f, "%d %d %d %d %d\n", decos[i].id, (int)lroundf(decos[i].x * 1000.0f), (int)lroundf(decos[i].y * 1000.0f), (int)lroundf(decos[i].z * 1000.0f),
					 (int)lroundf(decos[i].rot * 1000.0f)) > 0 && ok;
		ok = fclose(f) == 0 && ok;
	}
	xsdk_log_write("%s: room: salvar itens novos", ok ? "PASS" : "FAIL");
}

static void deco_load(void)
{
	memset(decos, 0, sizeof decos);
	memset(&dc, 0, sizeof dc);
	memset(&toy, 0, sizeof toy);
	memset(down, 0, sizeof down);
	hn = hp = paper = 0;
	FILE *const f = fopen(ROOM_DECO_PATH, "r");
	if (!f)
		return;
	char line[64];
	int n = 0, p = 0;
	if (fgets(line, sizeof line, f) && sscanf(line, "%d", &p) == 1 && p >= 0 && p < PAPERS)
		paper = p;
	while (n < MAXD && fgets(line, sizeof line, f)) {
		int id, x, y, z, rot;
		if (sscanf(line, "%d %d %d %d %d", &id, &x, &y, &z, &rot) == 5 && id >= 0 && id < NDC && abs(x) < 3000 && y > -100 && y < 3000 && abs(z) < 3000)
			decos[n++] = (Deco){ (uint8_t)id, true, (float)x * 0.001f, (float)y * 0.001f, (float)z * 0.001f, (float)rot * 0.001f };
	}
	fclose(f);
}

static int deco_count(void)
{
	int n = 0;
	for (int i = 0; i < MAXD; i++)
		n += decos[i].used;
	return n;
}

static void say(const char *s)
{
	snprintf(dc.msg, sizeof dc.msg, "%s", s);
	dc.msg_t = 150;
}

static void push(DAct a)
{
	hn = hp;
	if (hn == MAXACT) {
		memmove(hist, hist + 1, sizeof(DAct) * (MAXACT - 1));
		hn--;
	}
	hist[hn++] = a;
	hp = hn;
	deco_save();
}

static void apply(const DAct *a, bool forward)
{
	const Deco *to = forward ? &a->b : &a->a;
	if (a->kind == A_PAPER)
		paper = forward ? a->pb : a->pa;
	else if (a->kind == A_ADD)
		decos[a->slot] = forward ? a->b : (Deco){ 0 };
	else if (a->kind == A_DEL)
		decos[a->slot] = forward ? (Deco){ 0 } : a->a;
	else
		decos[a->slot] = *to;
}

static void undo(void)
{
	if (hp <= 0) {
		say("Nada para desfazer");
		return;
	}
	apply(&hist[--hp], false);
	deco_save();
	say("Desfeito");
}

static void redo(void)
{
	if (hp >= hn) {
		say("Nada para refazer");
		return;
	}
	apply(&hist[hp++], true);
	deco_save();
	say("Refeito");
}

static void leave_editor(void)
{
	rm.editing = false;
	dc.active = false;
	dc.mode = DM_MENU;
	decor_save();
	deco_save();
}

// Itens da categoria `cat` (posição `n` dentro dela) -> índice do acervo.
static int cat_id(int cat, int n)
{
	for (int i = 0; i < NDC; i++)
		if (dcat[i].cat == cat && n-- == 0)
			return i;
	return -1;
}

static int cat_count(int cat)
{
	int n = 0;
	for (int i = 0; i < NDC; i++)
		n += dcat[i].cat == cat;
	return n;
}

#define MENU_N 9
static bool deco_update(const RoomPad *p)
{
	if (!dc.active) {
		dc.active = true;
		dc.mode = DM_MENU;
		dc.confirm = false;
		rm.sel = 0;
	}
	if (dc.msg_t > 0)
		dc.msg_t--;
	player_look(p, 1.0f);
	const int step = (p->down ? 1 : 0) - (p->up ? 1 : 0);
	if ((dc.mode == DM_PLACE || dc.mode == DM_PICK) && !p->up && !p->down) { // andar para alcançar as paredes
		player_walk(p->move, p->strafe + p->strafe_stick, true);
	}
	switch (dc.mode) {
	case DM_MENU:
		rm.sel = (rm.sel + step + MENU_N) % MENU_N;
		if (step)
			dc.confirm = false;
		if (p->menu) {
			leave_editor();
		} else if (p->y) {
			undo();
		} else if (p->a) {
			switch (rm.sel) {
			case 0:
				dc.mode = DM_INV;
				break;
			case 1:
				dc.mode = DM_PICK;
				break;
			case 2:
				dc.mode = DM_PAPER;
				dc.paper_old = paper;
				break;
			case 3:
				poster_set = (poster_set + 1) % POSTER_SETS;
				break;
			case 4:
				theme = (theme + 1) % THEMES;
				break;
			case 5:
				undo();
				break;
			case 6:
				redo();
				break;
			case 7:
				if (!dc.confirm) {
					dc.confirm = true;
					say("Aperte A de novo para restaurar tudo");
				} else {
					memset(decos, 0, sizeof decos);
					hn = hp = paper = 0;
					theme = poster_set = 0;
					dc.confirm = false;
					deco_save();
					say("Quarto restaurado");
				}
				break;
			default:
				leave_editor();
			}
		}
		break;
	case DM_INV: {
		const int n = cat_count(dc.cat);
		if (p->left || p->right) {
			dc.cat = (dc.cat + (p->right ? 1 : DCATS - 1)) % DCATS;
			dc.sel = 0;
		}
		dc.sel = (dc.sel + step + n) % n;
		if (p->menu) {
			dc.mode = DM_MENU;
		} else if (p->a) {
			const int id = cat_id(dc.cat, dc.sel);
			if (inv_left(id) > 0) {
				dc.cur = id;
				dc.mode = DM_PLACE;
				dc.moving = false;
				dc.rot = 0.0f;
			} else {
				say("Acabou esse item no inventário");
			}
		}
		break;
	}
	case DM_PLACE: {
		dc.rot += p->rotate * 0.04f;
		if (!dc.moving && step) { // troca de item sem voltar ao inventário
			const int n = cat_count(dcat[dc.cur].cat);
			int pos = 0;
			while (cat_id(dcat[dc.cur].cat, pos) != dc.cur)
				pos++;
			dc.cur = cat_id(dcat[dc.cur].cat, (pos + step + n) % n);
			dc.sel = (pos + step + n) % n;
		}
		deco_target();
		if (p->menu) {
			dc.mode = dc.moving ? DM_PICK : DM_INV;
			if (dc.moving)
				decos[dc.src_slot] = dc.src; // cancelou: volta onde estava
			dc.moving = false;
		} else if (p->y && !dc.moving) {
			undo();
		} else if (p->a && dc.has) {
			if (!dc.ok) {
				say("Não cabe aí");
			} else if (!dc.moving && inv_left(dc.cur) <= 0) {
				say("Acabou esse item no inventário");
				dc.mode = DM_INV;
			} else {
				DAct a = { 0 };
				if (dc.moving) {
					a = (DAct){ A_MOVE, dc.src_slot, dc.src, dc.g, 0, 0 };
					decos[dc.src_slot] = dc.g;
					dc.moving = false;
					dc.mode = DM_PICK;
				} else {
					int slot = 0;
					while (slot < MAXD && decos[slot].used)
						slot++;
					if (slot == MAXD) {
						say("O quarto está cheio (96 itens)");
						break;
					}
					a = (DAct){ A_ADD, slot, (Deco){ 0 }, dc.g, 0, 0 };
					decos[slot] = dc.g;
					if (inv_left(dc.cur) <= 0)
						dc.mode = DM_INV;
				}
				sfx_play(SFX_DROP);
				push(a);
			}
		}
		break;
	}
	case DM_PICK:
		dc.aim = deco_aim();
		if (p->menu) {
			dc.mode = DM_MENU;
		} else if (p->a && dc.aim >= 0) {
			dc.src_slot = dc.aim;
			dc.src = decos[dc.aim];
			decos[dc.aim].used = false; // fica na mão até soltar
			dc.cur = dc.src.id;
			dc.rot = dc.src.rot;
			dc.moving = true;
			dc.mode = DM_PLACE;
			sfx_play(SFX_PICK);
		} else if (p->y && dc.aim >= 0) { // guardar no inventário
			const DAct del = { A_DEL, dc.aim, decos[dc.aim], (Deco){ 0 }, 0, 0 };
			decos[dc.aim].used = false;
			push(del);
			sfx_play(SFX_PICK);
			say("Guardado no inventário");
		}
		break;
	case DM_PAPER:
		paper = (paper + step + PAPERS) % PAPERS;
		if (p->menu) {
			paper = dc.paper_old;
			dc.mode = DM_MENU;
		} else if (p->a) {
			if (paper != dc.paper_old)
				push((DAct){ A_PAPER, 0, (Deco){ 0 }, (Deco){ 0 }, dc.paper_old, paper });
			dc.mode = DM_MENU;
		}
		break;
	}
	return false;
}

// Parte 3D do editor: item a colocar, marcas de encaixe, seta sobre o item apontado e todos os itens do quarto.
static void deco_draw(void)
{
	int order[MAXD], n = 0;
	for (int i = 0; i < MAXD; i++)
		if (decos[i].used)
			order[n++] = i;
	for (int i = 0; i < n; i++) { // do mais longe para o mais perto
		int far = i;
		float fd = -1.0f;
		for (int j = i; j < n; j++) {
			const float ddx = decos[order[j]].x - rm.ex, ddz = decos[order[j]].z - rm.ez, dd = ddx * ddx + ddz * ddz;
			if (dd > fd)
				far = j, fd = dd;
		}
		const int t = order[i];
		order[i] = order[far];
		order[far] = t;
		const Deco *const o = &decos[order[i]];
		const int shape = dcat[o->id].shape;
		if (down[order[i]] && !rm.editing) {
			if (shape == DS_TARGET) { // marca do acerto
				draw_deco(&dcat[o->id], o);
				const float s = dcat[o->id].w * 0.2f;
				disc(v3(o->x, o->y, o->z), v3(s, s, 0), v3(-s, s, 0), 0xFFFFFF60, -1.0f);
			}
			continue; // lata e alvo de pé caem e voltam depois
		}
		draw_deco(&dcat[o->id], o);
	}
	if (!rm.editing)
		return;
	if (dc.mode == DM_PLACE && dc.has) {
		const DCat *k = &dcat[dc.cur];
		const Deco g = dc.g;
		const uint32_t col = dc.ok ? 0x707BE02A : 0x70FF3A2A, dot = dc.ok ? 0xC09CFF48 : 0xC0FF7A60;
		if (k->cat == DC_WALL) {
			const int wl = wall_of(&g);
			const V3 t = wl < 2 ? v3(1, 0, 0) : v3(0, 0, 1);
			const V3 nn = v3(wl == 3 ? -1.0f : (wl == 2 ? 1.0f : 0.0f), 0, wl == 0 ? -1.0f : (wl == 1 ? 1.0f : 0.0f));
			for (int i = -3; i <= 3; i++)
				for (int j = -3; j <= 3; j++)
					disc(v3(g.x + t.x * (float)i * 0.1f + nn.x * 0.004f, g.y + (float)j * 0.1f, g.z + t.z * (float)i * 0.1f + nn.z * 0.004f), v3(t.x * 0.012f, 0, t.z * 0.012f), v3(0, 0.012f, 0), dot, -1.0f);
			const float hw = k->w * 0.5f + 0.03f, hh = k->h * 0.5f + 0.03f;
			quad(v3(g.x - t.x * hw + nn.x * 0.006f, g.y + hh, g.z - t.z * hw + nn.z * 0.006f), v3(g.x + t.x * hw + nn.x * 0.006f, g.y + hh, g.z + t.z * hw + nn.z * 0.006f),
				v3(g.x + t.x * hw + nn.x * 0.006f, g.y - hh, g.z + t.z * hw + nn.z * 0.006f), v3(g.x - t.x * hw + nn.x * 0.006f, g.y - hh, g.z - t.z * hw + nn.z * 0.006f), col & 0x40FFFFFFu, -1.0f);
		} else {
			const float r = dhr(k), gy = g.y + 0.003f;
			for (int i = -2; i <= 2; i++)
				for (int j = -2; j <= 2; j++)
					disc(v3(g.x + (float)i * (k->cat == DC_FLOOR ? 0.1f : 0.05f), gy, g.z + (float)j * (k->cat == DC_FLOOR ? 0.1f : 0.05f)), v3(0.012f, 0, 0), v3(0, 0, 0.012f), dot, -1.0f);
			disc(v3(g.x, gy + 0.001f, g.z), v3(r, 0, 0), v3(0, 0, r), col, -1.0f);
		}
		Deco up = g;
		if (k->cat != DC_WALL)
			up.y += 0.02f + 0.01f * sinf((float)rm.frame * 0.15f);
		draw_deco(k, &up);
	} else if (dc.mode == DM_PICK && dc.aim >= 0 && decos[dc.aim].used) {
		const DCat *k = &dcat[decos[dc.aim].id];
		const float y = decos[dc.aim].y + (k->cat == DC_WALL ? k->h * 0.5f : k->h) + 0.14f + 0.02f * sinf((float)rm.frame * 0.15f);
		poly((V3[]){ v3(decos[dc.aim].x - 0.05f, y + 0.08f, decos[dc.aim].z), v3(decos[dc.aim].x + 0.05f, y + 0.08f, decos[dc.aim].z), v3(decos[dc.aim].x, y, decos[dc.aim].z) }, 3, 0xFF9CFF48, -1.0f);
	}
}

static void deco_ui(void)
{
	static const char *const color[THEMES] = { "Verde", "Azul", "Vermelho", "Roxo", "Laranja" };
	static const char *const catn[DCATS] = { "CHÃO", "MESA", "PAREDE" };
	const float x = 40, y = rm.h * 0.12f, w = rm.w;
	char s[64];
	if (dc.mode == DM_MENU) {
		char item[MENU_N][48];
		snprintf(item[0], sizeof item[0], "Inventário (%d itens)", NDC);
		snprintf(item[1], sizeof item[1], "Mover ou guardar item");
		snprintf(item[2], sizeof item[2], "Papel de parede: %s", paper_def[paper].name);
		if (poster_set == POSTER_SETS - 1)
			snprintf(item[3], sizeof item[3], "Pôsteres: nenhum");
		else
			snprintf(item[3], sizeof item[3], "Pôsteres: conjunto %d", poster_set + 1);
		snprintf(item[4], sizeof item[4], "Cor: %s", color[theme]);
		snprintf(item[5], sizeof item[5], "Desfazer (%d)", hp);
		snprintf(item[6], sizeof item[6], "Refazer (%d)", hn - hp);
		snprintf(item[7], sizeof item[7], dc.confirm ? "Confirmar: restaurar tudo?" : "Restaurar original");
		snprintf(item[8], sizeof item[8], "Salvar e voltar");
		ui_rect(x, y, 380, 62 + MENU_N * 36 + 40, 0xD8101114);
		ui_rect(x, y, 380, 2, 0xFF6ACB1B);
		snprintf(s, sizeof s, "DECORAR   %d itens", deco_count());
		ui_text(x + 20, y + 16, 2, 0xFFFFFFFF, s);
		for (int i = 0; i < MENU_N; i++) {
			if (i == rm.sel)
				ui_rect(x + 10, y + 58 + (float)i * 36, 360, 32, 0xFF4F9A12);
			ui_text(x + 20, y + 65 + (float)i * 36, 1, 0xFFE8FFD0, item[i]);
		}
		ui_text(x + 20, y + 70 + MENU_N * 36, 1, 0xFF8C9099, "A escolher   Y desfazer   B salvar");
	} else if (dc.mode == DM_INV) {
		const int n = cat_count(dc.cat), top = dc.sel < 4 ? 0 : (dc.sel > n - 5 ? (n > 9 ? n - 9 : 0) : dc.sel - 4);
		ui_rect(x, y, 440, 400, 0xE0101114);
		ui_rect(x, y, 440, 2, 0xFF6ACB1B);
		for (int c = 0; c < DCATS; c++) {
			ui_rect(x + 12 + (float)c * 138, y + 14, 130, 30, c == dc.cat ? 0xFF4F9A12 : 0xFF202226);
			ui_text_center(x + 77 + (float)c * 138, y + 20, 1, 0xFFE8FFD0, catn[c]);
		}
		for (int i = 0; i < 9 && top + i < n; i++) {
			const int id = cat_id(dc.cat, top + i), left = inv_left(id);
			if (top + i == dc.sel)
				ui_rect(x + 10, y + 56 + (float)i * 34, 420, 30, 0xFF2A4A16);
			ui_text(x + 20, y + 62 + (float)i * 34, 1, left > 0 ? 0xFFE8FFD0 : 0xFF70737A, dcat[id].name);
			snprintf(s, sizeof s, "x%d", left);
			ui_text(x + 390, y + 62 + (float)i * 34, 1, left > 0 ? 0xFF9CFF48 : 0xFFFF6A5A, s);
		}
		ui_text(x + 20, y + 370, 1, 0xFF8C9099, "Esq/Dir aba   Cima/Baixo item   A pegar   B voltar");
	} else if (dc.mode == DM_PLACE) {
		const DCat *k = &dcat[dc.cur];
		ui_rect(x, y, 420, 62, 0xD8101114);
		ui_rect(x, y, 420, 2, dc.has && dc.ok ? 0xFF6ACB1B : 0xFFFF3A2A);
		ui_text(x + 16, y + 10, 1, 0xFFFFFFFF, k->name);
		if (dc.moving)
			snprintf(s, sizeof s, "Movendo   encaixe %s", k->cat == DC_FLOOR ? "10 cm" : "5 cm");
		else
			snprintf(s, sizeof s, "No inventário: %d   encaixe %s", inv_left(dc.cur), k->cat == DC_FLOOR ? "10 cm" : "5 cm");
		ui_text(x + 16, y + 34, 1, 0xFFB8BCC6, s);
		ui_text_center(w * 0.5f, rm.h - 34, 1, 0xFFD1D1D1, k->cat == DC_WALL ? "A colocar   Cima/Baixo trocar   Y desfazer   B inventário   Andar: chegue perto da parede"
										   : "A colocar   LB/RB girar   Cima/Baixo trocar   Y desfazer   B inventário");
	} else if (dc.mode == DM_PICK) {
		ui_rect(x, y, 420, 62, 0xD8101114);
		ui_rect(x, y, 420, 2, 0xFF6ACB1B);
		ui_text(x + 16, y + 10, 1, 0xFFFFFFFF, dc.aim >= 0 ? dcat[decos[dc.aim].id].name : "Aponte para um item novo");
		ui_text(x + 16, y + 34, 1, 0xFFB8BCC6, "A mover   Y guardar no inventário   B menu");
	} else {
		ui_rect(x, y, 380, 62 + PAPERS * 30 + 20, 0xD8101114);
		ui_rect(x, y, 380, 2, 0xFF6ACB1B);
		ui_text(x + 20, y + 16, 2, 0xFFFFFFFF, "PAPEL DE PAREDE");
		for (int i = 0; i < PAPERS; i++) {
			if (i == paper)
				ui_rect(x + 10, y + 56 + (float)i * 30, 360, 28, 0xFF4F9A12);
			ui_text(x + 20, y + 62 + (float)i * 30, 1, 0xFFE8FFD0, paper_def[i].name);
		}
		ui_text(x + 20, y + 66 + PAPERS * 30, 1, 0xFF8C9099, "Cima/Baixo ver   A aplicar   B cancelar");
	}
	if (dc.msg_t > 0)
		ui_text_center(w * 0.5f, rm.h * 0.8f, 1, 0xFFFFE08A, dc.msg);
}

#endif
