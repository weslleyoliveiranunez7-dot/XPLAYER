// v49: MUNDO ABERTO. Incluído só por room.c, depois de garage.h (usa car_*, cpart, shop_*, box, quad, qx, qz, player_look, ease).
// Saindo pela porta do anexo o jogador anda a pé pela vizinhança (colisão com casas, árvores e postes) e bate nas casas das pessoas:
//  - CARRO: vende peças do carro da garagem (A compra; a peça vai direto para a caixa da garagem) e compra peças paradas na caixa.
//  - CONSERTO: vende peças dos aparelhos da oficina (tela, bateria, chip...) para o aparelho que precisa delas.
//  - COMPRA: só compra (paga melhor) as peças do carro que estão na caixa.
// O carro também dirige por aqui (garage_drive usa world_car_blocked e os limites WORLD_*).
#ifndef ROOM_WORLD_H
#define ROOM_WORLD_H

#define WLAKE_X0 (-131.0f) // v62: lago entre a rua 3 e a rua 4
#define WLAKE_X1 (-97.0f)
#define WLAKE_Z0 (-34.0f)
#define WLAKE_Z1 34.0f
#define WFOREST_N 160 // floresta x -198..-152
#define WH_N 15 // v60: +3 barracas da Feira do Rolo (saves antigos com 12 continuam valendo)
#define W_RPARTS 8 // peças de conserto da oficina (mesma ordem de part_name em shop.c)
#define WB(p) (1u << (p))

enum { K_CARRO, K_CONSERTO, K_COMPRA, K_FEIRA, K_DECO }; // K_DECO: casas só decorativas dos bairros novos
typedef struct {
	const char *name, *job, *hi;
	float x0, x1, zc; // casa: x0..x1 e zc +- 3 m
	int face, kind, pct, spct; // face da porta (+1 leste, -1 oeste); preço de venda e de compra em %
	unsigned stock;
	uint32_t wall, roof;
} WHouse;

static const WHouse whouse[WH_N] = {
	{ "Seu Zé", "Mecânico", "Motor e câmbio, só coisa boa, freguês.", -31.5f, -27.0f, -46.0f, 1, K_CARRO, 85, 50,
		WB(P_MOTOR) | WB(P_CAMBIO) | WB(P_RADIADOR) | WB(P_ESCAPE), 0xFFB89A78, 0xFF8A3A2A },
	{ "Dona Lúcia", "Desmanche", "Rodas, portas e capô, tudo usado e barato.", -31.5f, -27.0f, -28.0f, 1, K_CARRO, 70, 45,
		WB(P_RDE) | WB(P_RDD) | WB(P_RTE) | WB(P_RTD) | WB(P_CAPO) | WB(P_PE) | WB(P_PD), 0xFFC4B0A0, 0xFF5A6A8A },
	{ "Betão", "Eletricista", "Bateria, farol e rádio. Se brilha, é comigo.", -31.5f, -27.0f, -10.0f, 1, K_CARRO, 90, 50,
		WB(P_BATERIA) | WB(P_FAROIS) | WB(P_RADIO) | WB(P_VOLANTE), 0xFF8FA8B8, 0xFF4A4A52 },
	{ "Marcos", "Assistência técnica", "Tela, bateria, chip e HD para celular e console.", -31.5f, -27.0f, 18.0f, 1, K_CONSERTO, 80, 0,
		WB(0) | WB(1) | WB(2) | WB(3), 0xFFA8C0A0, 0xFF3A5A7A },
	{ "Rita", "Eletrônicos", "Cooler, fonte, botões e conector.", -31.5f, -27.0f, 38.0f, 1, K_CONSERTO, 80, 0,
		WB(4) | WB(5) | WB(6) | WB(7), 0xFFD0A8B8, 0xFF6A3A5A },
	{ "Seu Nelson", "Compra-se peças", "Trouxe peça do carro? Pago na hora.", -37.0f, -33.0f, -38.0f, -1, K_COMPRA, 0, 65,
		0, 0xFFC8B878, 0xFF7A5A2A },
	{ "Joaquim", "Sucateiro", "Tanque, bancos e vidro. Pechincha eu não faço.", -37.0f, -33.0f, -16.0f, -1, K_CARRO, 60, 40,
		WB(P_TANQUE) | WB(P_BANCOS) | WB(P_VIDRO), 0xFF9A9A8A, 0xFF4A5A4A },
	{ "Carla", "Revendedora", "Pago melhor que todo mundo nas peças do carro.", -37.0f, -33.0f, 28.0f, -1, K_COMPRA, 0, 75,
		0, 0xFFE0C8A0, 0xFFA04A3A },
	{ "Tonho", "Peças novas", "Tenho de tudo, na caixa e com nota. É mais caro.", -50.0f, -45.5f, -52.0f, 1, K_CARRO, 120, 55,
		CAR_ALL, 0xFFA0B8D8, 0xFF2A3A6A },
	{ "Nina", "Peças de conserto", "Qualquer peça para qualquer aparelho.", -50.0f, -45.5f, -26.0f, 1, K_CONSERTO, 110, 0,
		0xFFu, 0xFFB8D8B8, 0xFF3A6A4A },
	{ "Seu Raul", "Ferro-velho", "Compro qualquer peça de carro. Preço de ferro-velho.", -50.0f, -45.5f, 6.0f, 1, K_COMPRA, 0, 55,
		0, 0xFF8A8478, 0xFF5A4A3A },
	{ "Zeca do Rolo", "Feira do Rolo", "Peça usada, sem garantia, freguês! Sábado e domingo.", -50.0f, -45.5f, 39.0f, 1, K_FEIRA, 45, 0,
		WB(0) | WB(1) | WB(2) | WB(3), 0xFFB0A088, 0xFF6A4A2A },
	{ "Neide do Rolo", "Feira do Rolo", "Cooler, fonte e botão usados. Tá barato!", -50.0f, -45.5f, 47.0f, 1, K_FEIRA, 45, 0,
		WB(4) | WB(5) | WB(6) | WB(7), 0xFFB0A088, 0xFF6A4A2A },
	{ "Tião Tudo Usado", "Feira do Rolo", "De tudo um pouco, mas não garanto nada.", -50.0f, -45.5f, 55.0f, 1, K_FEIRA, 45, 0,
		0xFFu, 0xFFB0A088, 0xFF6A4A2A },
	{ "Vera", "Borracharia", "Rodas e tanque. Pode vir quando quiser.", -50.0f, -45.5f, 30.0f, 1, K_CARRO, 75, 45,
		WB(P_RDE) | WB(P_RDD) | WB(P_RTE) | WB(P_RTD) | WB(P_TANQUE), 0xFFC8A890, 0xFF2A5A5A },
};

#define HOME_X (-13.4f) // marcador "Sua casa" no gramado perto da entrada de carros
#define HOME_Z (-5.6f)

// v59: POÇO DE MODELOS DA RUA (bancos, lixeiras, hidrantes, arbustos, banca de jornal, bicicletários) + PEDESTRES.
// Tabela fixa: cada prop é desenhado por prop_draw e bloqueia como um círculo (prop_solid, usado por world_solid).
enum { PR_BANCO, PR_LIXEIRA, PR_HIDRANTE, PR_ARBUSTO, PR_BANCA, PR_BICI, PR_FONTE, PR_ARVORE, PR_N };
typedef struct { uint8_t kind; float x, z; } WProp;
static const WProp wprop[] = {
	{ PR_BANCO, -14.5f, -40.0f }, { PR_BANCO, -14.5f, 14.0f }, { PR_BANCO, -14.5f, 44.0f }, { PR_BANCO, -23.9f, -20.0f }, { PR_BANCO, -23.9f, 36.0f },
	{ PR_LIXEIRA, -15.3f, -30.0f }, { PR_LIXEIRA, -15.3f, 11.0f }, { PR_LIXEIRA, -15.3f, 27.0f }, { PR_LIXEIRA, -23.0f, -8.0f }, { PR_LIXEIRA, -23.0f, 44.0f },
	{ PR_HIDRANTE, -15.3f, -18.0f }, { PR_HIDRANTE, -15.3f, 32.0f }, { PR_HIDRANTE, -23.0f, 12.0f }, { PR_HIDRANTE, -37.9f, 0.0f }, { PR_HIDRANTE, -42.4f, -8.0f },
	{ PR_ARBUSTO, -14.4f, -24.0f }, { PR_ARBUSTO, -14.4f, -8.0f }, { PR_ARBUSTO, -14.4f, 29.0f }, { PR_ARBUSTO, -14.4f, 50.0f }, { PR_ARBUSTO, -24.0f, -36.0f },
	{ PR_ARBUSTO, -24.0f, 0.0f }, { PR_ARBUSTO, -24.0f, 20.0f }, { PR_ARBUSTO, -24.0f, 52.0f },
	{ PR_BANCA, -23.9f, 2.0f }, { PR_BANCA, -37.9f, 12.0f }, { PR_BANCA, -42.4f, 42.0f },
	{ PR_BICI, -37.9f, -30.0f }, { PR_BICI, -42.4f, 20.0f }, { PR_BICI, -23.9f, -46.0f },
	{ PR_BANCO, -37.9f, 40.0f }, { PR_LIXEIRA, -37.9f, -6.0f }, { PR_LIXEIRA, -42.4f, -40.0f }, { PR_ARBUSTO, -42.4f, 8.0f }, { PR_ARBUSTO, -37.9f, 56.0f },
	// v61: praça com fonte (x -72..-56, z -30..30) e calçadas dos bairros novos
	{ PR_FONTE, -62.0f, 0.0f }, { PR_BANCO, -59.2f, 0.0f }, { PR_BANCO, -64.8f, 0.0f }, { PR_BANCO, -59.5f, 5.0f }, { PR_BANCO, -64.5f, -5.0f },
	{ PR_ARVORE, -68.0f, -10.0f }, { PR_ARVORE, -68.0f, 10.0f }, { PR_ARVORE, -57.0f, -12.0f }, { PR_ARVORE, -57.0f, 12.0f }, { PR_ARVORE, -62.0f, -18.0f },
	{ PR_ARVORE, -62.0f, 18.0f }, { PR_ARVORE, -68.0f, -24.0f }, { PR_ARVORE, -57.0f, 24.0f }, { PR_ARBUSTO, -60.0f, -9.0f }, { PR_ARBUSTO, -64.0f, 9.0f },
	{ PR_BANCA, -70.0f, 0.0f },
	{ PR_BANCO, -75.6f, -50.0f }, { PR_BANCO, -75.6f, 50.0f }, { PR_LIXEIRA, -80.4f, -40.0f }, { PR_LIXEIRA, -80.4f, 40.0f }, { PR_HIDRANTE, -75.6f, -70.0f },
	{ PR_HIDRANTE, -80.4f, 70.0f }, { PR_ARBUSTO, -75.0f, -90.0f }, { PR_ARBUSTO, -80.8f, 90.0f }, { PR_BICI, -75.6f, 20.0f }, { PR_BICI, -80.4f, -20.0f },
	{ PR_BANCO, -15.3f, -90.0f }, { PR_BANCO, -15.3f, 90.0f }, { PR_LIXEIRA, -15.3f, -80.0f }, { PR_LIXEIRA, -15.3f, 80.0f }, { PR_HIDRANTE, -15.3f, -96.0f },
	{ PR_HIDRANTE, -15.3f, 96.0f }, { PR_BANCO, -23.0f, -75.0f }, { PR_BANCO, -23.0f, 85.0f }, { PR_LIXEIRA, -23.0f, -100.0f }, { PR_LIXEIRA, -23.0f, 105.0f },
	{ PR_BANCA, -23.0f, -90.0f }, { PR_BANCA, -23.0f, 95.0f },
};
#define WPROP_N ((int)(sizeof wprop / sizeof wprop[0]))
static float prop_r(int k) { static const float r[PR_N] = { 0.7f, 0.25f, 0.2f, 0.5f, 0.7f, 0.5f, 1.7f, 0.45f }; return r[k]; }

