// Anexo técnico (v24): sala ao lado do quarto, ligada pela porta da parede oeste.
// Tem a mesa do PC gamer e a bancada de assistência técnica. Por enquanto tudo é visual (sem interação).
// Incluído só pelo room.c, antes de draw_scene.
#ifndef ROOM_ANNEX_H
#define ROOM_ANNEX_H

#define AX_LEN (-RX - AX0)
// v45: garagem a oeste do anexo (porta na parede oeste, perto da mesa do PC). Detalhes em garage.h.
#define GX0 (-11.6f)
#define GRZ 2.3f
#define GD_ZA (-0.10f)
#define GD_ZB 1.0f
static bool garage_blocked(float x, float z);
static bool garage_open(void);
static void draw_wall_gdoor(void);
static void draw_gdoorway_a(void);
#define PC_Y 0.77f
#define BENCH_Y 0.93f

static int annex_t;
static bool annex_was;

// v42: porta de saída da casa, na parede norte do anexo (entre a mesa do PC e o quarto).
// A olhando para ela: a porta abre para fora, o jogador sai andando e a tela clareia; depois volta ao menu.
#define EXIT_X0 (-3.12f)
#define EXIT_X1 (-2.30f)
#define EXIT_H 2.06f
#define EXIT_X ((EXIT_X0 + EXIT_X1) * 0.5f)
#define EXIT_FRAMES 92
static int exit_t; // 0 fechada; 1.. quadros desde que o jogador abriu
static bool exit_aim; // olhando para a porta, perto o bastante

// Colisão do anexo (x0, x1, z0, z1): mesa do PC, cadeira, bancada e estante de peças.
static const float annex_solid[4][4] = { { -5.05f, -3.2f, 1.1f, 1.8f }, { -4.3f, -3.9f, 0.42f, 0.82f }, { -5.2f, -3.05f, -1.8f, -1.14f }, { -5.4f, -5.06f, -1.1f, -0.22f } };

static bool annex_blocked(float x, float z)
{
	for (int i = 0; i < 4; i++)
		if (x > annex_solid[i][0] - PLAYER_R && x < annex_solid[i][1] + PLAYER_R && z > annex_solid[i][2] - PLAYER_R && z < annex_solid[i][3] + PLAYER_R)
			return true;
	return garage_blocked(x, z);
}

static V3 dwp(float z, float y, float layer, float sg) { return (V3){ -RX + sg * 0.004f * layer, y, z }; }

// Batente da porta aberta; sg = +1 lado do quarto, -1 lado do anexo.
static void draw_doorway(float sg)
{
	const float za = DOOR_ZA, zb = DOOR_ZB, h = DOOR_H, f = 0.07f;
	const uint32_t c = 0xFF08080A;
	quad(dwp(zb + f, h + f, 1, sg), dwp(za - f, h + f, 1, sg), dwp(za - f, h, 1, sg), dwp(zb + f, h, 1, sg), c, 1.0f);
	quad(dwp(za, h, 1, sg), dwp(za - f, h, 1, sg), dwp(za - f, 0, 1, sg), dwp(za, 0, 1, sg), c, 1.0f);
	quad(dwp(zb + f, h, 1, sg), dwp(zb, h, 1, sg), dwp(zb, 0, 1, sg), dwp(zb + f, 0, 1, sg), c, 1.0f);
	quad(dwp(zb, h - 0.005f, 2, sg), dwp(za, h - 0.005f, 2, sg), dwp(za, h - 0.025f, 2, sg), dwp(zb, h - 0.025f, 2, sg), 0xFF7BE02A, -1.0f);
	quad((V3){ -RX - 0.1f, 0.003f, zb }, (V3){ -RX + 0.1f, 0.003f, zb }, (V3){ -RX + 0.1f, 0.003f, za }, (V3){ -RX - 0.1f, 0.003f, za }, 0xFF6C7078, 1.0f);
}

// Parede oeste do quarto (e leste do anexo) com o vão da porta aberto.
static void draw_wall_door(void)
{
	const V3 u = { 0, 0, 1 };
	draw_wall((V3){ -RX, 0, -RZ }, u, DOOR_ZA + RZ);
	draw_wall((V3){ -RX, 0, DOOR_ZB }, u, RZ - DOOR_ZB);
	const V3 o = { -RX, 0, DOOR_ZA };
	const float w = DOOR_ZB - DOOR_ZA;
	band(o, u, 0, w, DOOR_H, RH - 0.14f, 0xFF23252A, 0xFF181A1D, 1, 2);
	band(o, u, 0, w, RH - 0.1f, RH, 0xFF161719, 0xFF0A0A0B, 2, 1);
	eband(o, u, 0, w, RH - 0.13f, RH - 0.1f, 0xFF9CFF48, 0xFF6ACB1B);
}

static void annex_floor(void)
{
	surf((V3){ AX0, 0, RZ }, (V3){ -RX, 0, RZ }, (V3){ -RX, 0, -RZ }, (V3){ AX0, 0, -RZ }, 0xFF08090A, 0xFF08090A, 4, 4, 1.0f);
	const int nx = 8, nz = 9;
	const float tw = AX_LEN / (float)nx, td = 2.0f * RZ / (float)nz;
	for (int j = 0; j < nz; j++) {
		for (int i = 0; i < nx; i++) {
			const float x0 = AX0 + (float)i * tw + 0.008f, x1 = x0 + tw - 0.016f, z0 = -RZ + (float)j * td + 0.008f, z1 = z0 + td - 0.016f;
			const uint32_t c = ((i + j) & 1) ? 0xFF3A3D43 : 0xFF2F3237;
			quad((V3){ x0, 0.001f, z1 }, (V3){ x1, 0.001f, z1 }, (V3){ x1, 0.001f, z0 }, (V3){ x0, 0.001f, z0 }, c, 1.0f);
		}
	}
	// Faixa de segurança em frente à bancada.
	for (int k = 0; k < 11; k++) {
		const float x0 = -5.2f + 0.19f * (float)k;
		quad((V3){ x0, 0.002f, -1.08f }, (V3){ x0 + 0.19f, 0.002f, -1.08f }, (V3){ x0 + 0.19f, 0.002f, -1.14f }, (V3){ x0, 0.002f, -1.14f }, (k & 1) ? 0xFF121214 : 0xFFE8C020, 1.0f);
	}
}