static bool prop_solid(float x, float z, float r)
{
	for (int i = 0; i < WPROP_N; i++) {
		const float dx = x - wprop[i].x, dz = z - wprop[i].z, rr = prop_r(wprop[i].kind) + r;
		if (dx * dx + dz * dz < rr * rr)
			return true;
	}
	return false;
}

// v61: BAIRROS NOVOS. Casas só decorativas (sem loja): fileiras além de z +-64 nas ruas antigas e a rua 3 (x -80..-76) com praça no meio.
#define WDECO_N 248 // v62: 96 (ruas 1/2) + 76 (rua 3) + 76 (rua 4)
static void forest_pos(int i, float *x, float *z)
{
	*x = -198.0f + 46.0f * hash01((uint32_t)(i * 17 + 5));
	*z = -196.0f + 392.0f * hash01((uint32_t)(i * 29 + 11));
}
static void wdeco_get(int i, WHouse *h)
{
	static const uint32_t wall[6] = { 0xFFB89A78, 0xFFC4B0A0, 0xFF8FA8B8, 0xFFA8C0A0, 0xFFD0A8B8, 0xFFC8B878 };
	static const uint32_t roof[6] = { 0xFF8A3A2A, 0xFF5A6A8A, 0xFF4A4A52, 0xFF3A5A7A, 0xFF6A3A5A, 0xFF7A5A2A };
	float x0, x1, zc;
	int face;
	if (i < 96) { // fileiras de z 67 a 187 (norte e sul), 3 colunas
		const int col = i / 32, side = (i / 16) & 1, k = i % 16;
		x0 = col == 0 ? -31.5f : col == 1 ? -37.0f : -50.0f, x1 = col == 0 ? -27.0f : col == 1 ? -33.0f : -45.5f, face = col == 1 ? -1 : 1;
		zc = (side ? -1.0f : 1.0f) * (67.0f + 8.0f * (float)k);
	} else { // ruas 3 e 4: z de 36 a 188, deixando praça/lago livres
		const int j = (i - 96) % 76, rua = (i - 96) / 76, col = j / 38, side = (j / 19) & 1, k = j % 19;
		const float bx = rua ? -150.0f : -90.0f;
		x0 = col == 0 ? bx : bx + 18.0f, x1 = x0 + 4.5f, face = col == 0 ? 1 : -1;
		zc = (side ? -1.0f : 1.0f) * (36.0f + 8.0f * (float)k);
	}
	const int v = (i * 7 + 3) % 6;
	*h = (WHouse){ "", "", "", x0, x1, zc, face, K_DECO, 0, 0, 0, wall[v], roof[(v + i) % 6] };
}
static bool wdeco_solid(float x, float z, float r)
{
	for (int i = 0; i < WDECO_N; i++) {
		WHouse h;
		wdeco_get(i, &h);
		if (x > h.x0 - r && x < h.x1 + r && z > h.zc - 3.0f - r && z < h.zc + 3.0f + r)
			return true;
	}
	return false;
}

static void prop_draw(const WProp *p)
{
	const float x = p->x, z = p->z;
	switch (p->kind) {
	case PR_BANCO:
		box(x - 0.3f, 0.4f, z - 0.8f, x + 0.3f, 0.46f, z + 0.8f, 0xFF8A6A3A, 1); // assento
		box(x - 0.34f, 0.46f, z - 0.8f, x - 0.28f, 0.9f, z + 0.8f, 0xFF7A5A2E, 1); // encosto
		box(x - 0.28f, 0.0f, z - 0.75f, x - 0.2f, 0.4f, z - 0.67f, 0xFF30323A, 1); // pés
		box(x - 0.28f, 0.0f, z + 0.67f, x - 0.2f, 0.4f, z + 0.75f, 0xFF30323A, 1);
		box(x + 0.2f, 0.0f, z - 0.75f, x + 0.28f, 0.4f, z - 0.67f, 0xFF30323A, 1);
		box(x + 0.2f, 0.0f, z + 0.67f, x + 0.28f, 0.4f, z + 0.75f, 0xFF30323A, 1);
		break;
	case PR_LIXEIRA:
		box(x - 0.2f, 0.0f, z - 0.2f, x + 0.2f, 0.75f, z + 0.2f, 0xFF3A6A4A, 1);
		box(x - 0.23f, 0.75f, z - 0.23f, x + 0.23f, 0.82f, z + 0.23f, 0xFF20262A, 1);
		box(x - 0.205f, 0.45f, z - 0.205f, x + 0.205f, 0.5f, z + 0.205f, 0xFFE8E8E0, 1); // faixa reciclagem
		break;
	case PR_HIDRANTE:
		box(x - 0.13f, 0.0f, z - 0.13f, x + 0.13f, 0.6f, z + 0.13f, 0xFFD03A2E, 1);
		box(x - 0.16f, 0.6f, z - 0.16f, x + 0.16f, 0.68f, z + 0.16f, 0xFFA82A22, 1);
		box(x - 0.08f, 0.68f, z - 0.08f, x + 0.08f, 0.76f, z + 0.08f, 0xFFD03A2E, 1);
		box(x - 0.2f, 0.3f, z - 0.05f, x + 0.2f, 0.38f, z + 0.05f, 0xFFD8C040, 1); // bocais
		break;
	case PR_ARBUSTO:
		box(x - 0.5f, 0.0f, z - 0.5f, x + 0.5f, 0.55f, z + 0.5f, 0xFF2F7A34, 1);
		box(x - 0.38f, 0.55f, z - 0.38f, x + 0.38f, 0.8f, z + 0.38f, 0xFF3C8A40, 1);
		box(x - 0.2f, 0.8f, z - 0.2f, x + 0.2f, 0.92f, z + 0.2f, 0xFF4C9A4A, 1);
		break;
	case PR_BANCA: // banca de jornal com toldo
		box(x - 0.6f, 0.0f, z - 0.6f, x + 0.6f, 1.9f, z + 0.6f, 0xFFD8A030, 1);
		box(x - 0.7f, 1.9f, z - 0.7f, x + 0.7f, 2.05f, z + 0.7f, 0xFFD03A2E, 1);
		qx(z - 0.45f, z + 0.45f, 0.9f, 1.6f, x + 0.605f, 1, 0xFF3A2A1A, 1.0f);
		qx(z - 0.45f, z + 0.45f, 0.9f, 1.6f, x - 0.605f, -1, 0xFF3A2A1A, 1.0f);
		qz(x - 0.5f, x + 0.5f, 1.2f, 1.5f, z + 0.605f, 1, 0xFFE8E0C8, 1.0f);
		qz(x - 0.5f, x + 0.5f, 1.2f, 1.5f, z - 0.605f, -1, 0xFFE8E0C8, 1.0f);
		break;
	case PR_FONTE: // v61: fonte da praça
		tube_y(x, z, 1.6f, 1.6f, 0.0f, 0.5f, 0xFF9A9A9A, 16, 1.0f);
		disc((V3){ x, 0.46f, z }, (V3){ 1.4f, 0, 0 }, (V3){ 0, 0, 1.4f }, 0xFF3A9AE0, -1.0f);
		tube_y(x, z, 0.2f, 0.15f, 0.5f, 1.4f, 0xFF8A8A8A, 10, 1.0f);
		tube_y(x, z, 0.6f, 0.5f, 1.4f, 1.6f, 0xFF9A9A9A, 12, 1.0f);
		disc((V3){ x, 1.58f, z }, (V3){ 0.5f, 0, 0 }, (V3){ 0, 0, 0.5f }, 0xFF5AB0F0, -1.0f);
		break;
	case PR_ARVORE:
		tube_y(x, z, 0.14f, 0.1f, 0.0f, 1.8f, 0xFF5A4030, 6, 1.0f);
		tube_y(x, z, 1.25f, 0.1f, 1.5f, 4.2f, ((int)(x + z) & 1) ? 0xFF3C7A3A : 0xFF4C8A32, 8, 1.0f);
		break;
	default: // bicicletário: duas argolas e uma bicicleta
		box(x - 0.04f, 0.0f, z - 0.5f, x + 0.04f, 0.75f, z - 0.42f, 0xFF8A8E96, 1);
		box(x - 0.04f, 0.0f, z + 0.42f, x + 0.04f, 0.75f, z + 0.5f, 0xFF8A8E96, 1);
		box(x - 0.04f, 0.7f, z - 0.5f, x + 0.04f, 0.78f, z + 0.5f, 0xFF8A8E96, 1);
		box(x - 0.03f, 0.0f, z - 0.3f, x + 0.03f, 0.55f, z - 0.2f, 0xFF15161A, 1); // roda traseira
		box(x - 0.03f, 0.0f, z + 0.2f, x + 0.03f, 0.55f, z + 0.3f, 0xFF15161A, 1);
		box(x - 0.025f, 0.5f, z - 0.25f, x + 0.025f, 0.56f, z + 0.25f, 0xFFD03A2E, 1); // quadro
		break;
	}
}

// pedestres: andam nas calçadas das duas ruas (só visual: sem colisão e sem salvar nada)
#define WPED_N 12
static void ped_pos(int i, float *px, float *pz)
{
	static const float lane[6] = { -15.3f, -23.0f, -37.9f, -42.4f, -75.6f, -80.4f };
	const float v = 0.016f + 0.004f * (float)(i % 3), span = 400.0f, ph = fmodf((float)(i * 37) + (float)rm.frame * v, span);
	*pz = (i & 1) ? 200.0f - ph : -200.0f + ph, *px = lane[i % 6] + 0.12f * (float)((i >> 2) & 1 ? 1 : -1);
}
static void ped_draw(int i)
{
	static const float lane[6] = { -15.3f, -23.0f, -37.9f, -42.4f, -75.6f, -80.4f };
	static const uint32_t shirt[6] = { 0xFFD03A3A, 0xFF3A70D0, 0xFF3AA050, 0xFFE0B030, 0xFF8A55B8, 0xFFE0E0E0 };
	static const uint32_t skin[4] = { 0xFFE0B090, 0xFFC08860, 0xFF8A5A3A, 0xFFF0C8A8 };
	const float v = 0.016f + 0.004f * (float)(i % 3), span = 400.0f, ph = fmodf((float)(i * 37) + (float)rm.frame * v, span);
	const bool back = (i & 1) != 0;
	const float z = back ? 200.0f - ph : -200.0f + ph, x = lane[i % 6] + 0.12f * (float)((i >> 2) & 1 ? 1 : -1);
	const float dx = x - rm.ex, dz = z - rm.ez;
	if (dx * dx + dz * dz > 40.0f * 40.0f)
		return;
	const float sw = 0.12f * sinf((float)rm.frame * 0.2f + (float)i); // balanço das pernas
	box(x - 0.1f, 0.0f, z - 0.09f + sw, x + 0.1f, 0.8f, z - 0.01f + sw, 0xFF2A3A5A, 1);
	box(x - 0.1f, 0.0f, z + 0.01f - sw, x + 0.1f, 0.8f, z + 0.09f - sw, 0xFF2A3A5A, 1);
	box(x - 0.14f, 0.8f, z - 0.22f, x + 0.14f, 1.4f, z + 0.22f, shirt[i % 6], 1);
	box(x - 0.08f, 1.45f, z - 0.1f, x + 0.08f, 1.68f, z + 0.1f, skin[i & 3], 1);
	box(x - 0.09f, 1.65f, z - 0.11f, x + 0.09f, 1.73f, z + 0.11f, 0xFF2A1C10, 1);
}