static void annex_ceiling(void)
{
	surf((V3){ AX0, RH, -RZ }, (V3){ -RX, RH, -RZ }, (V3){ -RX, RH, RZ }, (V3){ AX0, RH, RZ }, 0xFF202226, 0xFF202226, 6, 6, 1.0f);
	for (int k = 0; k < 2; k++) { // duas réguas de LED
		const float x = -4.4f + 1.2f * (float)k;
		quad((V3){ x - 0.12f, RH - 0.008f, -1.2f }, (V3){ x + 0.12f, RH - 0.008f, -1.2f }, (V3){ x + 0.12f, RH - 0.008f, 1.2f }, (V3){ x - 0.12f, RH - 0.008f, 1.2f }, 0x24C8E0FF, -1.0f);
		quad((V3){ x - 0.05f, RH - 0.012f, -1.2f }, (V3){ x + 0.05f, RH - 0.012f, -1.2f }, (V3){ x + 0.05f, RH - 0.012f, 1.2f }, (V3){ x - 0.05f, RH - 0.012f, 1.2f }, 0xFFE8F0FF, -1.0f);
	}
}

// Pegboard com ferramentas e emblema de engrenagem na parede sul, acima da bancada.
static void annex_decor(void)
{
	const V3 o = { AX0, 0, -RZ }, u = { 1, 0, 0 };
	band(o, u, 0.15f, 2.45f, 1.15f, 2.2f, 0xFF2C2F36, 0xFF24262C, 1, 1);
	for (int k = 0; k < 5; k++) { // chaves de fenda
		const float s = 0.35f + 0.12f * (float)k;
		band(o, u, s, s + 0.025f, 1.8f, 2.0f, (k & 1) ? 0xFFE0A020 : 0xFFC02020, 0xFF6A4A10, 1, 1);
		band(o, u, s + 0.009f, s + 0.016f, 1.62f, 1.8f, 0xFFC8CCD4, 0xFF8C9099, 1, 1);
	}
	band(o, u, 1.2f, 1.26f, 1.55f, 1.95f, 0xFFC02020, 0xFF801010, 1, 1); // alicates
	band(o, u, 1.3f, 1.36f, 1.55f, 1.95f, 0xFF2050B0, 0xFF102060, 1, 1);
	band(o, u, 1.55f, 1.6f, 1.4f, 1.95f, 0xFFA9ADB6, 0xFF6C7078, 1, 1); // chave inglesa
	wdisc(o, u, 1.575f, 2.0f, 0.05f, 0xFFA9ADB6, 1.0f);
	wdisc(o, u, 1.575f, 2.0f, 0.024f, 0xFF2C2F36, 1.0f);
	wdisc(o, u, 2.0f, 1.5f, 0.08f, 0xFFE0C020, 1.0f); // fita
	wdisc(o, u, 2.0f, 1.5f, 0.04f, 0xFF2C2F36, 1.0f);
	band(o, u, 0.6f, 1.9f, 2.26f, 2.4f, 0xFF0A0A0C, 0xFF050506, 1, 1); // placa com engrenagem
	eband(o, u, 0.6f, 1.9f, 2.4f, 2.41f, 0xFF7BE02A, 0xFF4FA812);
	eband(o, u, 0.6f, 1.9f, 2.25f, 2.26f, 0xFF7BE02A, 0xFF4FA812);
	wdisc(o, u, 1.25f, 2.33f, 0.055f, 0xFF7BE02A, -1.0f);
	wdisc(o, u, 1.25f, 2.33f, 0.034f, 0xFF050606, 1.0f);
	wdisc(o, u, 1.25f, 2.33f, 0.014f, 0xFF7BE02A, -1.0f);
	eband(o, u, 0.7f, 1.12f, 2.325f, 2.335f, 0xFF7BE02A, 0xFF7BE02A);
	eband(o, u, 1.38f, 1.8f, 2.325f, 2.335f, 0xFF7BE02A, 0xFF7BE02A);
	// Brilho do RGB atrás do monitor, na parede norte.
	disc(v3(-4.2f, 1.2f, RZ - 0.01f), v3(0.8f, 0, 0), v3(0, 0.45f, 0), 0x203AD0FF, -1.0f);
	disc(v3(-4.2f, 1.2f, RZ - 0.011f), v3(0.5f, 0, 0), v3(0, 0.28f, 0), 0x28B03AFF, -1.0f);
}

// ---- Mesa do PC gamer (parede norte) ----
static void obj_pcdesk(void)
{
	box(-5.05f, 0.72f, 1.1f, -3.2f, PC_Y, 1.78f, 0xFF16171A, 2);
	box(-5.05f, 0.0f, 1.1f, -5.0f, 0.72f, 1.78f, 0xFF1A1B1F, 1);
	box(-3.25f, 0.0f, 1.1f, -3.2f, 0.72f, 1.78f, 0xFF1A1B1F, 1);
	box(-5.0f, 0.3f, 1.73f, -3.25f, 0.72f, 1.78f, 0xFF0E0F11, 1);
	qz(-5.05f, -3.2f, 0.725f, 0.74f, 1.1f, -1, 0xFF7BE02A, -1.0f);
	// Tapete.
	box(-4.78f, PC_Y, 1.16f, -3.65f, PC_Y + 0.004f, 1.62f, 0xFF0E0F12, 1);
	qz(-4.78f, -3.65f, PC_Y, PC_Y + 0.004f, 1.1595f, -1, 0xFF3AD0FF, -1.0f);
	// Monitor.
	const float mx0 = -4.68f, mx1 = -3.72f, my0 = 0.99f, my1 = 1.46f, sw = mx1 - mx0, sh = my1 - my0;
	box(-4.22f, PC_Y, 1.56f, -4.18f, my0, 1.62f, 0xFF0C0C0E, 1);
	box(-4.34f, PC_Y + 0.004f, 1.48f, -4.06f, PC_Y + 0.016f, 1.66f, 0xFF0C0C0E, 1);
	box(mx0 - 0.015f, my0 - 0.015f, 1.585f, mx1 + 0.015f, my1 + 0.015f, 1.625f, 0xFF050506, 1);
#define SX(a) (mx0 + sw * (a))
#define SY(a) (my0 + sh * (a))
	// v59: área de trabalho de PC moderno (papel de parede, ícones, janela do launcher, barra de tarefas com iniciar, busca, bandeja e relógio)
#define SR(xa, xb, ya, yb, zl, col) qz(SX(xa), SX(xb), SY(ya), SY(yb), (zl), -1, (col), -1.0f)
	{
		static const uint32_t wp[8] = { 0xFF0B1638, 0xFF12235A, 0xFF1A3280, 0xFF2A48B0, 0xFF4A5CC8, 0xFF6A5CC8, 0xFF8A62C0, 0xFFB070B0 }; // degradê do papel de parede
		for (int k = 0; k < 8; k++)
			SR(0.0f, 1.0f, 1.0f - 0.125f * (float)(k + 1), 1.0f - 0.125f * (float)k, 1.5845f, wp[k]);
		SR(0.70f, 0.96f, 0.55f, 0.58f, 1.5844f, 0x40FFFFFF); // brilho de fundo
		SR(0.82f, 0.92f, 0.46f, 0.66f, 1.5844f, 0x30FFFFFF);
		static const uint32_t ic[4] = { 0xFF8A94A8, 0xFFE8B830, 0xFF2B8CFF, 0xFF3AB04A }; // lixeira, arquivos, navegador, jogos
		for (int k = 0; k < 4; k++) {
			const float y = 0.84f - 0.17f * (float)k;
			SR(0.03f, 0.10f, y - 0.07f, y + 0.03f, 1.5843f, ic[k]);
			SR(0.04f, 0.09f, y - 0.05f, y + 0.01f, 1.5842f, 0x40FFFFFF);
			SR(0.035f, 0.095f, y - 0.095f, y - 0.08f, 1.5843f, 0xFFE8EEF8); // nome do ícone
		}
		SR(0.225f, 0.865f, 0.15f, 0.895f, 1.5843f, 0x90000000); // sombra da janela
		SR(0.22f, 0.86f, 0.82f, 0.90f, 1.5842f, 0xFF1B2030); // barra de título
		SR(0.24f, 0.40f, 0.845f, 0.875f, 1.5841f, 0xFFE8EEF8);
		SR(0.735f, 0.755f, 0.84f, 0.88f, 1.5841f, 0xFF5A6278);
		SR(0.765f, 0.785f, 0.84f, 0.88f, 1.5841f, 0xFF5A6278);
		SR(0.795f, 0.855f, 0.82f, 0.90f, 1.5841f, 0xFFD83A3A); // fechar
		SR(0.22f, 0.86f, 0.16f, 0.82f, 1.5842f, 0xFFE8ECF4); // corpo da janela
		SR(0.22f, 0.38f, 0.16f, 0.82f, 1.5841f, 0xFF2A3350); // menu lateral
		for (int k = 0; k < 4; k++)
			SR(0.235f, 0.365f, 0.69f - 0.08f * (float)k, 0.74f - 0.08f * (float)k, 1.5840f, k == 0 ? 0xFF2B7BE0 : 0xFF3E4A6E);
		SR(0.41f, 0.62f, 0.74f, 0.78f, 1.5841f, 0xFF1B2030); // título da seção
		static const uint32_t cc[3] = { 0xFFE04A5A, 0xFF3AA0E0, 0xFF58B040 };
		for (int k = 0; k < 3; k++) {
			const float x = 0.41f + 0.145f * (float)k;
			SR(x, x + 0.13f, 0.46f, 0.68f, 1.5841f, cc[k]);
			SR(x, x + 0.13f, 0.58f, 0.68f, 1.5840f, 0x38FFFFFF);
			SR(x, x + 0.13f, 0.40f, 0.44f, 1.5841f, 0xFF3E4A6E);
		}
		SR(0.41f, 0.84f, 0.29f, 0.33f, 1.5841f, 0xFFC8D0E0); // barra de progresso
		SR(0.41f, 0.68f, 0.29f, 0.33f, 1.5840f, 0xFF2B7BE0);
		SR(0.41f, 0.60f, 0.21f, 0.25f, 1.5841f, 0xFF8A94B0);
		SR(0.0f, 1.0f, 0.0f, 0.08f, 1.5842f, 0xE60A0F1F); // barra de tarefas
		SR(0.0f, 1.0f, 0.08f, 0.085f, 1.5841f, 0xFF2A3350);
		SR(0.015f, 0.033f, 0.012f, 0.038f, 1.5840f, 0xFF2B8CFF); // iniciar (4 quadrados)
		SR(0.037f, 0.055f, 0.012f, 0.038f, 1.5840f, 0xFF2B8CFF);
		SR(0.015f, 0.033f, 0.042f, 0.068f, 1.5840f, 0xFF2B8CFF);
		SR(0.037f, 0.055f, 0.042f, 0.068f, 1.5840f, 0xFF2B8CFF);
		SR(0.08f, 0.28f, 0.015f, 0.065f, 1.5841f, 0xFF2A3350); // busca
		SR(0.09f, 0.11f, 0.028f, 0.052f, 1.5840f, 0xFF8A94B0);
		SR(0.125f, 0.22f, 0.036f, 0.044f, 1.5840f, 0xFF5A6278);
		static const uint32_t pin[5] = { 0xFFE8B830, 0xFF2B8CFF, 0xFF3AB04A, 0xFFE04A5A, 0xFF8A94B0 };
		for (int k = 0; k < 5; k++)
			SR(0.31f + 0.055f * (float)k, 0.35f + 0.055f * (float)k, 0.018f, 0.062f, 1.5841f, pin[k]);
		SR(0.365f, 0.405f, 0.008f, 0.014f, 1.5840f, 0xFF2B8CFF); // app aberto
		for (int k = 0; k < 3; k++) // wifi
			SR(0.78f + 0.012f * (float)k, 0.79f + 0.012f * (float)k, 0.02f, 0.03f + 0.012f * (float)k, 1.5841f, 0xFFB8C0D8);
		SR(0.83f, 0.85f, 0.025f, 0.055f, 1.5841f, 0xFFB8C0D8); // som
		SR(0.87f, 0.89f, 0.03f, 0.05f, 1.5841f, 0xFF58C060); // bateria/rede
		SR(0.91f, 0.975f, 0.044f, 0.06f, 1.5840f, 0xFFE8EEF8); // hora
		SR(0.91f, 0.975f, 0.02f, 0.034f, 1.5840f, 0xFF8A94B0); // data
	}
	qz(SX(0.49f), SX(0.51f), my1 + 0.001f, my1 + 0.012f, 1.5846f, -1, 0xFF1A1A1E, 1.0f); // webcam
	qz(SX(0.498f), SX(0.502f), my1 + 0.005f, my1 + 0.008f, 1.5845f, -1, 0xFF3AD0FF, -1.0f);
#undef SR
#undef SX
#undef SY
	if (rm.ey > PC_Y + 0.01f) // luz da tela no tapete
		quad(v3(mx0, PC_Y + 0.0055f, 1.5f), v3(mx1, PC_Y + 0.0055f, 1.5f), v3(mx1 - 0.1f, PC_Y + 0.0055f, 1.2f), v3(mx0 + 0.1f, PC_Y + 0.0055f, 1.2f), 0x2A5AA0FF, -1.0f);
	// Teclado RGB e mouse.
	const float ky = PC_Y + 0.004f;
	box(-4.5f, ky, 1.26f, -3.95f, ky + 0.018f, 1.46f, 0xFF0A0A0C, 1);
	if (rm.ey > ky + 0.018f) {
		static const uint32_t rgb[5] = { 0xFFFF3A3A, 0xFFFFB020, 0xFF7BE02A, 0xFF3AD0FF, 0xFFB03AFF };
		const float y1 = ky + 0.0185f, y2 = ky + 0.0187f;
		for (int k = 0; k < 5; k++) {
			const float xa = -4.49f + 0.108f * (float)k;
			quad(v3(xa, y1, 1.45f), v3(xa + 0.108f, y1, 1.45f), v3(xa + 0.108f, y1, 1.27f), v3(xa, y1, 1.27f), rgb[k], -1.0f);
		}
		for (int r = 0; r < 5; r++) { // v59: teclas individuais (a barra de espaço na última fileira)
			const float zk = 1.448f - 0.036f * (float)r;
			for (int c = 0; c < 14; c++) {
				if (r == 4 && (c < 3 || c > 9))
					continue;
				if (r == 4 && c > 3)
					continue;
				const float xk = -4.495f + 0.0385f * (float)c, wk = r == 4 ? 0.0385f * 7.0f - 0.006f : 0.032f;
				quad(v3(xk, y2, zk), v3(xk + wk, y2, zk), v3(xk + wk, y2, zk - 0.028f), v3(xk, y2, zk - 0.028f), (r == 0 || c == 0 || c == 13) ? 0xFF2A2C34 : 0xFF1A1C22, 1.0f);
			}
		}
	}
	box(-3.86f, ky, 1.32f, -3.80f, ky + 0.02f, 1.43f, 0xFF111214, 1);
	if (rm.ey > ky + 0.02f)
		quad(v3(-3.835f, ky + 0.0205f, 1.425f), v3(-3.825f, ky + 0.0205f, 1.425f), v3(-3.825f, ky + 0.0205f, 1.395f), v3(-3.835f, ky + 0.0205f, 1.395f), 0xFF3AD0FF, -1.0f);
	// Caixa de som.
	box(-5.0f, PC_Y, 1.5f, -4.82f, PC_Y + 0.2f, 1.66f, 0xFF121214, 1);
	dz(-4.91f, PC_Y + 0.07f, 1.4994f, 0.045f, -1, 0xFF2A2C32, 1.0f);
	dz(-4.91f, PC_Y + 0.07f, 1.4992f, 0.016f, -1, 0xFF0A0A0C, 1.0f);
	dz(-4.91f, PC_Y + 0.16f, 1.4994f, 0.02f, -1, 0xFF2A2C32, 1.0f);
	// Gabinete com coolers RGB e lateral de vidro.
	const float tx0 = -3.60f, tx1 = -3.36f, tz0 = 1.30f, tz1 = 1.72f, ty0 = PC_Y, ty1 = 1.24f;
	box(tx0, ty0, tz0, tx1, ty1, tz1, 0xFF0C0C0E, 1);
	for (int k = 0; k < 3; k++) {
		const float cy = ty0 + 0.075f + 0.14f * (float)k, cx = (tx0 + tx1) * 0.5f;
		dz(cx, cy, tz0 - 0.0006f, 0.062f, -1, 0xFF3AD0FF, -1.0f);
		dz(cx, cy, tz0 - 0.0008f, 0.052f, -1, 0xFF0A0A0C, 1.0f);
		dz(cx, cy, tz0 - 0.0010f, 0.016f, -1, 0xFF1C1C20, 1.0f);
	}
	qz(tx0 + 0.01f, tx0 + 0.04f, ty1 - 0.04f, ty1 - 0.02f, tz0 - 0.0006f, -1, 0xFF7BE02A, -1.0f);
	qx(tz0 + 0.03f, tz1 - 0.03f, ty0 + 0.03f, ty1 - 0.03f, tx1 + 0.0006f, 1, 0xFF141C26, 1.0f);
	qx(tz0 + 0.06f, tz1 - 0.08f, ty0 + 0.22f, ty0 + 0.27f, tx1 + 0.0008f, 1, 0xFF1A1C22, 1.0f); // placa de vídeo
	qx(tz0 + 0.06f, tz1 - 0.08f, ty0 + 0.265f, ty0 + 0.27f, tx1 + 0.001f, 1, 0xFF3AD0FF, -1.0f);
	qx(tz0 + 0.005f, tz0 + 0.015f, ty0 + 0.03f, ty1 - 0.03f, tx1 + 0.0008f, 1, 0xFFFF3AA0, -1.0f);
	qx(tz1 - 0.05f, tz1 - 0.04f, ty0 + 0.03f, ty1 - 0.03f, tx1 + 0.0008f, 1, 0xFFB03AFF, -1.0f);
}