static int w_ui, w_sel, w_tab, w_cur, w_aim = -1, w_msg_t; // w_ui: 0 livre, 1 casa, 2 pausa, 3 fala, 4 terreno/barraquinha (loja.h)
static bool w_home, w_loaded;
static int w_gate, w_door; // v62: mirando o portão / a porta da nossa casa
static int world_in = -1, w_line, w_ia, w_visit[WH_N]; // world_in: casa onde o jogador está (-1 fora); w_ia: o que ele mira lá dentro
static unsigned pend_car[WH_N], pend_rep[WH_N]; // encomendas pagas esperando na mesa de cada casa (bits de cpart / peças de conserto)
#define WORLD_PATH "game:/xplayer_mundo.dat"
#define NPC_U 2.6f // posições dentro da casa: u = distância da parede da porta, w = deslocamento em z
#define NPC_W 1.0f
#define TAB_U0 3.0f
#define TAB_U1 3.7f
#define TAB_W0 (-2.4f)
#define TAB_W1 (-1.2f)
static char w_msg[96];

static void world_say(const char *t)
{
	snprintf(w_msg, sizeof w_msg, "%s", t);
	w_msg_t = 200;
}

static uint32_t world_kind_color(int k) { return k == K_DECO ? 0xFF8A6A4A : k == K_FEIRA ? 0xFFFF8A30 : k == K_CARRO ? 0xFF3FD050 : (k == K_CONSERTO ? 0xFF40A0FF : 0xFFFFD040); }

// ---- colisão (casas, árvores e postes de draw_outdoors, marcador da casa) ----
static bool world_solid(float x, float z, float r)
{
	for (int i = 0; i < WH_N; i++) {
		const WHouse *h = &whouse[i];
		if (x > h->x0 - r && x < h->x1 + r && z > h->zc - 3.0f - r && z < h->zc + 3.0f + r)
			return true;
	}
	if (wdeco_solid(x, z, r))
		return true;
	if (x > WLAKE_X0 - r && x < WLAKE_X1 + r && z > WLAKE_Z0 - r && z < WLAKE_Z1 + r)
		return true; // lago
	if (x < -150.0f && x > -200.0f)
		for (int i = 0; i < WFOREST_N; i++) {
			float fx, fz;
			forest_pos(i, &fx, &fz);
			if ((x - fx) * (x - fx) + (z - fz) * (z - fz) < (0.5f + r) * (0.5f + r))
				return true;
		}
	for (int i = W_TREE0; i < W_TREE1; i++) { // mesma fórmula das árvores em draw_outdoors (v61: mais árvores)
		const float tz = -62.0f + 9.0f * (float)i + 3.0f * hash01((uint32_t)(i * 13 + 2)), tx = (i & 1) ? -14.2f : -24.6f;
		if (tx > -15.0f && fabsf(tz) < 3.0f)
			continue; // não fecha a entrada de carros
		const float dx = x - tx, dz = z - tz;
		if (dx * dx + dz * dz < (0.3f + r) * (0.3f + r))
			return true;
	}
	for (int i = -9; i < 17; i++) {
		const float dx = x + 15.3f, dz = z - (-56.0f + 16.0f * (float)i);
		if (dx * dx + dz * dz < (0.12f + r) * (0.12f + r))
			return true;
	}
	const float mx = x - HOME_X, mz = z - HOME_Z;
	return mx * mx + mz * mz < (0.3f + r) * (0.3f + r) || loja_solid(x, z, r) || prop_solid(x, z, r);
}

static void world_save(void)
{
	FILE *const f = fopen(WORLD_PATH, "w");
	if (!f)
		return;
	fprintf(f, "MUNDO1");
	for (int i = 0; i < WH_N; i++)
		fprintf(f, " %u %u", pend_car[i], pend_rep[i]);
	fclose(f);
}

static void world_load(void)
{
	w_loaded = true;
	FILE *const f = fopen(WORLD_PATH, "r");
	if (!f)
		return;
	char tag[16];
	if (fscanf(f, "%15s", tag) == 1 && strcmp(tag, "MUNDO1") == 0)
		for (int i = 0; i < WH_N; i++)
			if (fscanf(f, "%u %u", &pend_car[i], &pend_rep[i]) != 2)
				pend_car[i] = pend_rep[i] = 0;
	fclose(f);
}

static unsigned world_pending_car(void)
{
	unsigned m = 0;
	for (int i = 0; i < WH_N; i++)
		m |= pend_car[i];
	return m;
}

static float wxu(const WHouse *h, float u) { return (h->face > 0 ? h->x1 : h->x0) - (float)h->face * u; }

static bool world_inside_bad(float x, float z)
{
	const WHouse *h = &whouse[world_in];
	const float u = ((h->face > 0 ? h->x1 : h->x0) - x) * (float)h->face, w = z - h->zc, wd = h->x1 - h->x0, r = PLAYER_R;
	if (u < 0.35f || u > wd - 0.35f || w < -2.65f || w > 2.65f)
		return true;
	if ((u - NPC_U) * (u - NPC_U) + (w - NPC_W) * (w - NPC_W) < (0.3f + r) * (0.3f + r))
		return true;
	return u > TAB_U0 - r && u < TAB_U1 + r && w > TAB_W0 - r && w < TAB_W1 + r;
}

static bool world_car_blocked(float x, float z) { return x < -15.0f && world_solid(x, z, 1.2f); }

static bool world_bad(float x, float z)
{
	if (world_in >= 0)
		return world_inside_bad(x, z);
	if (car_px < GX0 - 1.0f && !car_drive) { // v56: carro parado na rua também bloqueia
		const float cx = x - car_px, cz = z - car_pz;
		if (cx * cx + cz * cz < 1.4f * 1.4f)
			return true;
	}
	return x < WORLD_XMIN + 0.5f || x > WORLD_XMAX || fabsf(z) > WORLD_ZMAX || world_solid(x, z, PLAYER_R);
}

// ---- desenho (chamado por draw_outdoors, antes das árvores e dos postes) ----
static void world_front(const WHouse *h);
static void world_stall(const WHouse *h);
static void world_house(const WHouse *h)
{
	if (h->kind == K_FEIRA) {
		world_stall(h);
		return;
	}
	const float z0 = h->zc - 3.0f, z1 = h->zc + 3.0f, xm = (h->x0 + h->x1) * 0.5f, wh = 2.8f, rh = 4.5f;
	const float xl = h->x0 - 0.35f, xr = h->x1 + 0.35f, zn = z0 - 0.35f, zf = z1 + 0.35f;
	box(h->x0, 0.0f, z0, h->x1, wh, z1, h->wall, 2);
	if (rm.ez < z0) {
		const V3 g[3] = { { h->x0, wh, z0 }, { h->x1, wh, z0 }, { xm, rh, z0 } };
		poly(g, 3, shade(h->wall, 0.9f), 1.0f);
	}
	if (rm.ez > z1) {
		const V3 g[3] = { { h->x1, wh, z1 }, { h->x0, wh, z1 }, { xm, rh, z1 } };
		poly(g, 3, shade(h->wall, 0.8f), 1.0f);
	}
	const uint32_t rw = shade(h->roof, 0.8f);
	if (rm.ex > xm) {
		quad((V3){ xl, wh, zn }, (V3){ xm, rh, zn }, (V3){ xm, rh, zf }, (V3){ xl, wh, zf }, rw, 1.0f);
		quad((V3){ xm, rh, zn }, (V3){ xr, wh, zn }, (V3){ xr, wh, zf }, (V3){ xm, rh, zf }, h->roof, 1.0f);
	} else {
		quad((V3){ xm, rh, zn }, (V3){ xr, wh, zn }, (V3){ xr, wh, zf }, (V3){ xm, rh, zf }, h->roof, 1.0f);
		quad((V3){ xl, wh, zn }, (V3){ xm, rh, zn }, (V3){ xm, rh, zf }, (V3){ xl, wh, zf }, rw, 1.0f);
	}
	const int f = h->face;
	const float dx = f > 0 ? h->x1 : h->x0;
	const uint32_t kc = world_kind_color(h->kind);
	qx(h->zc - 0.62f, h->zc + 0.62f, 0.0f, 2.2f, dx + (float)f * 0.008f, f, 0xFF2A1C10, 1.0f); // batente
	qx(h->zc - 0.5f, h->zc + 0.5f, 0.0f, 2.1f, dx + (float)f * 0.016f, f, kc, 1.0f); // porta na cor do tipo de loja
	qx(h->zc - 0.9f, h->zc + 0.9f, 2.3f, 2.65f, dx + (float)f * 0.016f, f, kc, 1.0f); // placa
	const uint32_t gl = night ? 0xFFFFD878 : 0xFF86AEDA;
	const float gt = night ? -1.0f : 1.0f;
	for (int k = -1; k <= 1; k += 2)
		qx(h->zc + (float)k * 1.3f - 0.5f, h->zc + (float)k * 1.3f + 0.5f, 1.1f, 2.0f, dx + (float)f * 0.012f, f, gl, gt);
	qz(xm - 0.6f, xm + 0.6f, 1.1f, 2.0f, z0 - 0.012f, -1, gl, gt);
	qz(xm - 0.6f, xm + 0.6f, 1.1f, 2.0f, z1 + 0.012f, 1, gl, gt);
	if (h->kind != K_DECO)
		box(xm - 0.08f, rh, h->zc - 0.08f, xm + 0.08f, rh + 9.0f, h->zc + 0.08f, kc, 1); // farol: dá para ver a casa de longe
	box(xm - 0.35f, 3.2f, h->zc + 1.6f, xm + 0.35f, rh + 0.9f, h->zc + 2.3f, shade(h->wall, 0.7f), 1); // chaminé
	box(xm - 0.42f, rh + 0.9f, h->zc + 1.53f, xm + 0.42f, rh + 1.0f, h->zc + 2.37f, 0xFF3A3A40, 1);
	box(h->x0 - 0.05f, 0.0f, z0 - 0.05f, h->x0 + 0.1f, wh, z0 + 0.1f, shade(h->wall, 1.2f), 1); // cantoneiras claras
	box(h->x1 - 0.1f, 0.0f, z0 - 0.05f, h->x1 + 0.05f, wh, z0 + 0.1f, shade(h->wall, 1.2f), 1);
	box(h->x0 - 0.05f, 0.0f, z1 - 0.1f, h->x0 + 0.1f, wh, z1 + 0.05f, shade(h->wall, 1.2f), 1);
	box(h->x1 - 0.1f, 0.0f, z1 - 0.1f, h->x1 + 0.05f, wh, z1 + 0.05f, shade(h->wall, 1.2f), 1);
	box(h->x0 - 0.02f, 0.0f, z0 - 0.02f, h->x1 + 0.02f, 0.3f, z1 + 0.02f, shade(h->wall, 0.6f), 1); // rodapé de pedra
	world_front(h); // v57: frente da casa
}