// ---- Cadeira gamer ----
static void obj_pcchair(void)
{
	const float cx = -4.1f, cz = 0.62f;
	for (int k = 0; k < 5; k++) {
		const float a = (float)k * (2.0f * PI_F / 5.0f) + 0.2f, ex_ = cx + cosf(a) * 0.26f, ez_ = cz + sinf(a) * 0.26f;
		ribbon(v3(cx, 0.062f, cz), v3(ex_, 0.062f, ez_), 0.034f, 0xFF0C0C0E, 1.0f);
		tube_y(ex_, ez_, 0.020f, 0.020f, 0.0f, 0.05f, 0xFF050506, 8, 1.0f);
	}
	tube_y(cx, cz, 0.030f, 0.030f, 0.07f, 0.44f, 0xFFA9ADB6, 10, 1.0f);
	box(cx - 0.25f, 0.44f, cz - 0.24f, cx + 0.25f, 0.52f, cz + 0.26f, 0xFF15161A, 1);
	box(cx - 0.27f, 0.46f, cz - 0.22f, cx - 0.25f, 0.56f, cz + 0.24f, 0xFF7BE02A, 1);
	box(cx + 0.25f, 0.46f, cz - 0.22f, cx + 0.27f, 0.56f, cz + 0.24f, 0xFF7BE02A, 1);
	box(cx - 0.24f, 0.52f, cz - 0.30f, cx + 0.24f, 1.20f, cz - 0.22f, 0xFF15161A, 1);
	box(cx - 0.17f, 1.20f, cz - 0.29f, cx + 0.17f, 1.40f, cz - 0.23f, 0xFF15161A, 1);
	qz(cx - 0.02f, cx + 0.02f, 0.60f, 1.40f, cz - 0.3006f, -1, 0xFF7BE02A, 1.0f);
	box(cx - 0.31f, 0.56f, cz - 0.05f, cx - 0.27f, 0.70f, cz + 0.05f, 0xFF0E0F11, 1);
	box(cx + 0.27f, 0.56f, cz - 0.05f, cx + 0.31f, 0.70f, cz + 0.05f, 0xFF0E0F11, 1);
	box(cx - 0.33f, 0.70f, cz - 0.12f, cx - 0.25f, 0.725f, cz + 0.18f, 0xFF202227, 1);
	box(cx + 0.25f, 0.70f, cz - 0.12f, cx + 0.33f, 0.725f, cz + 0.18f, 0xFF202227, 1);
}