static void world_draw_extra(void)
{
	const uint32_t asf = night ? 0xFF16171B : 0xFF3A3D44, sid = night ? 0xFF4A4C50 : 0xFFB8B4A8;
	const float H = 210.0f; // v62: mapa 2x maior
	quad((V3){ -38.4f, 0.002f, -H }, (V3){ -42.0f, 0.002f, -H }, (V3){ -42.0f, 0.002f, H }, (V3){ -38.4f, 0.002f, H }, asf, -1.0f); // rua 2
	quad((V3){ -37.6f, 0.004f, -H }, (V3){ -38.4f, 0.004f, -H }, (V3){ -38.4f, 0.004f, H }, (V3){ -37.6f, 0.004f, H }, sid, -1.0f);
	quad((V3){ -42.0f, 0.004f, -H }, (V3){ -42.8f, 0.004f, -H }, (V3){ -42.8f, 0.004f, H }, (V3){ -42.0f, 0.004f, H }, sid, -1.0f);
	for (float z = -206.0f; z < 206.0f; z += 6.0f)
		quad((V3){ -40.15f, 0.005f, z }, (V3){ -40.25f, 0.005f, z }, (V3){ -40.25f, 0.005f, z + 2.6f }, (V3){ -40.15f, 0.005f, z + 2.6f }, 0xFFE8D060, -1.0f);
	{ // v61: rua 3 (x -80..-76) com calçadas e faixa
		const uint32_t a3 = night ? 0xFF16171B : 0xFF3A3D44, s3 = night ? 0xFF4A4C50 : 0xFFB8B4A8;
		quad((V3){ -76.0f, 0.002f, -H }, (V3){ -80.0f, 0.002f, -H }, (V3){ -80.0f, 0.002f, H }, (V3){ -76.0f, 0.002f, H }, a3, -1.0f);
		quad((V3){ -75.2f, 0.004f, -H }, (V3){ -76.0f, 0.004f, -H }, (V3){ -76.0f, 0.004f, H }, (V3){ -75.2f, 0.004f, H }, s3, -1.0f);
		quad((V3){ -80.0f, 0.004f, -H }, (V3){ -80.8f, 0.004f, -H }, (V3){ -80.8f, 0.004f, H }, (V3){ -80.0f, 0.004f, H }, s3, -1.0f);
		for (float z = -206.0f; z < 206.0f; z += 6.0f)
			quad((V3){ -78.05f, 0.005f, z }, (V3){ -78.15f, 0.005f, z }, (V3){ -78.15f, 0.005f, z + 2.6f }, (V3){ -78.05f, 0.005f, z + 2.6f }, 0xFFE8D060, -1.0f);
		quad((V3){ -56.0f, 0.003f, -30.0f }, (V3){ -72.0f, 0.003f, -30.0f }, (V3){ -72.0f, 0.003f, 30.0f }, (V3){ -56.0f, 0.003f, 30.0f }, night ? 0xFF1A2A18 : 0xFF5E8A40, -1.0f); // gramado da praça
	}
	{ // v62: rua 4 (x -140..-136), lago e floresta
		quad((V3){ -136.0f, 0.002f, -H }, (V3){ -140.0f, 0.002f, -H }, (V3){ -140.0f, 0.002f, H }, (V3){ -136.0f, 0.002f, H }, asf, -1.0f);
		quad((V3){ -135.2f, 0.004f, -H }, (V3){ -136.0f, 0.004f, -H }, (V3){ -136.0f, 0.004f, H }, (V3){ -135.2f, 0.004f, H }, sid, -1.0f);
		quad((V3){ -140.0f, 0.004f, -H }, (V3){ -140.8f, 0.004f, -H }, (V3){ -140.8f, 0.004f, H }, (V3){ -140.0f, 0.004f, H }, sid, -1.0f);
		for (float z = -206.0f; z < 206.0f; z += 6.0f)
			quad((V3){ -137.95f, 0.005f, z }, (V3){ -138.05f, 0.005f, z }, (V3){ -138.05f, 0.005f, z + 2.6f }, (V3){ -137.95f, 0.005f, z + 2.6f }, 0xFFE8D060, -1.0f);
		quad((V3){ WLAKE_X0, 0.003f, WLAKE_Z0 }, (V3){ WLAKE_X1, 0.003f, WLAKE_Z0 }, (V3){ WLAKE_X1, 0.003f, WLAKE_Z1 }, (V3){ WLAKE_X0, 0.003f, WLAKE_Z1 }, night ? 0xFF0C2040 : 0xFF3A7ACC, -1.0f);
	}
	house_front_draw(); // v62: a nossa casa por fora (atrás de tudo)
	{ // v62: TUDO numa lista só (casas, lojas, árvores, postes, props, floresta, pedestres), do mais longe ao mais perto (sem z-buffer)
		enum { O_DECO = 0, O_HOUSE = O_DECO + WDECO_N, O_TREE = O_HOUSE + WH_N, O_LAMP = O_TREE + 64, O_PROP = O_LAMP + 32, O_FOREST = O_PROP + WPROP_N,
			O_PED = O_FOREST + WFOREST_N, O_END = O_PED + WPED_N };
		static int ord[O_END];
		static float dd[O_END];
		int n = 0;
		for (int i = 0; i < O_END; i++) {
			float px, pz, lim = 45.0f;
			if (i < O_HOUSE) {
				WHouse dh;
				wdeco_get(i, &dh);
				px = (dh.x0 + dh.x1) * 0.5f, pz = dh.zc, lim = 60.0f;
			} else if (i < O_TREE)
				px = (whouse[i - O_HOUSE].x0 + whouse[i - O_HOUSE].x1) * 0.5f, pz = whouse[i - O_HOUSE].zc, lim = 1e9f;
			else if (i < O_LAMP) {
				if (i - O_TREE >= W_TREE1 - W_TREE0)
					continue;
				tree_pos(W_TREE0 + i - O_TREE, &px, &pz);
			} else if (i < O_PROP) {
				if (i - O_LAMP >= 26)
					continue;
				px = -15.3f, pz = -56.0f + 16.0f * (float)(i - O_LAMP - 9);
			} else if (i < O_FOREST)
				px = wprop[i - O_PROP].x, pz = wprop[i - O_PROP].z;
			else if (i < O_PED)
				forest_pos(i - O_FOREST, &px, &pz);
			else
				ped_pos(i - O_PED, &px, &pz), lim = 40.0f;
			const float dx = px - rm.ex, dz = pz - rm.ez, d = dx * dx + dz * dz;
			if (d > lim * lim)
				continue;
			int j = n++ - 1;
			while (j >= 0 && dd[j] < d)
				ord[j + 1] = ord[j], dd[j + 1] = dd[j], j--;
			ord[j + 1] = i, dd[j + 1] = d;
		}
		for (int k = 0; k < n; k++) {
			const int i = ord[k];
			if (i < O_HOUSE) {
				WHouse dh;
				wdeco_get(i, &dh);
				world_house(&dh);
			} else if (i < O_TREE)
				world_house(&whouse[i - O_HOUSE]);
			else if (i < O_LAMP)
				tree_draw(W_TREE0 + i - O_TREE);
			else if (i < O_PROP)
				lamp_draw(i - O_LAMP - 9);
			else if (i < O_FOREST)
				prop_draw(&wprop[i - O_PROP]);
			else if (i < O_PED) {
				float fx, fz;
				forest_pos(i - O_FOREST, &fx, &fz);
				const WProp fp = { PR_ARVORE, fx, fz };
				prop_draw(&fp);
			} else
				ped_draw(i - O_PED);
		}
	}
	box(HOME_X - 0.15f, 0.0f, HOME_Z - 0.1f, HOME_X + 0.15f, 1.1f, HOME_Z + 0.1f, 0xFF3A80E0, 1); // marcador da sua casa
	box(HOME_X - 0.05f, 1.1f, HOME_Z - 0.05f, HOME_X + 0.05f, 8.0f, HOME_Z + 0.05f, 0xFF40A0FF, 1);
	loja_draw(); // v54: terreno e barraquinha
}

// ---- interior das casas ----
static void wbox(const WHouse *h, float u0, float u1, float w0, float w1, float y0, float y1, uint32_t c)
{
	const float xa = wxu(h, u0), xb = wxu(h, u1);
	box(xa < xb ? xa : xb, y0, h->zc + w0, xa < xb ? xb : xa, y1, h->zc + w1, c, 1);
}

static void world_table(const WHouse *h, int idx)
{
	wbox(h, TAB_U0, TAB_U1, TAB_W0, TAB_W1, 0.0f, 0.76f, 0xFF5A3C20);
	wbox(h, TAB_U0 - 0.04f, TAB_U1 + 0.04f, TAB_W0 - 0.04f, TAB_W1 + 0.04f, 0.76f, 0.82f, 0xFF8A6A3A);
	int n = __builtin_popcount(pend_car[idx]) + __builtin_popcount(pend_rep[idx]);
	n = n > 4 ? 4 : n;
	const float uc = (TAB_U0 + TAB_U1) * 0.5f;
	for (int k = 0; k < n; k++) { // pacotes da encomenda
		const float w = TAB_W0 + 0.22f + 0.27f * (float)k;
		wbox(h, uc - 0.2f, uc + 0.2f, w - 0.11f, w + 0.11f, 0.82f, 1.0f, 0xFFC8A060);
		wbox(h, uc - 0.04f, uc + 0.04f, w - 0.11f, w + 0.11f, 1.0f, 1.01f, 0xFFE8D0A0);
	}
}

static void world_npc(const WHouse *h, int idx)
{
	static const uint32_t skin[4] = { 0xFFE0B090, 0xFFC08860, 0xFF8A5A3A, 0xFFF0C8A8 };
	const float u = NPC_U, w = NPC_W;
	wbox(h, u - 0.12f, u + 0.12f, w - 0.2f, w - 0.02f, 0.0f, 0.85f, 0xFF2A3A5A); // pernas
	wbox(h, u - 0.12f, u + 0.12f, w + 0.02f, w + 0.2f, 0.0f, 0.85f, 0xFF2A3A5A);
	wbox(h, u - 0.17f, u + 0.17f, w - 0.27f, w + 0.27f, 0.85f, 1.45f, h->roof); // tronco
	wbox(h, u - 0.1f, u + 0.1f, w - 0.37f, w - 0.27f, 0.85f, 1.4f, skin[idx & 3]); // braços
	wbox(h, u - 0.1f, u + 0.1f, w + 0.27f, w + 0.37f, 0.85f, 1.4f, skin[idx & 3]);
	wbox(h, u - 0.13f, u + 0.13f, w - 0.14f, w + 0.14f, 1.5f, 1.76f, skin[idx & 3]); // cabeça
	wbox(h, u - 0.14f, u + 0.14f, w - 0.15f, w + 0.15f, 1.72f, 1.82f, 0xFF2A1C10); // cabelo
	wbox(h, u - 0.15f, u - 0.135f, w - 0.08f, w - 0.04f, 1.6f, 1.66f, 0xFF101010); // olhos (olham para a porta)
	wbox(h, u - 0.15f, u - 0.135f, w + 0.04f, w + 0.08f, 1.6f, 1.66f, 0xFF101010);
}

// v57: FRENTE DA CASA (só decoração baixa e rente à parede, para não mudar a colisão): caminho, degrau, tapete, venezianas,
// peitoris, canteiros, número e lampião. u negativo = para fora da casa (ver wbox/wxu).
static void world_front(const WHouse *h)
{
	const int f = h->face;
	const float dx = f > 0 ? h->x1 : h->x0, zc = h->zc;
	const uint32_t kc = world_kind_color(h->kind);
	if ((f > 0 ? rm.ex <= dx : rm.ex >= dx) && world_in < 0)
		return; // a câmera está atrás da frente: nada a mostrar
	const float xa = dx + (float)f * 0.35f, xb = dx + (float)f * 3.2f; // caminho de pedra até a rua
	quad((V3){ xa, 0.006f, zc - 0.7f }, (V3){ xa, 0.006f, zc + 0.7f }, (V3){ xb, 0.006f, zc + 0.7f }, (V3){ xb, 0.006f, zc - 0.7f }, night ? 0xFF3A3A3C : 0xFFA8A49A, -1.0f);
	for (int k = 0; k < 4; k++) { // juntas das lajotas
		const float xj = dx + (float)f * (0.9f + 0.65f * (float)k);
		quad((V3){ xj, 0.008f, zc - 0.7f }, (V3){ xj, 0.008f, zc + 0.7f }, (V3){ xj + (float)f * 0.04f, 0.008f, zc + 0.7f }, (V3){ xj + (float)f * 0.04f, 0.008f, zc - 0.7f }, night ? 0xFF222224 : 0xFF787468, -1.0f);
	}
	wbox(h, -0.35f, 0.0f, -0.85f, 0.85f, 0.0f, 0.12f, night ? 0xFF4A4844 : 0xFFC8C4B8); // degrau da porta
	wbox(h, -0.34f, -0.04f, -0.4f, 0.4f, 0.12f, 0.125f, shade(kc, 0.7f)); // tapete na cor da loja
	for (int k = -1; k <= 1; k += 2) { // venezianas e peitoris das janelas da frente
		const float zw = zc + (float)k * 1.3f;
		qx(zw - 0.72f, zw - 0.52f, 1.1f, 2.0f, dx + (float)f * 0.02f, f, shade(h->roof, 1.1f), 1.0f);
		qx(zw + 0.52f, zw + 0.72f, 1.1f, 2.0f, dx + (float)f * 0.02f, f, shade(h->roof, 1.1f), 1.0f);
		wbox(h, -0.18f, 0.0f, zw - zc - 0.6f, zw - zc + 0.6f, 1.02f, 1.1f, 0xFFD8D4C8);
	}
	for (int k = -1; k <= 1; k += 2) { // canteiros colados na parede (cabem na folga da colisão)
		const float w0 = (float)k * 2.0f, w1 = (float)k * 2.8f;
		wbox(h, -0.3f, 0.0f, w0 < w1 ? w0 : w1, w0 < w1 ? w1 : w0, 0.0f, 0.3f, 0xFF5A3A24);
		wbox(h, -0.28f, -0.02f, (w0 < w1 ? w0 : w1) + 0.05f, (w0 < w1 ? w1 : w0) - 0.05f, 0.3f, 0.5f, 0xFF2F7A34);
		wbox(h, -0.2f, -0.1f, (float)k * 2.2f - 0.05f, (float)k * 2.2f + 0.05f, 0.5f, 0.56f, k > 0 ? 0xFFE04A5A : 0xFFF0D040);
		wbox(h, -0.2f, -0.1f, (float)k * 2.6f - 0.05f, (float)k * 2.6f + 0.05f, 0.5f, 0.56f, k > 0 ? 0xFFF0D040 : 0xFFE04A5A);
	}
	// v58: identidade de cada tipo de loja (tudo rente à parede, sem mudar a colisão)
	if (h->kind == K_CARRO) { // pilha de pneus e galão de óleo
		for (int k = 0; k < 3; k++) {
			wbox(h, -0.28f, -0.02f, 1.75f, 2.35f, 0.2f * (float)k, 0.2f * (float)k + 0.18f, 0xFF18181A);
			wbox(h, -0.29f, -0.1f, 1.95f, 2.15f, 0.2f * (float)k + 0.03f, 0.2f * (float)k + 0.16f, 0xFF7A7E86);
		}
		wbox(h, -0.26f, -0.04f, -2.45f, -2.05f, 0.0f, 0.45f, 0xFFC8C020);
	} else if (h->kind == K_CONSERTO) { // bancada com aparelhos e caixa de peças
		wbox(h, -0.28f, -0.02f, 1.7f, 2.5f, 0.0f, 0.55f, 0xFF6A5236);
		wbox(h, -0.2f, -0.08f, 1.8f, 2.0f, 0.55f, 0.6f, 0xFF20252E);
		wbox(h, -0.2f, -0.12f, 2.1f, 2.3f, 0.55f, 0.62f, 0xFF39A8D8);
		wbox(h, -0.26f, -0.04f, -2.5f, -1.9f, 0.0f, 0.4f, 0xFFB8905A);
	} else if (h->kind == K_COMPRA) { // compra de peças: balança e sacos
		wbox(h, -0.27f, -0.03f, 1.8f, 2.4f, 0.0f, 0.4f, 0xFFC8B090);
		wbox(h, -0.25f, -0.05f, 1.9f, 2.3f, 0.4f, 0.55f, 0xFFA89070);
		wbox(h, -0.26f, -0.04f, -2.4f, -2.0f, 0.0f, 0.7f, 0xFF7A5A2A);
	}
	if (h->kind != K_DECO) { // placa de bandeira (perpendicular à parede, acima da cabeça) com o desenho do tipo
		const float zb = zc + 1.45f;
		wbox(h, -0.9f, 0.0f, zb - zc - 0.03f, zb - zc + 0.03f, 2.78f, 2.84f, 0xFF2A2A2E); // braço
		wbox(h, -0.9f, -0.1f, zb - zc - 0.04f, zb - zc + 0.04f, 2.0f, 2.8f, kc);
		if (h->kind == K_CARRO) {
			wbox(h, -0.9f, -0.5f, zb - zc - 0.05f, zb - zc + 0.05f, 2.15f, 2.25f, 0xFF15161A);
			wbox(h, -0.82f, -0.58f, zb - zc - 0.05f, zb - zc + 0.05f, 2.25f, 2.45f, 0xFFF4F4F4);
		} else if (h->kind == K_CONSERTO) {
			wbox(h, -0.82f, -0.58f, zb - zc - 0.05f, zb - zc + 0.05f, 2.2f, 2.6f, 0xFF20252E);
			wbox(h, -0.8f, -0.6f, zb - zc - 0.05f, zb - zc + 0.05f, 2.28f, 2.52f, 0xFF39A8D8);
		} else {
			wbox(h, -0.85f, -0.55f, zb - zc - 0.05f, zb - zc + 0.05f, 2.2f, 2.6f, 0xFFFFD040);
			wbox(h, -0.8f, -0.6f, zb - zc - 0.05f, zb - zc + 0.05f, 2.3f, 2.5f, 0xFFD8A820);
		}
	}
	qx(zc + 0.55f, zc + 0.69f, 1.55f, 1.62f, dx + (float)f * 0.024f, f, 0xFFE8C040, 1.0f); // maçaneta
	qx(zc - 0.95f, zc - 0.7f, 1.5f, 1.75f, dx + (float)f * 0.02f, f, 0xFFF0F0E8, 1.0f); // plaquinha do número
	wbox(h, -0.1f, 0.0f, -0.08f, 0.08f, 2.68f, 2.78f, 0xFF2A2A2E); // lampião sobre a placa
	qx(zc - 0.12f, zc + 0.12f, 2.68f, 2.78f, dx + (float)f * 0.14f, f, night ? 0xFFFFE890 : 0xFFD8D8C8, night ? -1.0f : 1.0f);
}

// v60: barraca da Feira do Rolo (aberta só no sábado e no domingo: toldo colorido e bandeira verde; fechada: toldo cinza, lona e bandeira vermelha)
static void world_stall(const WHouse *h)
{
	const bool open = shop_feira_open();
	const uint32_t kc = world_kind_color(K_FEIRA), c1 = open ? kc : 0xFF6A6A72, c2 = open ? 0xFFF4F0E4 : 0xFF55555B;
	static const uint32_t good[5] = { 0xFF3AA0E0, 0xFFE04A5A, 0xFF58B040, 0xFFE8B830, 0xFF8A55B8 };
	wbox(h, 4.3f, 4.4f, -2.95f, 2.95f, 0.0f, 2.3f, shade(c1, 0.55f)); // lona do fundo
	wbox(h, 2.0f, 3.0f, -2.5f, -1.4f, 0.0f, 0.8f, 0xFFB8905A); // caixotes atrás do balcão
	wbox(h, 2.1f, 2.9f, 1.3f, 2.4f, 0.0f, 0.6f, 0xFFA88050);
	wbox(h, 0.5f, 1.3f, -2.8f, 2.8f, 0.0f, 0.9f, 0xFF8A6A3A); // balcão
	wbox(h, 0.45f, 1.35f, -2.85f, 2.85f, 0.9f, 0.96f, 0xFFD8BC8C);
	if (open) {
		for (int k = 0; k < 8; k++) { // peças expostas
			const float w = -2.5f + 0.65f * (float)k;
			wbox(h, 0.7f, 1.1f, w, w + 0.4f, 0.96f, 1.08f + 0.06f * (float)(k % 3), good[k % 5]);
		}
	} else {
		wbox(h, 0.55f, 1.3f, -2.7f, 2.7f, 0.96f, 1.1f, 0xFF55555B); // lona cobrindo o balcão
	}
	for (int i = 0; i < 4; i++) { // postes
		const float u = (i & 1) ? 4.35f : 0.05f, w = (i & 2) ? 2.85f : -2.95f;
		wbox(h, u, u + 0.1f, w, w + 0.1f, 0.0f, 2.5f, 0xFF6A4A2A);
	}
	for (int k = 0; k < 6; k++) { // toldo listrado
		const float w0 = -3.0f + (float)k;
		wbox(h, -0.1f, 4.5f, w0, w0 + 1.0f, 2.5f, 2.6f, (k & 1) ? c2 : c1);
	}
	wbox(h, -0.12f, -0.02f, -1.2f, 1.2f, 2.0f, 2.5f, open ? 0xFF2A8A3A : 0xFFC03030); // placa ABERTA / FECHADA
	wbox(h, -0.14f, -0.12f, -0.9f, 0.9f, 2.15f, 2.35f, open ? 0xFFF4F4E8 : 0xFFE8C0C0);
	if (open)
		wbox(h, 4.2f, 4.3f, -0.05f, 0.05f, 2.6f, 8.0f, kc); // mastro: dá para ver a feira de longe
}