// ---- Bancada de assistência técnica (parede sul) ----
static void obj_bench(void)
{
	const float BY = BENCH_Y;
	box(-5.2f, 0.88f, -1.8f, -3.05f, BY, -1.14f, 0xFF4A4D56, 2);
	box(-5.2f, 0.0f, -1.8f, -5.14f, 0.88f, -1.74f, 0xFF202226, 1);
	box(-3.11f, 0.0f, -1.8f, -3.05f, 0.88f, -1.74f, 0xFF202226, 1);
	box(-5.2f, 0.0f, -1.2f, -5.14f, 0.88f, -1.14f, 0xFF202226, 1);
	box(-3.11f, 0.0f, -1.2f, -3.05f, 0.88f, -1.14f, 0xFF202226, 1);
	box(-5.2f, 0.28f, -1.8f, -3.05f, 0.31f, -1.14f, 0xFF3A3D45, 1);
	box(-5.2f, 0.31f, -1.8f, -3.05f, 0.88f, -1.77f, 0xFF202226, 1);
	box(-4.1f, 0.0f, -1.78f, -3.3f, 0.88f, -1.16f, 0xFF2A2C32, 1); // gaveteiro
	for (int k = 0; k < 4; k++) {
		const float y = 0.08f + 0.2f * (float)k;
		qz(-4.08f, -3.32f, y, y + 0.18f, -1.1595f, 1, 0xFF383A42, 1.0f);
		qz(-3.78f, -3.62f, y + 0.09f, y + 0.1f, -1.159f, 1, 0xFFC8CCD4, 1.0f);
	}
	// Caixas de peças na prateleira de baixo.
	box(-5.1f, 0.31f, -1.7f, -4.7f, 0.43f, -1.3f, 0xFF3A6EA8, 1);
	box(-4.6f, 0.31f, -1.7f, -4.25f, 0.4f, -1.4f, 0xFFA67C45, 1);
	if (rm.ey > BY)
		quad(v3(-5.12f, BY + 0.0008f, -1.2f), v3(-3.12f, BY + 0.0008f, -1.2f), v3(-3.12f, BY + 0.0008f, -1.74f), v3(-5.12f, BY + 0.0008f, -1.74f), 0xFF1D3A24, 1.0f);
	// Xbox 360 aberto para conserto.
	box(-4.9f, BY, -1.66f, -4.56f, BY + 0.035f, -1.38f, 0xFF1C1C1F, 1);
	const float t = BY + 0.0355f;
	if (rm.ey > t) {
		quad(v3(-4.88f, t, -1.4f), v3(-4.58f, t, -1.4f), v3(-4.58f, t, -1.64f), v3(-4.88f, t, -1.64f), 0xFF1F5A2A, 1.0f);
		box(-4.86f, t, -1.62f, -4.74f, t + 0.035f, -1.50f, 0xFFB8BCC6, 1);
		box(-4.72f, t, -1.60f, -4.64f, t + 0.03f, -1.48f, 0xFFC27A3A, 1);
		disc(v3(-4.76f, t + 0.001f, -1.45f), v3(0.04f, 0, 0), v3(0, 0, 0.04f), 0xFF0A0A0C, 1.0f);
		disc(v3(-4.76f, t + 0.0012f, -1.45f), v3(0.012f, 0, 0), v3(0, 0, 0.012f), 0xFF3A3D45, 1.0f);
		quad(v3(-4.68f, t + 0.0005f, -1.43f), v3(-4.62f, t + 0.0005f, -1.43f), v3(-4.62f, t + 0.0005f, -1.40f), v3(-4.68f, t + 0.0005f, -1.40f), 0xFF0A0A0C, 1.0f);
		quad(v3(-4.86f, t + 0.0005f, -1.43f), v3(-4.82f, t + 0.0005f, -1.43f), v3(-4.82f, t + 0.0005f, -1.40f), v3(-4.86f, t + 0.0005f, -1.40f), 0xFFE0B040, 1.0f);
	}
	box(-4.50f, BY, -1.66f, -4.19f, BY + 0.03f, -1.38f, 0xFF1C1C1F, 1); // tampa solta
	if (rm.ey > BY + 0.03f) {
		quad(v3(-4.47f, BY + 0.0305f, -1.42f), v3(-4.22f, BY + 0.0305f, -1.42f), v3(-4.22f, BY + 0.0305f, -1.62f), v3(-4.47f, BY + 0.0305f, -1.62f), 0xFF26262A, 1.0f);
		quad(v3(-4.47f, BY + 0.0309f, -1.55f), v3(-4.22f, BY + 0.0309f, -1.55f), v3(-4.22f, BY + 0.0309f, -1.56f), v3(-4.47f, BY + 0.0309f, -1.56f), 0xFF7BE02A, -1.0f);
	}
	// Bandejas com parafusos.
	box(-4.05f, BY, -1.62f, -3.88f, BY + 0.025f, -1.42f, 0xFF2050B0, 1);
	box(-4.05f, BY, -1.38f, -3.88f, BY + 0.025f, -1.20f, 0xFFC02020, 1);
	if (rm.ey > BY + 0.025f)
		for (int k = 0; k < 4; k++) {
			disc(v3(-4.02f + 0.04f * (float)(k & 1), BY + 0.0262f, -1.58f + 0.05f * (float)(k >> 1)), v3(0.006f, 0, 0), v3(0, 0, 0.006f), 0xFFC8CCD4, 1.0f);
			disc(v3(-4.02f + 0.04f * (float)(k & 1), BY + 0.0262f, -1.34f + 0.05f * (float)(k >> 1)), v3(0.006f, 0, 0), v3(0, 0, 0.006f), 0xFFE0B040, 1.0f);
		}
	// Estação de solda.
	box(-3.82f, BY, -1.56f, -3.64f, BY + 0.06f, -1.40f, 0xFF2A2C32, 1);
	qz(-3.80f, -3.66f, BY + 0.03f, BY + 0.05f, -1.3995f, 1, 0xFF0A0A0C, 1.0f);
	qz(-3.78f, -3.70f, BY + 0.034f, BY + 0.046f, -1.3994f, 1, 0xFFFF3A2A, -1.0f);
	dz(-3.73f, BY + 0.015f, -1.3995f, 0.012f, 1, 0xFFC8CCD4, 1.0f);
	tube_y(-3.58f, -1.52f, 0.012f, 0.012f, BY, BY + 0.07f, 0xFFA9ADB6, 8, 1.0f);
	ribbon(v3(-3.58f, BY + 0.05f, -1.45f), v3(-3.58f, BY + 0.075f, -1.57f), 0.012f, 0xFFE0A020, 1.0f);
	ribbon(v3(-3.58f, BY + 0.075f, -1.57f), v3(-3.58f, BY + 0.078f, -1.62f), 0.006f, 0xFFC8CCD4, 1.0f);
	disc(v3(-3.58f, BY + 0.079f, -1.625f), v3(0.006f, 0, 0), v3(0, 0, 0.006f), 0xFFFF7A18, -1.0f);
	// Multímetro com as pontas.
	box(-3.55f, BY, -1.50f, -3.43f, BY + 0.03f, -1.30f, 0xFFE0B020, 1);
	if (rm.ey > BY + 0.03f) {
		const float y = BY + 0.0305f;
		quad(v3(-3.54f, y, -1.34f), v3(-3.44f, y, -1.34f), v3(-3.44f, y, -1.40f), v3(-3.54f, y, -1.40f), 0xFF9BBC0F, -1.0f);
		disc(v3(-3.49f, y, -1.45f), v3(0.025f, 0, 0), v3(0, 0, 0.025f), 0xFF202226, 1.0f);
		disc(v3(-3.49f, y + 0.0004f, -1.45f), v3(0.004f, 0, 0), v3(0, 0, 0.012f), 0xFFE8E8E0, 1.0f);
	}
	ribbon(v3(-3.50f, BY + 0.02f, -1.50f), v3(-3.40f, BY + 0.004f, -1.66f), 0.006f, 0xFFC02020, 1.0f);
	ribbon(v3(-3.48f, BY + 0.02f, -1.50f), v3(-3.46f, BY + 0.004f, -1.68f), 0.006f, 0xFF111214, 1.0f);
	// Osciloscópio.
	box(-3.37f, BY, -1.75f, -3.12f, BY + 0.2f, -1.42f, 0xFF3A3D45, 1);
	qz(-3.35f, -3.14f, BY + 0.06f, BY + 0.18f, -1.4195f, 1, 0xFF0A1A0A, -1.0f);
	for (int k = 0; k < 6; k++) {
		const float xa = -3.34f + 0.033f * (float)k, ya = BY + 0.12f + ((k & 1) ? 0.04f : -0.04f), yb = BY + 0.12f + ((k & 1) ? -0.04f : 0.04f);
		if (rm.ez > -1.42f)
			ribbon(v3(xa, ya, -1.4194f), v3(xa + 0.033f, yb, -1.4194f), 0.004f, 0xFF7BE02A, -1.0f);
	}
	dz(-3.31f, BY + 0.03f, -1.4195f, 0.013f, 1, 0xFFC8CCD4, 1.0f);
	dz(-3.25f, BY + 0.03f, -1.4195f, 0.013f, 1, 0xFFC8CCD4, 1.0f);
	dz(-3.19f, BY + 0.03f, -1.4195f, 0.013f, 1, 0xFFC8CCD4, 1.0f);
	// Lupa com luz articulada.
	tube_y(-5.08f, -1.66f, 0.05f, 0.055f, BY, BY + 0.02f, 0xFF202226, 10, 1.0f);
	ribbon(v3(-5.08f, BY + 0.02f, -1.66f), v3(-5.02f, BY + 0.55f, -1.55f), 0.014f, 0xFF3A3D45, 1.0f);
	ribbon(v3(-5.02f, BY + 0.55f, -1.55f), v3(-4.80f, BY + 0.60f, -1.48f), 0.014f, 0xFF3A3D45, 1.0f);
	if (rm.ey > BY + 0.58f) {
		disc(v3(-4.74f, BY + 0.58f, -1.46f), v3(0.09f, 0, 0), v3(0, 0, 0.09f), 0xFF15161A, 1.0f);
		disc(v3(-4.74f, BY + 0.5805f, -1.46f), v3(0.075f, 0, 0), v3(0, 0, 0.075f), 0x50B8E0FF, -1.0f);
	}
	if (rm.ey > BY)
		disc(v3(-4.74f, BY + 0.0016f, -1.46f), v3(0.28f, 0, 0), v3(0, 0, 0.28f), 0x14FFF0C0, -1.0f);
}