static bool world_draw_inside(void)
{
	if (!world_on || world_in < 0)
		return false;
	const WHouse *h = &whouse[world_in];
	const float z0 = h->zc - 3.0f, z1 = h->zc + 3.0f, dx = h->face > 0 ? h->x1 : h->x0, bx = h->face > 0 ? h->x0 : h->x1, wh = 2.8f, zc = h->zc;
	const float f = (float)h->face;
	const uint32_t wl = shade(h->wall, 1.2f), kc = world_kind_color(h->kind), sky = night ? 0xFF10182A : 0xFFBFE0FF;
	quad((V3){ h->x0, 0.001f, z0 }, (V3){ h->x1, 0.001f, z0 }, (V3){ h->x1, 0.001f, z1 }, (V3){ h->x0, 0.001f, z1 }, night ? 0xFF4A3A2A : 0xFF8A6A4A, 1.0f);
	quad((V3){ wxu(h, 1.3f), 0.003f, zc - 1.2f }, (V3){ wxu(h, 3.1f), 0.003f, zc - 1.2f }, (V3){ wxu(h, 3.1f), 0.003f, zc + 1.2f }, (V3){ wxu(h, 1.3f), 0.003f, zc + 1.2f }, 0xFF8A2A2A, 1.0f); // tapete
	quad((V3){ h->x0, wh, z0 }, (V3){ h->x1, wh, z0 }, (V3){ h->x1, wh, z1 }, (V3){ h->x0, wh, z1 }, 0xFFE8E4DC, 0.9f);
	quad((V3){ bx, wh, z0 }, (V3){ bx, wh, z1 }, (V3){ bx, 0, z1 }, (V3){ bx, 0, z0 }, wl, 1.0f); // parede do fundo
	quad((V3){ h->x0, wh, z0 }, (V3){ h->x1, wh, z0 }, (V3){ h->x1, 0, z0 }, (V3){ h->x0, 0, z0 }, shade(wl, 0.92f), 1.0f);
	quad((V3){ h->x0, wh, z1 }, (V3){ h->x1, wh, z1 }, (V3){ h->x1, 0, z1 }, (V3){ h->x0, 0, z1 }, shade(wl, 0.92f), 1.0f);
	quad((V3){ dx, wh, z0 }, (V3){ dx, wh, zc - 0.5f }, (V3){ dx, 0, zc - 0.5f }, (V3){ dx, 0, z0 }, wl, 1.0f); // parede da porta em 3 partes
	quad((V3){ dx, wh, zc + 0.5f }, (V3){ dx, wh, z1 }, (V3){ dx, 0, z1 }, (V3){ dx, 0, zc + 0.5f }, wl, 1.0f);
	quad((V3){ dx, wh, zc - 0.5f }, (V3){ dx, wh, zc + 0.5f }, (V3){ dx, 2.1f, zc + 0.5f }, (V3){ dx, 2.1f, zc - 0.5f }, wl, 1.0f);
	quad((V3){ dx + f * 0.02f, 2.1f, zc - 0.5f }, (V3){ dx + f * 0.02f, 2.1f, zc + 0.5f }, (V3){ dx + f * 0.02f, 0, zc + 0.5f }, (V3){ dx + f * 0.02f, 0, zc - 0.5f }, sky, -1.0f); // rua pela porta
	const float xm = (h->x0 + h->x1) * 0.5f;
	quad((V3){ xm - 0.7f, 2.0f, z0 + 0.01f }, (V3){ xm + 0.7f, 2.0f, z0 + 0.01f }, (V3){ xm + 0.7f, 1.0f, z0 + 0.01f }, (V3){ xm - 0.7f, 1.0f, z0 + 0.01f }, sky, -1.0f); // janelas
	quad((V3){ xm - 0.7f, 2.0f, z1 - 0.01f }, (V3){ xm + 0.7f, 2.0f, z1 - 0.01f }, (V3){ xm + 0.7f, 1.0f, z1 - 0.01f }, (V3){ xm - 0.7f, 1.0f, z1 - 0.01f }, sky, -1.0f);
	quad((V3){ bx + f * 0.01f, 2.0f, zc - 0.3f }, (V3){ bx + f * 0.01f, 2.0f, zc + 0.9f }, (V3){ bx + f * 0.01f, 1.2f, zc + 0.9f }, (V3){ bx + f * 0.01f, 1.2f, zc - 0.3f }, kc, 1.0f); // quadro
	const float dn = wxu(h, NPC_U) - rm.ex, dt = wxu(h, (TAB_U0 + TAB_U1) * 0.5f) - rm.ex;
	const float en = dn * dn + (zc + NPC_W - rm.ez) * (zc + NPC_W - rm.ez), et = dt * dt + (zc + (TAB_W0 + TAB_W1) * 0.5f - rm.ez) * (zc + (TAB_W0 + TAB_W1) * 0.5f - rm.ez);
	if (en > et) { // o mais longe primeiro
		world_npc(h, world_in);
		world_table(h, world_in);
	} else {
		world_table(h, world_in);
		world_npc(h, world_in);
	}
	return true;
}

// ---- entrar e sair ----
static void world_enter(void)
{
	if (!w_loaded)
		world_load();
	world_on = true;
	world_in = -1;
	w_ui = 0;
	w_aim = -1;
	rm.x = HOME_X + 0.0f, rm.z = HOME_Z + 1.4f, rm.yaw = -0.5f * PI_F, rm.pitch = 0.0f, rm.crouch = 0.0f;
	rm.vf = rm.vs = 0.0f;
	sfx_play(SFX_DROP);
	shop_say("Mundo aberto! Casas com farol verde, azul ou amarelo vendem e compram peças.");
}

static void world_home(void)
{
	car_px = CX, car_pz = CZ, car_yaw = CAR_YAW0, car_v = car_steer = 0.0f; // v56: o carro volta para a garagem
	gate_hand = false;
	world_on = false;
	world_in = -1;
	w_ui = 0;
	rm.x = EXIT_X, rm.z = RZ - 0.7f, rm.yaw = PI_F, rm.pitch = 0.0f, rm.crouch = 0.0f;
	rm.vf = rm.vs = 0.0f;
	sfx_play(SFX_DROP);
}

static void world_open_house(int i);
static void world_enter_house(int i)
{
	const WHouse *h = &whouse[i];
	if (h->kind == K_FEIRA) { // barraca: não tem interior, abre a banca direto
		world_open_house(i);
		return;
	}
	world_in = i;
	w_visit[i]++;
	w_ia = 0;
	rm.x = wxu(h, 0.9f), rm.z = h->zc, rm.yaw = h->face > 0 ? -0.5f * PI_F : 0.5f * PI_F, rm.pitch = 0.0f;
	rm.vf = rm.vs = 0.0f;
	sfx_play(SFX_PICK);
}

// v56: descer do carro na rua (de qualquer lado livre) e voltar a entrar nele
static bool world_car_exit(void)
{
	for (int k = 0; k < 2; k++) {
		const float sg = k ? -1.0f : 1.0f;
		const float ox = car_px + cosf(car_yaw) * 1.7f * sg, oz = car_pz - sinf(car_yaw) * 1.7f * sg;
		car_drive = false;
		world_in = -1;
		if (world_bad(ox, oz)) {
			car_drive = true;
			continue;
		}
		world_on = true;
		w_ui = 0;
		w_aim = -1;
		rm.x = ox, rm.z = oz, rm.yaw = car_yaw, rm.pitch = 0.0f, rm.crouch = 0.0f;
		rm.vf = rm.vs = 0.0f;
		car_v = car_steer = 0.0f;
		sfx_play(SFX_DROP);
		world_say("Você desceu. Perto do carro, aperte A para entrar de novo.");
		return true;
	}
	car_say("Sem espaço para descer aqui. Mova o carro um pouco.");
	return false;
}

static void world_exit_house(void)
{
	const WHouse *h = &whouse[world_in];
	float out = 0.9f; // v56: se o ponto de saída estiver bloqueado, afasta mais um pouco
	for (int k = 0; k < 5; k++, out += 0.5f) {
		const float ox = (h->face > 0 ? h->x1 : h->x0) + (float)h->face * out;
		const int keep = world_in;
		world_in = -1;
		const bool bad = world_bad(ox, h->zc);
		world_in = keep;
		if (!bad)
			break;
	}
	rm.x = (h->face > 0 ? h->x1 : h->x0) + (float)h->face * out, rm.z = h->zc, rm.yaw = h->face > 0 ? 0.5f * PI_F : -0.5f * PI_F, rm.pitch = 0.0f;
	rm.vf = rm.vs = 0.0f;
	world_in = -1;
	sfx_play(SFX_PICK);
}

static void world_pickup(int i)
{
	int n = 0, stuck = 0;
	for (int k = 0; k < CAR_N; k++)
		if (pend_car[i] >> k & 1u) {
			car_own |= WB(k);
			car_arr |= WB(k);
			car_eta[k] = 0;
			n++;
		}
	pend_car[i] = 0;
	unsigned r = pend_rep[i];
	for (int k = 0; k < W_RPARTS; k++)
		if (r >> k & 1u) {
			if (shop_part_give(k))
				r &= ~WB(k), n++;
			else
				stuck++;
		}
	pend_rep[i] = r;
	car_save();
	world_save();
	char t[96];
	if (stuck)
		snprintf(t, sizeof t, "Peguei %d. Nenhum aparelho precisa da outra peça agora: ficou na mesa.", n);
	else
		snprintf(t, sizeof t, "Entrega pega (%d)! Peças do carro na caixa da garagem.", n);
	if (n)
		sfx_play(SFX_DROP);
	shop_say(t);
}

// ---- lojas das casas ----
static int world_rows(const WHouse *h, int tab, int *idx)
{
	int n = 0;
	if (tab == 0 && h->kind == K_CARRO) {
		for (int i = 0; i < CAR_N; i++)
			if (h->stock >> i & 1u)
				idx[n++] = i;
	} else if (tab == 0 && (h->kind == K_CONSERTO || h->kind == K_FEIRA)) {
		for (int i = 0; i < W_RPARTS; i++)
			if (h->stock >> i & 1u)
				idx[n++] = i;
	} else if (tab == 1) {
		for (int i = 0; i < CAR_N; i++)
			if ((car_arr >> i & 1u) && !(car_fit >> i & 1u))
				idx[n++] = i;
	}
	return n;
}

static bool world_has_buy(const WHouse *h) { return h->kind != K_COMPRA; }
static bool world_has_sell(const WHouse *h) { return h->spct > 0 && h->kind != K_CONSERTO; }

static void world_open_house(int i)
{
	w_cur = i;
	w_ui = 1;
	w_sel = 0;
	w_tab = world_has_buy(&whouse[i]) ? 0 : 1;
	w_msg_t = 0;
	rm.vf = rm.vs = 0.0f;
	sfx_play(SFX_PICK);
}