// ---- Estante de peças e consoles à espera de conserto (parede oeste) ----
static void obj_rack(void)
{
	const float x0 = AX0, x1 = AX0 + 0.34f, z0 = -1.1f, z1 = z0 + 0.90f; // v45: menor, para abrir a porta da garagem
	static const uint32_t pal[5] = { 0xFF3A6EA8, 0xFFA67C45, 0xFF4A4D56, 0xFF2E6A2E, 0xFF8A3A3A };
	box(x0, 0.0f, z0, x0 + 0.02f, 2.0f, z1, 0xFF1A1B1F, 1);
	box(x0, 0.0f, z0, x1, 2.0f, z0 + 0.04f, 0xFF2A2C32, 1);
	box(x0, 0.0f, z1 - 0.04f, x1, 2.0f, z1, 0xFF2A2C32, 1);
	for (int s = 0; s < 5; s++)
		box(x0, 0.05f + 0.47f * (float)s, z0, x1, 0.08f + 0.47f * (float)s, z1, 0xFF3A3D45, 1);
	for (int s = 0; s < 4; s++) {
		const float y = 0.08f + 0.47f * (float)s;
		for (int k = 0; k < 3; k++) {
			const float z = z0 + 0.06f + 0.28f * (float)k;
			if (s == 3) { // consoles esperando reparo
				const float h = 0.085f;
				box(x0 + 0.03f, y, z, x1 - 0.02f, y + h, z + 0.22f, (k & 1) ? 0xFF1C1C1F : 0xFFCCC8BB, 1);
				qx(z + 0.02f, z + 0.04f, y + 0.03f, y + 0.05f, x1 - 0.02f + 0.0005f, 1, 0xFF7BE02A, -1.0f);
				continue;
			}
			const float h = 0.10f + 0.20f * hash01((uint32_t)(s * 8 + k) + 500u);
			box(x0 + 0.04f, y, z, x1 - 0.02f, y + h, z + 0.22f, pal[(s + k) % 5], 1);
			qx(z + 0.04f, z + 0.18f, y + h * 0.5f - 0.02f, y + h * 0.5f + 0.02f, x1 - 0.02f + 0.0005f, 1, 0xFFE8E0A0, 1.0f);
		}
	}
}

static void draw_annex_furniture(void)
{
	Furniture f[4] = { { -4.1f, 1.45f, obj_pcdesk }, { -4.1f, 0.62f, obj_pcchair }, { -4.1f, -1.45f, obj_bench }, { -5.23f, -0.65f, obj_rack } };
	float d[4];
	for (int i = 0; i < 4; i++)
		d[i] = (f[i].x - rm.ex) * (f[i].x - rm.ex) + (f[i].z - rm.ez) * (f[i].z - rm.ez);
	for (int i = 0; i < 4; i++) { // do mais longe ao mais perto
		int far = i;
		for (int j = i + 1; j < 4; j++)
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

// 0 fechada .. 1 aberta (sobe suave nos primeiros 36 quadros).
static float exit_open(void)
{
	if (exit_t <= 0)
		return 0.0f;
	const float u = clampf((float)exit_t / 36.0f, 0.0f, 1.0f);
	return u * u * (3.0f - 2.0f * u);
}

// O lado de fora (céu, chão e luz): só existe enquanto a porta abre. Vai ANTES de tudo no anexo.
static void draw_exit_outside(void)
{
	if (exit_t <= 0)
		return;
	uint32_t st, sb, gr;
	if (raining)
		st = 0xFF59616C, sb = 0xFF9CA6B0, gr = 0xFF47523F;
	else if (night)
		st = 0xFF050918, sb = 0xFF22386A, gr = 0xFF0B120B;
	else
		st = 0xFF4A9AE8, sb = 0xFFDCF0FF, gr = 0xFF6F9A4C;
	const float z = RZ + 1.6f, x0 = EXIT_X - 3.2f, x1 = EXIT_X + 3.2f;
	surf((V3){ x0, 4.5f, z }, (V3){ x1, 4.5f, z }, (V3){ x1, 0.6f, z }, (V3){ x0, 0.6f, z }, st, sb, 1, 3, -1.0f);
	surf((V3){ x0, 0.6f, z }, (V3){ x1, 0.6f, z }, (V3){ x1, 0.0f, z }, (V3){ x0, 0.0f, z }, gr, shade(gr, 0.7f), 1, 2, -1.0f);
	quad((V3){ x0, 0.0f, RZ }, (V3){ x1, 0.0f, RZ }, (V3){ x1, 0.0f, z }, (V3){ x0, 0.0f, z }, shade(gr, 0.85f), -1.0f);
	disc((V3){ EXIT_X + 1.6f, 3.2f, z - 0.01f }, (V3){ 0.35f, 0, 0 }, (V3){ 0, 0.35f, 0 }, night ? 0xFFF2F5FF : 0xFFFFF0A0, -1.0f); // sol ou lua
	if (!night && !raining) { // calçada de pedra
		quad((V3){ EXIT_X0 - 0.2f, 0.002f, RZ }, (V3){ EXIT_X1 + 0.2f, 0.002f, RZ }, (V3){ EXIT_X1 + 0.2f, 0.002f, z }, (V3){ EXIT_X0 - 0.2f, 0.002f, z }, 0xFFB8B2A4, -1.0f);
		for (int i = 1; i < 6; i++)
			quad((V3){ EXIT_X0 - 0.2f, 0.004f, RZ + 0.27f * (float)i }, (V3){ EXIT_X1 + 0.2f, 0.004f, RZ + 0.27f * (float)i },
				(V3){ EXIT_X1 + 0.2f, 0.004f, RZ + 0.27f * (float)i + 0.012f }, (V3){ EXIT_X0 - 0.2f, 0.004f, RZ + 0.27f * (float)i + 0.012f }, 0xFF8E897C, -1.0f);
	}
}

// Parede norte do anexo com o vão da porta; a verga fecha o alto.
static void draw_annex_north(void)
{
	const V3 u = { 1, 0, 0 };
	draw_wall((V3){ AX0, 0, RZ }, u, EXIT_X0 - AX0);
	draw_wall((V3){ EXIT_X1, 0, RZ }, u, -RX - EXIT_X1);
	const V3 r = { EXIT_X1, 0, RZ };
	band(r, u, 0, -RX - EXIT_X1, 1.045f, RH - 0.14f, 0xFF23252A, 0xFF181A1D, 1, 3); // faixa estreita que o desenho da parede pula
	const V3 o = { EXIT_X0, 0, RZ };
	const float w = EXIT_X1 - EXIT_X0;
	band(o, u, 0, w, EXIT_H, RH - 0.14f, 0xFF23252A, 0xFF181A1D, 1, 2);
	band(o, u, 0, w, RH - 0.1f, RH, 0xFF161719, 0xFF0A0A0B, 2, 1);
	eband(o, u, 0, w, RH - 0.13f, RH - 0.1f, 0xFF9CFF48, 0xFF6ACB1B);
}

#define EWP(x, y, l) ((V3){ (x), (y), RZ - 0.004f * (float)(l) })
// Batente, placa verde e a folha da porta (gira em torno da dobradiça do lado oeste).
static void draw_exit_door(void)
{
	const float f = 0.05f, h = EXIT_H, o = exit_open();
	const uint32_t fc = 0xFF08080A;
	quad(EWP(EXIT_X1 + f, h + f, 1), EWP(EXIT_X0 - f, h + f, 1), EWP(EXIT_X0 - f, h, 1), EWP(EXIT_X1 + f, h, 1), fc, 1.0f);
	quad(EWP(EXIT_X0, h, 1), EWP(EXIT_X0 - f, h, 1), EWP(EXIT_X0 - f, 0, 1), EWP(EXIT_X0, 0, 1), fc, 1.0f);
	quad(EWP(EXIT_X1 + f, h, 1), EWP(EXIT_X1, h, 1), EWP(EXIT_X1, 0, 1), EWP(EXIT_X1 + f, 0, 1), fc, 1.0f);
	quad(EWP(EXIT_X1, h - 0.005f, 2), EWP(EXIT_X0, h - 0.005f, 2), EWP(EXIT_X0, h - 0.025f, 2), EWP(EXIT_X1, h - 0.025f, 2), 0xFF7BE02A, -1.0f);
	// Placa de saída: verde aceso, porta branca e seta.
	const float px = EXIT_X, pw = 0.20f, py0 = h + 0.08f, py1 = h + 0.24f;
	quad(EWP(px + pw + 0.02f, py1 + 0.02f, 1), EWP(px - pw - 0.02f, py1 + 0.02f, 1), EWP(px - pw - 0.02f, py0 - 0.02f, 1), EWP(px + pw + 0.02f, py0 - 0.02f, 1), fc, 1.0f);
	quad(EWP(px + pw, py1, 2), EWP(px - pw, py1, 2), EWP(px - pw, py0, 2), EWP(px + pw, py0, 2), 0xFF2FB830, -1.0f);
	quad(EWP(px - 0.10f, py1 - 0.025f, 3), EWP(px - 0.15f, py1 - 0.025f, 3), EWP(px - 0.15f, py0 + 0.025f, 3), EWP(px - 0.10f, py0 + 0.025f, 3), 0xFFEFFFEF, -1.0f);
	quad(EWP(px + 0.15f, (py0 + py1) * 0.5f, 3), EWP(px + 0.02f, py1 - 0.03f, 3), EWP(px + 0.02f, py0 + 0.03f, 3), EWP(px + 0.02f, py0 + 0.03f, 3), 0xFFEFFFEF, -1.0f);
	if (o > 0.0f) { // luz entrando pelo chão
		const uint32_t lc = night ? 0x30A8C0FF : 0x40FFF0C0;
		quad((V3){ EXIT_X0, 0.004f, RZ }, (V3){ EXIT_X1, 0.004f, RZ }, (V3){ EXIT_X1 + 0.6f * o, 0.004f, RZ - 1.7f * o }, (V3){ EXIT_X0 - 0.6f * o, 0.004f, RZ - 1.7f * o }, lc, -1.0f);
	}
	const float ang = o * 1.45f, ca = cosf(ang), sa = sinf(ang), w = EXIT_X1 - EXIT_X0;
	const float hx = EXIT_X0, hz = RZ - 0.03f;
#define LP(s, y) ((V3){ hx + ca * (s), (y), hz + sa * (s) })
	const uint32_t body = 0xFF3A2C22, panel = 0xFF4A382B, hi = 0xFF5A4636;
	quad(LP(0, h - 0.01f), LP(w, h - 0.01f), LP(w, 0), LP(0, 0), body, 1.0f);
	quad(LP(0.08f, 0.92f), LP(w - 0.08f, 0.92f), LP(w - 0.08f, 0.08f), LP(0.08f, 0.08f), panel, 1.0f); // painel baixo
	quad(LP(0.08f, h - 0.1f), LP(w - 0.08f, h - 0.1f), LP(w - 0.08f, 1.02f), LP(0.08f, 1.02f), panel, 1.0f); // painel alto
	quad(LP(0.08f, 0.92f), LP(w - 0.08f, 0.92f), LP(w - 0.08f, 0.9f), LP(0.08f, 0.9f), hi, 1.0f); // filete de luz
	quad(LP(0.08f, h - 0.1f), LP(w - 0.08f, h - 0.1f), LP(w - 0.08f, h - 0.115f), LP(0.08f, h - 0.115f), hi, 1.0f);
	quad(LP(0, h - 0.01f), LP(w, h - 0.01f), LP(w, h - 0.03f), LP(0, h - 0.03f), 0xFF2A1E16, 1.0f); // topo
	quad(LP(w - 0.1f, 1.04f), LP(w - 0.03f, 1.04f), LP(w - 0.03f, 0.99f), LP(w - 0.1f, 0.99f), 0xFFC8A040, 0.9f); // maçaneta dourada
	quad(LP(w - 0.075f, 1.1f), LP(w - 0.055f, 1.1f), LP(w - 0.055f, 0.93f), LP(w - 0.075f, 0.93f), 0xFFA88030, 0.9f);
	quad(LP(0, 1.55f), LP(0.05f, 1.55f), LP(0.05f, 1.45f), LP(0, 1.45f), 0xFFA9ADB6, 1.0f); // dobradiças
	quad(LP(0, 0.5f), LP(0.05f, 0.5f), LP(0.05f, 0.4f), LP(0, 0.4f), 0xFFA9ADB6, 1.0f);
	if (o > 0.0f) // espessura da borda livre
		quad(LP(w, h - 0.01f), (V3){ hx + ca * w - sa * 0.04f, h - 0.01f, hz + sa * w + ca * 0.04f }, (V3){ hx + ca * w - sa * 0.04f, 0, hz + sa * w + ca * 0.04f }, LP(w, 0), 0xFF22180F, 1.0f);
#undef LP
}
#undef EWP

// A abre a porta (o jogador anda até a saída, a tela clareia) e no fim o quarto fecha. true = sair.
static bool exit_update(void)
{
	exit_t++;
	rm.vf = rm.vs = 0.0f;
	if (exit_t < 52) {
		rm.x += (EXIT_X - rm.x) * 0.08f;
		rm.yaw += remainderf(0.0f - rm.yaw, 2.0f * PI_F) * 0.10f;
		rm.pitch += (0.0f - rm.pitch) * 0.10f;
	}
	if (exit_t > 24)
		rm.z += (RZ + 0.5f - rm.z) * 0.05f;
	return exit_t >= EXIT_FRAMES;
}

static void draw_annex(void)
{
	draw_exit_outside();
	annex_floor();
	annex_ceiling();
	draw_annex_north();
	draw_wall((V3){ AX0, 0, -RZ }, (V3){ 1, 0, 0 }, AX_LEN);
	draw_wall_gdoor();
	draw_wall_door();
	draw_doorway(-1.0f);
	draw_gdoorway_a();
	draw_exit_door();
	annex_decor();
	dq_begin();
	draw_annex_furniture();
	dq_flush();
}

// Onde o jogador pode estar: quarto, anexo, ou a passagem da porta (só pelo vão).
static bool walkable(float x, float z)
{
	const float m = WALL_MARGIN;
	if (x < AX0 - m && x >= GX0 + m)
		return z >= -GRZ + m && z <= GRZ - m;
	if (z < -RZ + m || z > RZ - m)
		return false;
	if (x >= -RX + m && x <= RX - m)
		return true;
	if (x >= AX0 + m && x <= -RX - m)
		return true;
	if (x >= GX0 + m && x <= AX0 - m)
		return z >= -GRZ + m && z <= GRZ - m;
	if (x > AX0 - m && x < AX0 + m && z > GD_ZA + 0.25f && z < GD_ZB - 0.25f)
		return garage_open(); // v46: só a partir do nível 7
	return x > -RX - m && x < -RX + m && z > DOOR_ZA + 0.25f && z < DOOR_ZB - 0.25f;
}

#endif