static void world_act(const WHouse *h)
{
	int idx[CAR_N];
	const int n = world_rows(h, w_tab, idx);
	if (n <= 0)
		return;
	const int i = idx[w_sel < n ? w_sel : n - 1];
	if (w_tab == 0 && h->kind == K_CARRO) {
		const int price = cpart[i].price * h->pct / 100;
		if ((car_own | world_pending_car()) >> i & 1u) {
			world_say("Você já comprou essa peça.");
		} else if (!garage_open()) {
			world_say("Você ainda não tem garagem (nível 7).");
		} else if (shop_spend(price)) {
			pend_car[w_cur] |= WB(i);
			world_save();
			sfx_play(SFX_DROP);
			world_say("Pago! A encomenda está na mesa da casa: pegue lá.");
		} else {
			world_say("Dinheiro insuficiente.");
		}
	} else if (w_tab == 0 && h->kind == K_FEIRA) { // v60: peça usada, entra direto no aparelho; pode vir ruim
		const int r = shop_part_rolo(i);
		if (!shop_feira_open())
			world_say("Feira fechada: abre sábado e domingo.");
		else if (r == 0)
			world_say("Peça do rolo boa! Já está com você.");
		else if (r == 1)
			world_say("Veio ruim! Perdeu o dinheiro.");
		sfx_play(r == 1 ? SFX_DROP : SFX_PICK);
	} else if (w_tab == 0) {
		const int price = shop_part_ask(i, h->pct);
		if (pend_rep[w_cur] >> i & 1u) {
			world_say("Essa peça já está na mesa da casa.");
		} else if (price < 0) {
			world_say("Nenhum aparelho seu precisa dessa peça agora.");
		} else if (shop_spend(price)) {
			pend_rep[w_cur] |= WB(i);
			world_save();
			sfx_play(SFX_DROP);
			world_say("Pago! A encomenda está na mesa da casa: pegue lá.");
		}
	} else {
		const int price = cpart[i].price * h->spct / 100;
		car_own &= ~WB(i);
		car_arr &= ~WB(i);
		shop_earn(price);
		car_save();
		sfx_play(SFX_PICK);
		world_say("Vendido!");
		if (w_sel > 0 && w_sel >= n - 1)
			w_sel--;
	}
}

static void world_walk(float forward, float side)
{
	if (rm.frame - rm.walk_frame > 1u)
		rm.vf = rm.vs = 0.0f;
	rm.walk_frame = rm.frame;
	const float len = sqrtf(forward * forward + side * side);
	if (len > 1.0f)
		forward /= len, side /= len;
	rm.vf = ease(rm.vf, forward);
	rm.vs = ease(rm.vs, side);
	const float sp = MOVE_SPEED * (world_in >= 0 ? 1.0f : 1.7f); // a vizinhança é grande: anda mais rápido que no quarto
	const float nx = rm.x + sinf(rm.yaw) * rm.vf * sp + cosf(rm.yaw) * rm.vs * sp * 0.9f;
	const float nz = rm.z + cosf(rm.yaw) * rm.vf * sp - sinf(rm.yaw) * rm.vs * sp * 0.9f;
	if (!world_bad(nx, rm.z))
		rm.x = nx;
	if (!world_bad(rm.x, nz))
		rm.z = nz;
	const float speed = fminf(sqrtf(rm.vf * rm.vf + rm.vs * rm.vs), 1.0f);
	rm.bob_amp += (speed - rm.bob_amp) * 0.10f;
	rm.bob += 0.24f * (0.35f + 0.65f * speed) * (speed > 0.02f ? 1.0f : 0.0f);
}

// Devolve true quando o jogador escolheu "Voltar ao menu".
static bool world_update(const RoomPad *p)
{
	rm.crouch += (0.0f - rm.crouch) * 0.2f;
	if (w_msg_t > 0)
		w_msg_t--;
	if (w_ui == 2) { // pausa
		w_sel = (w_sel + (p->down ? 1 : 0) - (p->up ? 1 : 0) + 3) % 3;
		if (p->menu) {
			w_ui = 0;
		} else if (p->a) {
			if (w_sel == 2) {
				car_px = CX, car_pz = CZ, car_yaw = CAR_YAW0, car_v = car_steer = 0.0f;
				gate_hand = false;
				world_on = false;
				w_ui = 0;
				return true;
			}
			if (w_sel == 1)
				world_home();
			w_ui = 0;
		}
		return false;
	}
	if (w_ui == 3) { // fala do morador
		if (p->menu) {
			w_ui = 0;
		} else if (p->a) {
			sfx_play(SFX_PICK);
			if (++w_line >= 3)
				world_open_house(w_cur);
		}
		return false;
	}
	if (w_ui == 1) { // loja do morador
		const WHouse *h = &whouse[w_cur];
		int idx[CAR_N];
		const int n = world_rows(h, w_tab, idx);
		if (p->menu) {
			w_ui = 0;
			return false;
		}
		if ((p->left || p->right) && world_has_buy(h) && world_has_sell(h)) {
			w_tab = 1 - w_tab;
			w_sel = 0;
			sfx_play(SFX_PICK);
		}
		if (n > 0)
			w_sel = (w_sel + (p->down ? 1 : 0) - (p->up ? 1 : 0) + n) % n;
		if (p->a)
			world_act(h);
		return false;
	}
	if (w_ui == 4) { // v54: terreno / barraquinha
		if (loja_panel(p))
			w_ui = 0;
		return false;
	}
	player_look(p, 1.0f);
	world_walk(p->move, p->strafe);
	if (world_in >= 0) { // dentro da casa: morador, mesa de entregas e porta
		const WHouse *h = &whouse[world_in];
		const float pt[3][2] = { { wxu(h, NPC_U), h->zc + NPC_W }, { wxu(h, (TAB_U0 + TAB_U1) * 0.5f), h->zc + (TAB_W0 + TAB_W1) * 0.5f },
			{ h->face > 0 ? h->x1 : h->x0, h->zc } };
		static const float reach[3] = { 2.2f, 2.4f, 1.9f };
		w_ia = 0;
		float bd = 1e9f;
		for (int k = 0; k < 3; k++) {
			const float ax = pt[k][0] - rm.x, az = pt[k][1] - rm.z, d = sqrtf(ax * ax + az * az);
			if (d < reach[k] && d > 0.01f && (sinf(rm.yaw) * ax + cosf(rm.yaw) * az) / d > 0.5f && d < bd)
				bd = d, w_ia = k + 1;
		}
		if (p->a && w_ia == 1) {
			w_cur = world_in;
			w_ui = 3;
			w_line = 0;
			sfx_play(SFX_PICK);
		} else if (p->a && w_ia == 2) {
			if (pend_car[world_in] | pend_rep[world_in])
				world_pickup(world_in);
			else
				world_say("Nenhuma encomenda sua nesta mesa.");
		} else if (p->a && w_ia == 3) {
			world_exit_house();
		} else if (p->menu) {
			w_ui = 2;
			w_sel = 0;
		}
		return false;
	}
	w_aim = -1;
	float best = 1e9f;
	for (int i = 0; i < WH_N; i++) {
		const WHouse *h = &whouse[i];
		const float dx = (h->face > 0 ? h->x1 : h->x0) - rm.x, dz = h->zc - rm.z, d = sqrtf(dx * dx + dz * dz);
		if (d < 2.8f && d > 0.01f && (sinf(rm.yaw) * dx + cosf(rm.yaw) * dz) / d > 0.55f && d < best)
			best = d, w_aim = i;
	}
	const float hx = HOME_X - rm.x, hz = HOME_Z - rm.z;
	w_home = w_aim < 0 && hx * hx + hz * hz < 2.6f * 2.6f;
	lj_aim = (w_aim < 0 && !w_home) ? loja_aim() : 0;
	// v62: voltar para casa: portão (andar até ele aberto, ou A para abrir/fechar) e porta da frente (A)
	w_gate = w_door = 0;
	if (w_aim < 0 && sinf(rm.yaw) > 0.45f && rm.x > GX0 - 2.8f) {
		if (fabsf(rm.z) < 1.6f) {
			w_gate = 1;
			if (car_gate >= 0.95f && rm.x > GX0 - 1.9f) { // portão aberto: entra andando
				world_on = false;
				world_in = -1;
				rm.x = GX0 + 1.3f, rm.z = 0.0f, rm.yaw = 0.5f * PI_F, rm.pitch = 0.0f, rm.vf = rm.vs = 0.0f;
				sfx_play(SFX_DROP);
				return false;
			}
			if (p->a) {
				gate_hand = !gate_hand;
				world_say(gate_hand ? "Portão abrindo..." : "Portão fechando.");
				sfx_play(SFX_PICK);
				return false;
			}
		} else if (rm.z > 2.4f && rm.z < 4.8f) {
			w_door = 1;
			if (p->a) {
				world_home();
				return false;
			}
		}
	}
	const float cdx = car_px - rm.x, cdz = car_pz - rm.z, cd = sqrtf(cdx * cdx + cdz * cdz);
	const bool car_near = car_px < GX0 - 1.0f && w_aim < 0 && !w_home && cd < 3.3f && cd > 0.01f && (sinf(rm.yaw) * cdx + cosf(rm.yaw) * cdz) / cd > 0.3f;
	if (p->a && w_aim >= 0)
		world_enter_house(w_aim);
	else if (p->a && w_home)
		world_home();
	else if (p->a && car_near) { // v56: entrar de novo no carro parado na rua
		world_on = false;
		car_drive = true;
		car_v = car_steer = 0.0f;
		sfx_play(SFX_DROP);
	}
	else if (p->a && lj_aim) {
		w_ui = 4;
		loja_open();
		sfx_play(SFX_PICK);
	} 
	else if (p->menu) {
		w_ui = 2;
		w_sel = 0;
	}
	return false;
}

// ---- tela ----
static void world_row_text(const WHouse *h, int tab, int i, char *name, int nn, char *price, int pn)
{
	if (tab == 0 && h->kind == K_CARRO) {
		snprintf(name, (size_t)nn, "%s%s", cpart[i].name, ((car_own | world_pending_car()) >> i & 1u) ? "  (você já tem)" : "");
		snprintf(price, (size_t)pn, "R$ %d", cpart[i].price * h->pct / 100);
	} else if (tab == 0) {
		const bool fe = h->kind == K_FEIRA;
		const int pr = fe && !shop_feira_open() ? -1 : shop_part_ask(i, fe ? shop_feira_pct() : h->pct);
		snprintf(name, (size_t)nn, "%s%s", shop_part_label(i), fe && !shop_feira_open() ? "  (feira fechada)" : fe && pr >= 0 ? "  (usada, pode vir ruim)" : pr < 0 ? "  (nenhum aparelho precisa)" : "");
		if (pr < 0)
			snprintf(price, (size_t)pn, "--");
		else
			snprintf(price, (size_t)pn, "R$ %d", pr);
	} else {
		snprintf(name, (size_t)nn, "%s", cpart[i].name);
		snprintf(price, (size_t)pn, "+R$ %d", cpart[i].price * h->spct / 100);
	}
}

static void world_minimap(void)
{
	const float s = 0.5f, mx = 24.0f, my = 70.0f, mw = (WORLD_XMAX - WORLD_XMIN) * s, mh = WORLD_ZMAX * 2.0f * s;
	ui_rect(mx - 3, my - 3, mw + 6, mh + 6, 0xA0000000);
	ui_rect(mx, my, mw, mh, 0xC0243A24);
	ui_rect(mx + (-42.0f - WORLD_XMIN) * s, my, 3.6f * s, mh, 0xC0383C44); // rua 2
	ui_rect(mx + (-22.6f - WORLD_XMIN) * s, my, 7.0f * s, mh, 0xC0383C44); // rua 1
	ui_rect(mx + (-80.0f - WORLD_XMIN) * s, my, 4.0f * s, mh, 0xC0383C44); // rua 3 (v61)
	ui_rect(mx + (-72.0f - WORLD_XMIN) * s, my + (WORLD_ZMAX - 30.0f) * s, 16.0f * s, 60.0f * s, 0xC03A6A30); // praça
	ui_rect(mx + (-140.0f - WORLD_XMIN) * s, my, 4.0f * s, mh, 0xC0383C44); // rua 4 (v62)
	ui_rect(mx + (WLAKE_X0 - WORLD_XMIN) * s, my + (WORLD_ZMAX - WLAKE_Z1) * s, (WLAKE_X1 - WLAKE_X0) * s, (WLAKE_Z1 - WLAKE_Z0) * s, 0xC03A7ACC); // lago
	ui_rect(mx, my, 46.0f * s, mh, 0x80205020); // floresta
	for (int i = 0; i < WDECO_N; i++) {
		WHouse dh;
		wdeco_get(i, &dh);
		ui_rect(mx + (dh.x0 - WORLD_XMIN) * s, my + (WORLD_ZMAX - dh.zc - 3.0f) * s, (dh.x1 - dh.x0) * s, 6.0f * s, 0xFF6A6A70);
	}
	for (int i = 0; i < WH_N; i++) {
		const WHouse *h = &whouse[i];
		ui_rect(mx + (h->x0 - WORLD_XMIN) * s, my + (WORLD_ZMAX - h->zc - 3.0f) * s, (h->x1 - h->x0) * s, 6.0f * s, world_kind_color(h->kind));
	}
	loja_minimap(mx, my, s);
	ui_rect(mx + (HOME_X - WORLD_XMIN) * s - 3, my + (WORLD_ZMAX - HOME_Z) * s - 3, 6, 6, 0xFF40A0FF);
	const float px = mx + (rm.x - WORLD_XMIN) * s, py = my + (WORLD_ZMAX - rm.z) * s;
	ui_rect(px - 3, py - 3, 6, 6, 0xFFFFFFFF);
	ui_rect(px + sinf(rm.yaw) * 8.0f - 1.5f, py - cosf(rm.yaw) * 8.0f - 1.5f, 3, 3, 0xFFFF5050);
}

static void world_hud(float w, float h)
{
	if (!world_on)
		return;
	char t[160], a[96], b[32];
	snprintf(t, sizeof t, "R$ %d", shop_money());
	ui_rect(w - 190, 24, 160, 34, 0xB0000000);
	ui_text_center(w - 110, 31, 1, 0xFFFFE070, t);
	snprintf(b, sizeof b, "%s - Sem %d", shop_week_dayname(), shop_week_number());
	ui_rect(w - 190, 62, 160, 26, 0xB0000000);
	ui_text_center(w - 110, 68, 1, shop_feira_open() ? 0xFF9BF06A : 0xFFFFFFFF, b);
	if (w_ui == 0 && world_in >= 0) {
		const WHouse *H0 = &whouse[world_in];
		if (w_ia) {
			ui_rect(w * 0.5f - 270, h * 0.70f, 540, 62, 0xB0000000);
			if (w_ia == 1) {
				snprintf(t, sizeof t, "%s - %s", H0->name, H0->job);
				ui_text_center(w * 0.5f, h * 0.70f + 12, 1, 0xFFFFFFFF, t);
				ui_text_center(w * 0.5f, h * 0.70f + 36, 1, 0xFFFFE070, "A  Conversar");
			} else if (w_ia == 2) {
				const int np = __builtin_popcount(pend_car[world_in]) + __builtin_popcount(pend_rep[world_in]);
				ui_text_center(w * 0.5f, h * 0.70f + 12, 1, 0xFFFFFFFF, "Mesa de entregas");
				snprintf(t, sizeof t, np ? "A  Pegar encomenda (%d)" : "Nenhuma encomenda sua aqui", np);
				ui_text_center(w * 0.5f, h * 0.70f + 36, 1, 0xFFFFE070, t);
			} else {
				ui_text_center(w * 0.5f, h * 0.70f + 12, 1, 0xFFFFFFFF, "Porta da rua");
				ui_text_center(w * 0.5f, h * 0.70f + 36, 1, 0xFFFFE070, "A  Sair");
			}
		}
		if (w_msg_t > 0)
			ui_text_center(w * 0.5f, h * 0.62f, 1, 0xFF8BEA6A, w_msg);
		ui_text_center(w * 0.5f, h - 34, 1, 0xFFE8FFD0, "Analógico: andar e olhar    A: falar, pegar, sair    B: menu");
		return;
	}
	if (w_ui == 4) { // v54
		loja_panel_draw(w, h);
		return;
	}
	if (w_ui == 3) {
		static const char *const gossip[6] = { "Dizem que a oficina do bairro está bombando ultimamente.", "Cuidado com a rua à noite, quase não tem iluminação.",
			"O carro velho da garagem ainda vai ficar uma beleza.", "Quando chove a rua enche. Dirija com calma.",
			"Quem tem garagem de verdade já é nível alto, hein.", "Tem peça boa de conserto na casa da Nina, mas é cara." };
		const WHouse *D = &whouse[w_cur];
		const char *line;
		if (w_line == 0)
			line = D->hi;
		else if (w_line == 1)
			line = gossip[(w_cur * 3 + w_visit[w_cur]) % 6];
		else if (pend_car[w_cur] | pend_rep[w_cur])
			line = "Sua encomenda está na mesa, pode pegar quando quiser!";
		else if (D->kind == K_COMPRA)
			line = "Traga as peças paradas na caixa da garagem que eu pago na hora.";
		else
			line = "Pode olhar o estoque. Pago agora e deixo a encomenda na mesa.";
		ui_rect(w * 0.5f - 380, h * 0.60f, 760, 120, 0xE0000000);
		ui_rect(w * 0.5f - 380, h * 0.60f, 760, 3, world_kind_color(D->kind));
		snprintf(t, sizeof t, "%s - %s", D->name, D->job);
		ui_text(w * 0.5f - 364, h * 0.60f + 14, 1, 0xFFFFD35A, t);
		ui_text(w * 0.5f - 364, h * 0.60f + 48, 1, 0xFFFFFFFF, line);
		ui_text(w * 0.5f - 364, h * 0.60f + 92, 1, 0xFF9AA4B4, w_line < 2 ? "A  continua    B  fecha" : "A  abrir a loja    B  fecha");
		return;
	}
	if (w_ui == 0) {
		world_minimap();
		if (w_gate || w_door) {
			ui_rect(w * 0.5f - 270, h * 0.70f, 540, 62, 0xB0000000);
			ui_text_center(w * 0.5f, h * 0.70f + 12, 1, 0xFFFFFFFF, w_door ? "Sua casa - porta da frente" : "Sua casa - garagem");
			ui_text_center(w * 0.5f, h * 0.70f + 36, 1, 0xFFFFE070, w_door ? "A  Entrar em casa" : (car_gate >= 0.95f ? "Ande para entrar (A fecha o portão)" : "A  Abrir o portão"));
		} else
		if (w_aim >= 0 || w_home) {
			ui_rect(w * 0.5f - 270, h * 0.70f, 540, 62, 0xB0000000);
			if (w_aim >= 0) {
				snprintf(t, sizeof t, "%s - %s", whouse[w_aim].name, whouse[w_aim].job);
				ui_rect(w * 0.5f - 270, h * 0.70f, 540, 2, world_kind_color(whouse[w_aim].kind));
				ui_text_center(w * 0.5f, h * 0.70f + 12, 1, 0xFFFFFFFF, t);
				ui_text_center(w * 0.5f, h * 0.70f + 36, 1, 0xFFFFE070, "A  Entrar");
			} else {
				ui_text_center(w * 0.5f, h * 0.70f + 12, 1, 0xFFFFFFFF, "Sua casa");
				ui_text_center(w * 0.5f, h * 0.70f + 36, 1, 0xFFFFE070, "A  Entrar em casa");
			}
		}
		loja_prompt(w, h);
		ui_text_center(w * 0.5f, h - 34, 1, 0xFFE8FFD0, "Analógico: andar e olhar    A: conversar    B: menu");
		return;
	}
	if (w_ui == 2) {
		static const char *const opt[3] = { "Continuar passeando", "Entrar em casa", "Voltar ao menu" };
		ui_rect(w * 0.5f - 200, h * 0.30f, 400, 170, 0xE0000000);
		ui_text_center(w * 0.5f, h * 0.30f + 14, 1, 0xFFFFD35A, "MUNDO ABERTO");
		for (int i = 0; i < 3; i++) {
			if (i == w_sel)
				ui_rect(w * 0.5f - 180, h * 0.30f + 48 + 36.0f * (float)i, 360, 30, 0x60FFD35A);
			ui_text_center(w * 0.5f, h * 0.30f + 54 + 36.0f * (float)i, 1, i == w_sel ? 0xFFFFFFFF : 0xFFB8C0CC, opt[i]);
		}
		return;
	}
	const WHouse *H = &whouse[w_cur];
	int idx[CAR_N];
	const int n = world_rows(H, w_tab, idx);
	const int vis = n < 9 ? n : 9;
	const int top = n <= 9 ? 0 : (w_sel < 4 ? 0 : (w_sel > n - 5 ? n - 9 : w_sel - 4));
	const float pw = 620, px = w * 0.5f - pw * 0.5f, py = h * 0.10f, ph = 170.0f + 28.0f * (float)(vis > 0 ? vis : 1);
	ui_rect(px, py, pw, ph, 0xE0000000);
	ui_rect(px, py, pw, 3, world_kind_color(H->kind));
	snprintf(t, sizeof t, "%s - %s", H->name, H->job);
	ui_text(px + 16, py + 14, 1, 0xFFFFD35A, t);
	ui_text(px + 16, py + 40, 1, 0xFFB8C0CC, H->hi);
	float tx = px + 16;
	if (world_has_buy(H)) {
		ui_text(tx, py + 72, 1, w_tab == 0 ? 0xFFFFFFFF : 0xFF707884, w_tab == 0 ? "[ COMPRAR ]" : "  COMPRAR  ");
		tx += 150;
	}
	if (world_has_sell(H))
		ui_text(tx, py + 72, 1, w_tab == 1 ? 0xFFFFFFFF : 0xFF707884, w_tab == 1 ? "[ VENDER ]" : "  VENDER  ");
	if (n == 0)
		ui_text(px + 16, py + 108, 1, 0xFFB8C0CC, w_tab == 0 ? "Sem estoque." : "Nenhuma peça parada na caixa da garagem para vender.");
	for (int k = 0; k < vis; k++) {
		const float ry = py + 104.0f + 28.0f * (float)k;
		world_row_text(H, w_tab, idx[top + k], a, (int)sizeof a, b, (int)sizeof b);
		if (top + k == w_sel)
			ui_rect(px + 8, ry - 4, pw - 16, 26, 0x50FFD35A);
		ui_text(px + 16, ry, 1, top + k == w_sel ? 0xFFFFFFFF : 0xFFC8D0DC, a);
		ui_text(px + pw - 16 - ui_text_width(1, b), ry, 1, w_tab == 1 ? 0xFF8BEA6A : 0xFFFFE070, b);
	}
	const float fy = py + ph - 58;
	if (w_msg_t > 0)
		ui_text(px + 16, fy, 1, 0xFF8BEA6A, w_msg);
	ui_text(px + 16, fy + 26, 1, 0xFF9AA4B4, "Cima/Baixo escolhe    Esq/Dir troca de aba    A confirma    B sai");
}

#endif
