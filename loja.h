// v54/v55 (Partes 1 e 2): LOJINHA. Chega a mensagem do terreno, você compra no mundo aberto e começa com uma barraquinha
// que precisa ser equipada. Incluído só por room.c, depois de garage.h e ANTES de world.h (world.h chama loja_*).
// Usa: quad, box, rm, night, shop_*, sfx_play, ui_*, WORLD_XMIN/WORLD_ZMAX.
// Parte 2 (v55): burocracia (4 documentos em ordem, taxa + prazo + pendência), clientes (vêm consertar ou vendem usados), estoque de peças e revenda.
// Partes 3 e 4: progressão visual, computadores físicos, vitrine de 65 modelos, equipe e automação.
#ifndef ROOM_LOJA_H
#define ROOM_LOJA_H

#include "shop_models.h"

#ifndef LOJINHA_PATH
#define LOJINHA_PATH "game:/xplayer_lojinha.dat"
#endif
#define LOJA_NIVEL 9 // nível da oficina que libera a mensagem do terreno (9 = máximo)
#define LOJA_PRECO 4000
#define LOJA_X0 (-35.0f) // terreno: ao sul do bairro, entre as duas ruas (frente aberta para o norte)
#define LOJA_X1 (-25.5f)
#define LOJA_Z0 46.0f
#define LOJA_Z1 58.0f
#define LOJA_PLACA_X (-30.25f)
#define LOJA_PLACA_Z 46.7f
// mesa da barraquinha
#define LOJA_T_X0 (-31.4f)
#define LOJA_T_X1 (-29.1f)
#define LOJA_T_Z0 52.4f
#define LOJA_T_Z1 53.6f

static const struct { const char *name, *info; int price; } lj_item[] = {
	{ "Mesa dobrável", "A bancada onde os aparelhos ficam.", 150 },
	{ "Toldo listrado", "Protege você e os aparelhos do sol e da chuva.", 220 },
	{ "Kit de ferramentas", "Chaves, alicate, pinça e pasta térmica.", 260 },
	{ "Ferro de solda", "Solda de bancada para os consertos.", 300 },
	{ "Caixa de peças", "Estoque inicial de parafusos e peças.", 280 },
	{ "Lâmpada e extensão", "Para atender até de noite.", 180 },
	{ "Placa da assistência", "Para o povo achar sua barraquinha.", 120 },
};
enum { LJ_N = (int)(sizeof lj_item / sizeof lj_item[0]), LJ_ALL = (1 << LJ_N) - 1 };

static const struct { const char *name, *info; int fee, secs; } lj_doc[] = {
	{ "CNPJ (MEI)", "Registra a assistência como empresa.", 150, 45 },
	{ "Alvará de funcionamento", "A prefeitura libera o ponto comercial.", 400, 75 },
	{ "Licença ambiental", "Descarte correto do lixo eletrônico.", 300, 90 },
	{ "Vistoria dos bombeiros", "Extintor e instalação elétrica.", 250, 60 },
};
enum { LJ_DOCS = (int)(sizeof lj_doc / sizeof lj_doc[0]), LJ_DOC_ALL = (1 << LJ_DOCS) - 1 };
#define LJ_PEND_FEE 60 // taxa da "pendência" (carimbo que faltou)
#define LJ_Q 3 // clientes esperando ao mesmo tempo
#define LJ_USED 8 // aparelhos usados no estoque
#define LJ_PACK 5 // peças por pacote
#define LJ_PACK_PRICE 125
enum { T_ATEND, T_STOCK, T_DOCS, T_EQUIP, T_COMPUTERS, T_FINANCE, T_STAFF, T_SHOWCASE, T_EXPAND, LJ_TABS };
#define LJ_COMPUTERS 3
#define LJ_STAFF 4
#define LJ_SHOW_WORDS 3
static const struct { const char *name, *info; int price; } lj_pc[] = {
    { "PC do caixa", "Registra vendas e organiza o atendimento.", 900 },
    { "PC do estoque", "Controla peças, usados e reposição.", 1200 },
    { "PC da vitrine", "Gerencia quais dos 65 modelos ficam expostos.", 1600 },
};
static const struct { const char *name, *info; int wage, price; } lj_role[] = {
    { "Atendente", "Recebe clientes e acelera o fluxo do caixa.", 35, 450 },
    { "Técnico", "Conserta automaticamente aparelhos de clientes.", 55, 700 },
    { "Estoquista", "Cuida do estoque e evita falta de peças.", 30, 500 },
    { "Vendedor", "Ajuda a vender aparelhos usados consertados.", 40, 600 },
};
static const struct { const char *name; int price, served, tier; } lj_tier[] = {
    { "Quiosque", 1800, 5, 2 }, { "Lojinha", 4200, 15, 3 }, { "Loja", 9000, 35, 4 }, { "Superloja", 18000, 70, 5 },
};
typedef struct { int kind, item, fault, pay, wait; } LjCust; // kind: 0 vazio, 1 vem consertar, 2 quer vender um usado
typedef struct { int item, fault, fixed; } LjUsed;

static struct {
	int offer, land, equip; // offer: mensagem chegou; land: terreno comprado; equip: itens (bits)
	int docs, doc_cur, doc_t, pend; // documentos aprovados (bits), em análise (-1 nenhum), quadros que faltam, pendência
	int stock, served, earned, nused; // peças, atendimentos, ganho total, usados no estoque
    int tier, computers, staff[LJ_STAFF], wage_timer, auto_timer;
    unsigned int showcase[LJ_SHOW_WORDS];
    LjUsed used[LJ_USED];
} lj;
static LjCust lj_q[LJ_Q]; // fila (não salva)
static int lj_work_t, lj_work_who, lj_work_total, lj_next = 600, lj_sell_t = 1500; // conserto em andamento: who < LJ_Q = cliente, senão usado
static unsigned lj_seed = 777u;
static bool lj_loaded;
static int lj_sel, lj_aim, lj_tab; // lj_aim: 0 nada, 1 placa (à venda), 2 barraquinha

static int lj_rnd(int n)
{
	lj_seed = lj_seed * 1103515245u + 12345u;
	return (int)((lj_seed >> 16) % (unsigned)n);
}
static bool loja_ready(void) { return lj.land && lj.equip == LJ_ALL; }
static bool loja_aberta(void) { return loja_ready() && lj.docs == LJ_DOC_ALL; }
static int lj_max_tier(void) { return lj.tier >= 3 ? 3 : lj.tier >= 2 ? 2 : 1; }
static int lj_staff_total(void) { int n = 0; for (int i = 0; i < LJ_STAFF; i++) n += lj.staff[i]; return n; }
static bool lj_model_on(int i) { return i >= 0 && i < 65 && ((lj.showcase[i >> 5] >> (i & 31)) & 1u); }
static void lj_model_set(int i, bool on) { if (i < 0 || i >= 65) return; if (on) lj.showcase[i >> 5] |= 1u << (i & 31); else lj.showcase[i >> 5] &= ~(1u << (i & 31)); }
static int lj_model_count(void) { int n = 0; for (int i = 0; i < 65; i++) n += lj_model_on(i); return n; }
static bool lj_can_expand(void) { return lj.tier >= 1 && lj.tier < 5 && lj.served >= lj_tier[lj.tier - 1].served; }
static bool lj_start_work(int who, unsigned parts);

static void loja_save(void)
{
    FILE *const f = fopen(LOJINHA_PATH, "w");
    if (!f) return;
    fprintf(f, "LOJA3 %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %u %u %u",
        lj.offer, lj.land, lj.equip, lj.docs, lj.doc_cur, lj.doc_t, lj.pend, lj.stock, lj.served,
        lj.earned, lj.nused, lj.tier, lj.computers, lj.staff[0], lj.staff[1], lj.staff[2], lj.staff[3],
        lj.wage_timer, lj.showcase[0], lj.showcase[1], lj.showcase[2]);
    fprintf(f, " %d", lj.auto_timer);
    for (int i = 0; i < lj.nused; i++) fprintf(f, " %d %d %d", lj.used[i].item, lj.used[i].fault, lj.used[i].fixed);
    fclose(f);
}

static void loja_load(void)
{
	lj_loaded = true;
	memset(&lj, 0, sizeof lj);
	memset(lj_q, 0, sizeof lj_q);
	lj.doc_cur = -1;
	lj_work_t = 0;
	lj_next = 600;
	FILE *const f = fopen(LOJINHA_PATH, "r");
	if (!f)
		return;
	char tag[8] = "";
	bool ok = fscanf(f, "%7s", tag) == 1;
	if (ok && strcmp(tag, "LOJA1") == 0) {
		ok = fscanf(f, "%d %d %d", &lj.offer, &lj.land, &lj.equip) == 3;
    } else if (ok && strcmp(tag, "LOJA3") == 0) {
        ok = fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %u %u %u %d",
            &lj.offer, &lj.land, &lj.equip, &lj.docs, &lj.doc_cur, &lj.doc_t, &lj.pend, &lj.stock,
            &lj.served, &lj.earned, &lj.nused, &lj.tier, &lj.computers, &lj.staff[0], &lj.staff[1],
            &lj.staff[2], &lj.staff[3], &lj.wage_timer, &lj.showcase[0], &lj.showcase[1],
            &lj.showcase[2], &lj.auto_timer) == 22 && lj.nused >= 0 && lj.nused <= LJ_USED;
        for (int i = 0; ok && i < lj.nused; i++)
            ok = fscanf(f, "%d %d %d", &lj.used[i].item, &lj.used[i].fault, &lj.used[i].fixed) == 3 &&
                lj.used[i].item >= 0 && lj.used[i].item < shop_cat_count() && lj.used[i].fault >= 0 && lj.used[i].fault < shop_fault_count();
    } else if (ok && strcmp(tag, "LOJA2") == 0) {
		ok = fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d", &lj.offer, &lj.land, &lj.equip, &lj.docs, &lj.doc_cur, &lj.doc_t, &lj.pend, &lj.stock,
			&lj.served, &lj.earned, &lj.nused) == 11 && lj.nused >= 0 && lj.nused <= LJ_USED;
		for (int i = 0; ok && i < lj.nused; i++)
			ok = fscanf(f, "%d %d %d", &lj.used[i].item, &lj.used[i].fault, &lj.used[i].fixed) == 3 && lj.used[i].item >= 0
				&& lj.used[i].item < shop_cat_count() && lj.used[i].fault >= 0 && lj.used[i].fault < shop_fault_count();
	} else {
		ok = false;
	}
	fclose(f);
	/* Saves antigos continuam aceitos, mas nenhum valor externo pode virar índice,
	 * bitmask inválida ou contador negativo dentro da simulação. */
	if (!ok || (lj.offer != 0 && lj.offer != 1) || (lj.land != 0 && lj.land != 1) ||
		lj.equip < 0 || lj.equip > LJ_ALL || lj.docs < 0 || lj.docs > LJ_DOC_ALL ||
		lj.doc_cur < -1 || lj.doc_cur >= LJ_DOCS || lj.doc_t < 0 ||
		lj.doc_t > 3600 * 60 || (lj.pend != 0 && lj.pend != 1) ||
		lj.stock < 0 || lj.stock > 9999 || lj.served < 0 || lj.earned < 0 ||
        lj.nused < 0 || lj.nused > LJ_USED || (lj.pend && lj.doc_cur < 0) ||
        lj.tier < 0 || lj.tier > 5 || lj.computers < 0 || lj.computers > 7 ||
        lj.wage_timer < 0 || lj.wage_timer > 360000 || lj.auto_timer < 0 || lj.auto_timer > 360000 ||
        lj.staff[0] < 0 || lj.staff[0] > 4 || lj.staff[1] < 0 || lj.staff[1] > 4 ||
        lj.staff[2] < 0 || lj.staff[2] > 4 || lj.staff[3] < 0 || lj.staff[3] > 4 ||
        lj.showcase[2] > 1u || lj_staff_total() > lj.tier) {
		memset(&lj, 0, sizeof lj);
		lj.doc_cur = -1;
	}
	for (int i = 0; i < lj.nused; i++) {
		if (lj.used[i].item < 0 || lj.used[i].item >= shop_cat_count() ||
			lj.used[i].fault < 0 || lj.used[i].fault >= shop_fault_count() ||
			(lj.used[i].fixed != 0 && lj.used[i].fixed != 1)) {
			memset(&lj, 0, sizeof lj);
			lj.doc_cur = -1;
			break;
		}
	}
    if (lj.tier == 0 && lj.land) lj.tier = 1;
    if (lj.equip && !lj.land) lj.equip = 0;
	if (!loja_ready())
		lj.docs = 0, lj.doc_cur = -1, lj.pend = 0;
}

// Uma vez por quadro com o quarto aberto: mensagem, documentos, clientes, conserto e revenda.
static int lj_need(unsigned parts) { return __builtin_popcount(parts); }

static void lj_used_remove(int i)
{
	for (int k = i; k < lj.nused - 1; k++)
		lj.used[k] = lj.used[k + 1];
	lj.nused--;
	if (lj_work_t > 0 && lj_work_who >= LJ_Q && lj_work_who - LJ_Q > i)
		lj_work_who--;
}

static void lj_spawn(void)
{
	for (int i = 0; i < LJ_Q; i++) {
		if (lj_q[i].kind)
			continue;
		int it = -1;
		for (int tries = 0; tries < 40 && it < 0; tries++) {
			const int c = lj_rnd(shop_cat_count());
			if (shop_cat_tier(c) <= lj_max_tier() && !shop_cat_rare(c))
				it = c;
		}
		if (it < 0)
			return;
		LjCust *const c = &lj_q[i];
		c->kind = lj_rnd(10) < 6 ? 1 : 2;
		c->item = it;
		c->fault = lj_rnd(shop_fault_count());
		c->pay = c->kind == 1 ? shop_cat_value(it) * 55 / 100 : shop_cat_value(it) * shop_fault_pct(c->fault) / 100;
		c->wait = (70 + lj_rnd(40)) * 60;
		shop_say(c->kind == 1 ? "Chegou um cliente com um aparelho na barraquinha." : "Alguém quer vender um aparelho usado na barraquinha.");
		return;
	}
}

static void lj_finish_work(void)
{
	const int who = lj_work_who;
	if (who < LJ_Q) {
		LjCust *const c = &lj_q[who];
		if (c->kind == 1) {
			lj.stock -= lj_need(shop_fault_parts(c->fault));
			if (lj.stock < 0)
				lj.stock = 0;
			shop_earn(c->pay);
			lj.served++;
			lj.earned += c->pay;
			char t[96];
			snprintf(t, sizeof t, "Conserto entregue! +R$ %d", c->pay);
			shop_say(t);
			sfx_play(SFX_PICK);
		}
		c->kind = 0;
	} else if (who - LJ_Q < lj.nused) {
		LjUsed *const u = &lj.used[who - LJ_Q];
		lj.stock -= lj_need(shop_fault_parts(u->fault));
		if (lj.stock < 0)
			lj.stock = 0;
		u->fixed = 1;
		shop_say("Aparelho consertado! Já já aparece comprador.");
		sfx_play(SFX_PICK);
	}
	loja_save();
}

static void loja_tick(void)
{
	if (!lj_loaded)
		loja_load();
	if (!lj.offer) {
		if (shop_level() < LOJA_NIVEL)
			return;
		lj.offer = 1;
		loja_save();
		shop_post("seu_aurelio", "Terreno à venda no bairro! Passe lá no mundo aberto, ao sul.");
		shop_say("MENSAGEM: tem um terreno à venda no mundo aberto! Vá ver a placa.");
		return;
	}
	if (!loja_ready())
		return;
	if (lj.doc_cur >= 0 && !lj.pend && --lj.doc_t <= 0) { // análise do documento terminou
		if (lj_rnd(4) == 0) {
			lj.pend = 1;
			shop_say("Documento com PENDÊNCIA: falta um carimbo. Pague a taxa na barraquinha.");
		} else {
			lj.docs |= 1 << lj.doc_cur;
			lj.doc_cur = -1;
			shop_say(lj.docs == LJ_DOC_ALL ? "Tudo aprovado! A barraquinha está ABERTA." : "Documento aprovado!");
			sfx_play(SFX_PICK);
		}
		loja_save();
	}
    if (!loja_aberta()) return;
    if (lj_staff_total() > 0 && --lj.wage_timer <= 0) {
        int wage = 0;
        for (int i = 0; i < LJ_STAFF; i++) wage += lj.staff[i] * lj_role[i].wage;
        lj.wage_timer = 3600;
        if (wage > 0 && shop_spend(wage)) { shop_say("Folha salarial paga automaticamente."); loja_save(); }
        else { shop_say("Salário pendente: sem saldo. A equipe ficou sem operar."); lj.wage_timer = 900; }
    }
    if (lj.staff[1] > 0 && (lj.computers & 2) && lj_work_t == 0 && --lj.auto_timer <= 0) {
        lj.auto_timer = 900;
        for (int i = 0; i < LJ_Q; i++) if (lj_q[i].kind == 1) { lj_start_work(i, shop_fault_parts(lj_q[i].fault)); break; }
    }
    lj_next -= 1 + ((lj.computers & 1) ? lj.staff[0] : 0);
    if (lj_next <= 0) {
        lj_next = (35 + lj_rnd(35)) * 60;
        lj_spawn();
    }
    if (lj.staff[2] > 0 && (lj.computers & 2) && lj.stock < 5 && lj_next % 300 == 0 && shop_spend(LJ_PACK_PRICE)) {
        lj.stock += LJ_PACK;
        loja_save();
        shop_say("O estoquista repôs um pacote de peças.");
    }
	for (int i = 0; i < LJ_Q; i++)
		if (lj_q[i].kind && !(lj_work_t > 0 && lj_work_who == i) && --lj_q[i].wait <= 0) {
			lj_q[i].kind = 0;
			shop_say("Um cliente cansou de esperar e foi embora.");
		}
	if (lj_work_t > 0 && --lj_work_t == 0)
		lj_finish_work();
	int fixed = -1;
	for (int i = 0; i < lj.nused && fixed < 0; i++)
		if (lj.used[i].fixed)
			fixed = i;
    if (fixed >= 0 && (lj_sell_t -= 1 + ((lj.computers & 1) ? lj.staff[3] : 0)) <= 0) { // revenda: um consertado vende sozinho
		lj_sell_t = (25 + lj_rnd(20)) * 60;
		const int v = shop_cat_value(lj.used[fixed].item) * 92 / 100;
		char t[110];
		snprintf(t, sizeof t, "Vendi um %s por R$ %d!", shop_cat_name(lj.used[fixed].item), v);
		shop_earn(v);
		lj.earned += v;
		lj_used_remove(fixed);
		shop_say(t);
		sfx_play(SFX_DROP);
		loja_save();
	}
}

// ---- colisão ----
static bool lj_rect(float x, float z, float r, float x0, float z0, float x1, float z1)
{
	return x > x0 - r && x < x1 + r && z > z0 - r && z < z1 + r;
}

static bool loja_solid(float x, float z, float r)
{
    if (!lj.offer) return false;
    if (!lj.land) return lj_rect(x, z, r, LOJA_PLACA_X - 0.1f, LOJA_PLACA_Z - 0.1f, LOJA_PLACA_X + 0.1f, LOJA_PLACA_Z + 0.1f);
    for (int pc = 0; pc < LJ_COMPUTERS; pc++) if (lj.computers & (1 << pc)) {
        const float cx = LOJA_T_X0 + 0.25f + (float)pc * 0.72f, cz = LOJA_T_Z1 + 1.05f;
        if (lj_rect(x, z, r, cx - 0.28f, cz - 0.22f, cx + 0.28f, cz + 0.22f)) return true;
    }
    return lj_rect(x, z, r, LOJA_X0 - 0.06f, LOJA_Z0, LOJA_X0 + 0.06f, LOJA_Z1) ||
        lj_rect(x, z, r, LOJA_X1 - 0.06f, LOJA_Z0, LOJA_X1 + 0.06f, LOJA_Z1) ||
        lj_rect(x, z, r, LOJA_X0, LOJA_Z1 - 0.06f, LOJA_X1, LOJA_Z1 + 0.06f) ||
        (lj.tier >= 3 && (lj_rect(x, z, r, LOJA_X0 + 0.75f, LOJA_Z1 - 0.82f, LOJA_X1 - 0.75f, LOJA_Z1 - 0.68f) ||
            lj_rect(x, z, r, LOJA_X0 + 0.72f, LOJA_Z1 - 2.0f, LOJA_X0 + 0.86f, LOJA_Z1 - 0.68f) ||
            lj_rect(x, z, r, LOJA_X1 - 0.86f, LOJA_Z1 - 2.0f, LOJA_X1 - 0.72f, LOJA_Z1 - 0.68f))) ||
        lj_rect(x, z, r, LOJA_T_X0, LOJA_T_Z0, LOJA_T_X1, LOJA_T_Z1);
}

// ---- o que o jogador está olhando ----
static int loja_aim(void)
{
    if (!lj.offer) return 0;
    int target = 0;
    float best = 1.0e9f;
    const float px = lj.land ? (LOJA_T_X0 + LOJA_T_X1) * 0.5f : LOJA_PLACA_X;
    const float pz = lj.land ? LOJA_T_Z0 - 0.4f : LOJA_PLACA_Z;
    const float dx = px - rm.x, dz = pz - rm.z, d = sqrtf(dx * dx + dz * dz);
    if (d < 2.8f && d > 0.01f && (sinf(rm.yaw) * dx + cosf(rm.yaw) * dz) / d > 0.55f)
        best = d, target = lj.land ? 2 : 1;
    if (lj.land) for (int pc = 0; pc < LJ_COMPUTERS; pc++) if (lj.computers & (1 << pc)) {
        const float x = LOJA_T_X0 + 0.25f + (float)pc * 0.72f;
        const float z = LOJA_T_Z1 + 1.05f;
        const float ax = x - rm.x, az = z - rm.z, ad = sqrtf(ax * ax + az * az);
        if (ad < 2.5f && ad > 0.01f && ad < best && (sinf(rm.yaw) * ax + cosf(rm.yaw) * az) / ad > 0.55f)
            best = ad, target = 3 + pc;
    }
    return target;
}

static bool lj_avail(int t) {
    if (t == T_EQUIP) return true;
    if (t == T_DOCS) return loja_ready();
    if (t == T_ATEND || t == T_STOCK) return loja_aberta();
    if (t == T_COMPUTERS || t == T_STAFF) return lj.land && loja_ready();
    if (t == T_FINANCE) return lj.land && (lj.computers & 1) != 0;
    if (t == T_EXPAND) return lj.land && loja_ready() && lj.tier < 5;
    if (t == T_SHOWCASE) return lj.land && (lj.computers & 4) != 0;
    return false;
}

static void loja_open(void)
{
    lj_sel = 0;
    if (lj_aim == 3) lj_tab = T_FINANCE;
    else if (lj_aim == 4) lj_tab = T_STOCK;
    else if (lj_aim == 5) lj_tab = T_SHOWCASE;
    else lj_tab = loja_aberta() ? T_ATEND : loja_ready() ? T_DOCS : T_EQUIP;
}

static int lj_rows(void)
{
    if (lj_tab == T_EQUIP) return LJ_N;
    if (lj_tab == T_DOCS) return LJ_DOCS;
    if (lj_tab == T_ATEND) return LJ_Q;
    if (lj_tab == T_STOCK) return 1 + lj.nused;
    if (lj_tab == T_COMPUTERS) return LJ_COMPUTERS;
    if (lj_tab == T_FINANCE) return 1;
    if (lj_tab == T_STAFF) return LJ_STAFF;
    if (lj_tab == T_SHOWCASE) return 65;
    if (lj_tab == T_EXPAND) return lj.tier < 5 ? 1 : 0;
    return 1;
}

static bool lj_start_work(int who, unsigned parts)
{
	if (lj_work_t > 0) {
		shop_say("Já tem um conserto em andamento.");
		return false;
	}
	const int n = lj_need(parts);
	if (lj.stock < n) {
		char t[64];
		snprintf(t, sizeof t, "Faltam peças: precisa de %d (tem %d).", n, lj.stock);
		shop_say(t);
		return false;
	}
	lj_work_who = who;
	lj_work_total = lj_work_t = (5 + 3 * n) * 60;
	sfx_play(SFX_PICK);
	return true;
}

static void lj_act(void)
{
    if (lj_tab == T_FINANCE) {
        shop_say("Relatório financeiro atualizado.");
    } else if (lj_tab == T_COMPUTERS) {
        const int bit = 1 << lj_sel;
        if (lj.computers & bit) shop_say("Este computador já está instalado.");
        else if (shop_spend(lj_pc[lj_sel].price)) { lj.computers |= bit; loja_save(); sfx_play(SFX_DROP); shop_say("Computador instalado e conectado à loja."); }
    } else if (lj_tab == T_STAFF) {
        if (lj.staff[lj_sel] >= 4) shop_say("Limite de quatro funcionários por função.");
        else if (lj_staff_total() >= lj.tier) shop_say("Aumente o tamanho da loja para contratar mais funcionários.");
        else if (shop_spend(lj_role[lj_sel].price)) { lj.staff[lj_sel]++; loja_save(); sfx_play(SFX_DROP); shop_say("Funcionário contratado! O salário será descontado automaticamente."); }
    } else if (lj_tab == T_SHOWCASE) {
        lj_model_set(lj_sel, !lj_model_on(lj_sel)); loja_save(); sfx_play(SFX_PICK);
        shop_say(lj_model_on(lj_sel) ? "Modelo adicionado à vitrine." : "Modelo retirado da vitrine.");
    } else if (lj_tab == T_EXPAND) {
        if (lj.tier >= 5) shop_say("Sua loja já é uma superloja.");
        else if (!lj_can_expand()) shop_say("Atenda mais clientes para liberar a expansão.");
        else if (shop_spend(lj_tier[lj.tier - 1].price)) {
            lj.tier++;
            if (lj.tier >= 5) lj_tab = T_STAFF;
            loja_save(); sfx_play(SFX_DROP); shop_say("Expansão concluída! Novas vagas e espaço liberados.");
        }
    } else if (lj_tab == T_EQUIP) {
		if (lj.equip >> lj_sel & 1) {
			shop_say("Você já comprou esse item.");
		} else if (shop_spend(lj_item[lj_sel].price)) {
			lj.equip |= 1 << lj_sel;
			loja_save();
			sfx_play(SFX_DROP);
			if (lj.equip == LJ_ALL)
				shop_say("Barraquinha equipada! Agora, os documentos.");
		}
	} else if (lj_tab == T_DOCS) {
		if (lj.docs >> lj_sel & 1) {
			shop_say("Esse documento já foi aprovado.");
		} else if (lj.pend && lj_sel == lj.doc_cur) {
			if (shop_spend(LJ_PEND_FEE)) {
				lj.pend = 0;
				lj.docs |= 1 << lj.doc_cur;
				lj.doc_cur = -1;
				loja_save();
				sfx_play(SFX_PICK);
				shop_say(lj.docs == LJ_DOC_ALL ? "Pendência paga! A barraquinha está ABERTA." : "Pendência resolvida. Documento aprovado!");
			}
		} else if (lj.doc_cur >= 0) {
			shop_say(lj_sel == lj.doc_cur ? "Em análise, aguarde." : "Só um documento por vez.");
		} else if ((lj.docs & ((1 << lj_sel) - 1)) != (1 << lj_sel) - 1) {
			shop_say("Antes você precisa do documento anterior.");
		} else if (shop_spend(lj_doc[lj_sel].fee)) {
			lj.doc_cur = lj_sel;
			lj.doc_t = lj_doc[lj_sel].secs * 60;
			loja_save();
			sfx_play(SFX_DROP);
			shop_say("Taxa paga. Documento em análise.");
		}
	} else if (lj_tab == T_ATEND) {
		LjCust *const c = &lj_q[lj_sel];
		if (!c->kind) {
			shop_say("Nenhum cliente neste lugar.");
		} else if (c->kind == 1) {
			if (!(lj_work_t > 0 && lj_work_who == lj_sel))
				lj_start_work(lj_sel, shop_fault_parts(c->fault));
		} else if (lj.nused >= LJ_USED) {
			shop_say("Estoque de usados cheio.");
		} else if (shop_spend(c->pay)) {
			lj.used[lj.nused++] = (LjUsed){ c->item, c->fault, 0 };
			c->kind = 0;
			loja_save();
			sfx_play(SFX_DROP);
			shop_say("Comprado! Conserte no Estoque para revender.");
		}
	} else if (lj_sel == 0) {
		if (lj.stock > 9999 - LJ_PACK) {
			shop_say("Estoque no limite. Use algumas peças antes de comprar mais.");
		} else if (shop_spend(LJ_PACK_PRICE)) {
			lj.stock += LJ_PACK;
			loja_save();
			sfx_play(SFX_DROP);
		}
	} else if (lj.used[lj_sel - 1].fixed) {
		shop_say("Já consertado: vende sozinho em instantes.");
	} else if (!(lj_work_t > 0 && lj_work_who == LJ_Q + lj_sel - 1)) {
		lj_start_work(LJ_Q + lj_sel - 1, shop_fault_parts(lj.used[lj_sel - 1].fault));
	}
}

// Painel (A na placa ou na barraquinha). true = fechar.
static bool loja_panel(const RoomPad *p)
{
	if (p->menu)
		return true;
	if (!lj.land) {
		if (p->a && shop_spend(LOJA_PRECO)) {
            lj.land = 1;
            lj.tier = 1;
            loja_save();
			sfx_play(SFX_DROP);
			shop_say("Terreno comprado! Agora equipe a barraquinha.");
			loja_open();
		}
		return false;
	}
	if (p->left || p->right) {
        static const int order[LJ_TABS] = { T_ATEND, T_STOCK, T_DOCS, T_EQUIP, T_COMPUTERS, T_FINANCE, T_STAFF, T_SHOWCASE, T_EXPAND };
        int pos = 0;
        for (int i = 0; i < LJ_TABS; i++)
			if (order[i] == lj_tab)
				pos = i;
        for (int k = 1; k <= LJ_TABS; k++) {
            const int t = order[(pos + (p->right ? k : LJ_TABS - k) + LJ_TABS) % LJ_TABS];
			if (lj_avail(t)) {
				lj_tab = t;
				lj_sel = 0;
				break;
			}
		}
	}
	const int n = lj_rows();
	lj_sel = (lj_sel + (p->down ? 1 : 0) - (p->up ? 1 : 0) + n) % n;
	if (lj_sel >= n)
		lj_sel = 0;
	if (p->y && lj_tab == T_ATEND && lj_q[lj_sel].kind && !(lj_work_t > 0 && lj_work_who == lj_sel)) {
		lj_q[lj_sel].kind = 0;
		shop_say("Cliente dispensado.");
	}
	if (p->a)
		lj_act();
	if (lj_sel >= lj_rows())
		lj_sel = 0;
	return false;
}

// ---- desenho no mundo ----
typedef struct { float x0, y0, z0, x1, y1, z1; uint32_t c; } LjBox;
static LjBox lj_b[384]; // v58: era 256 (a decoração nova usa mais caixas)
static int lj_n;

static void lj_add(float x0, float y0, float z0, float x1, float y1, float z1, uint32_t c)
{
	if (lj_n < (int)(sizeof lj_b / sizeof lj_b[0]))
		lj_b[lj_n++] = (LjBox){ x0, y0, z0, x1, y1, z1, c };
}

static void lj_fence(float ax, float az, float bx, float bz) // cerca reta de (a) até (b), postes a cada ~2 m
{
	const float len = fabsf(bx - ax) + fabsf(bz - az);
	const int n = (int)(len / 2.0f) + 1;
	for (int i = 0; i <= n; i++) {
		const float t = (float)i / (float)n, x = ax + (bx - ax) * t, z = az + (bz - az) * t;
		lj_add(x - 0.06f, 0.0f, z - 0.06f, x + 0.06f, 1.1f, z + 0.06f, 0xFF7A5A36);
	}
	for (int k = 0; k < 2; k++) {
		const float y = 0.45f + 0.4f * (float)k;
		lj_add(fminf(ax, bx) - 0.03f, y, fminf(az, bz) - 0.03f, fmaxf(ax, bx) + 0.03f, y + 0.08f, fmaxf(az, bz) + 0.03f, 0xFF8E6C42);
	}
}

static void lj_build(void)
{
	lj_n = 0;
	if (!lj.land) { // terreno à venda: placa vermelha e 4 estacas
		lj_add(LOJA_PLACA_X - 0.05f, 0.0f, LOJA_PLACA_Z - 0.05f, LOJA_PLACA_X + 0.05f, 1.6f, LOJA_PLACA_Z + 0.05f, 0xFF6A4A2A);
		lj_add(LOJA_PLACA_X - 0.7f, 1.0f, LOJA_PLACA_Z - 0.08f, LOJA_PLACA_X + 0.7f, 1.7f, LOJA_PLACA_Z + 0.08f, 0xFFD03030);
		lj_add(LOJA_PLACA_X - 0.6f, 1.15f, LOJA_PLACA_Z - 0.1f, LOJA_PLACA_X + 0.6f, 1.25f, LOJA_PLACA_Z + 0.1f, 0xFFF4F4F4);
		const float sx[2] = { LOJA_X0, LOJA_X1 }, sz[2] = { LOJA_Z0, LOJA_Z1 };
		for (int i = 0; i < 4; i++)
			lj_add(sx[i & 1] - 0.05f, 0.0f, sz[i >> 1] - 0.05f, sx[i & 1] + 0.05f, 0.8f, sz[i >> 1] + 0.05f, 0xFFE8D060);
		return;
	}
	lj_fence(LOJA_X0, LOJA_Z0, LOJA_X0, LOJA_Z1);
	lj_fence(LOJA_X1, LOJA_Z0, LOJA_X1, LOJA_Z1);
	lj_fence(LOJA_X0, LOJA_Z1, LOJA_X1, LOJA_Z1);
	const float tx0 = LOJA_T_X0, tx1 = LOJA_T_X1, tz0 = LOJA_T_Z0, tz1 = LOJA_T_Z1;
	const float pxs[2] = { tx0 - 0.2f, tx1 + 0.2f }, pzs[2] = { tz0 - 0.5f, tz1 + 0.7f };
	for (int i = 0; i < 4; i++) // 4 postes de madeira: a "barraquinha" começa só com a estrutura
		lj_add(pxs[i & 1] - 0.05f, 0.0f, pzs[i >> 1] - 0.05f, pxs[i & 1] + 0.05f, 2.3f, pzs[i >> 1] + 0.05f, 0xFF8A6A40);
	{ // v58: acabamento da frente da loja: lajotas até a barraca, vasos, lousa de preços e luzinhas
		const float cxm = (tx0 + tx1) * 0.5f;
		for (int i = 0; i < 5; i++)
			lj_add(cxm - 0.4f, 0.0f, LOJA_Z0 + 0.5f + 1.1f * (float)i, cxm + 0.4f, 0.02f, LOJA_Z0 + 1.2f + 1.1f * (float)i, (i & 1) ? 0xFFB4B0A4 : 0xFFA09C90);
		lj_add(LOJA_X0 + 0.25f, 0.0f, LOJA_Z0 + 0.3f, LOJA_X0 + 0.65f, 0.4f, LOJA_Z0 + 0.7f, 0xFFB5623A); // vaso
		lj_add(LOJA_X0 + 0.3f, 0.4f, LOJA_Z0 + 0.35f, LOJA_X0 + 0.6f, 0.75f, LOJA_Z0 + 0.65f, 0xFF3A8A3C);
		lj_add(LOJA_X1 - 0.65f, 0.0f, LOJA_Z0 + 0.3f, LOJA_X1 - 0.25f, 0.4f, LOJA_Z0 + 0.7f, 0xFFB5623A);
		lj_add(LOJA_X1 - 0.6f, 0.4f, LOJA_Z0 + 0.35f, LOJA_X1 - 0.3f, 0.75f, LOJA_Z0 + 0.65f, 0xFFE0506A);
		lj_add(tx1 + 0.6f, 0.0f, tz0 - 0.9f, tx1 + 1.3f, 0.06f, tz0 - 0.5f, 0xFF5A4630); // lousa: pé, quadro e giz
		lj_add(tx1 + 0.65f, 0.06f, tz0 - 0.75f, tx1 + 0.7f, 0.95f, tz0 - 0.65f, 0xFF5A4630);
		lj_add(tx1 + 1.2f, 0.06f, tz0 - 0.75f, tx1 + 1.25f, 0.95f, tz0 - 0.65f, 0xFF5A4630);
		lj_add(tx1 + 0.7f, 0.35f, tz0 - 0.8f, tx1 + 1.2f, 0.95f, tz0 - 0.62f, 0xFF24382C);
		lj_add(tx1 + 0.78f, 0.7f, tz0 - 0.82f, tx1 + 1.12f, 0.74f, tz0 - 0.8f, 0xFFF0F0E8);
		lj_add(tx1 + 0.78f, 0.55f, tz0 - 0.82f, tx1 + 1.0f, 0.59f, tz0 - 0.8f, 0xFFFFD35A);
		for (int i = 0; i < 7; i++) // luzinhas entre os postes da frente
			lj_add(pxs[0] + (pxs[1] - pxs[0]) * (float)(i + 1) / 8.0f - 0.04f, 2.12f - 0.05f * (float)(i & 1), pzs[0] - 0.04f,
				pxs[0] + (pxs[1] - pxs[0]) * (float)(i + 1) / 8.0f + 0.04f, 2.2f - 0.05f * (float)(i & 1), pzs[0] + 0.04f, night ? 0xFFFFF0A0 : 0xFFE8D890);
	}
	if (lj.equip & 1) { // mesa
		lj_add(tx0 + 0.04f, 0.1f, tz0 - 0.04f, tx1 - 0.04f, 0.8f, tz0 + 0.02f, 0xFF8A6A42); // frente de madeira do balcão
		lj_add(tx0 - 0.04f, 0.86f, tz0 - 0.05f, tx1 + 0.04f, 0.9f, tz1 + 0.05f, 0xFFD8BC8C); // tampo mais grosso
		lj_add(tx0, 0.80f, tz0, tx1, 0.86f, tz1, 0xFFC8A878);
		for (int i = 0; i < 4; i++)
			lj_add((i & 1 ? tx1 - 0.1f : tx0 + 0.04f), 0.0f, (i & 2 ? tz1 - 0.1f : tz0 + 0.04f), (i & 1 ? tx1 - 0.04f : tx0 + 0.1f), 0.80f,
				(i & 2 ? tz1 - 0.04f : tz0 + 0.1f), 0xFF6A5236);
	}
	if (lj.equip & 2) { // toldo listrado
		const int ns = 8;
		for (int i = 0; i < ns; i++) {
			const float a = pxs[0] - 0.15f + (pxs[1] - pxs[0] + 0.3f) * (float)i / (float)ns, b = pxs[0] - 0.15f + (pxs[1] - pxs[0] + 0.3f) * (float)(i + 1) / (float)ns;
			lj_add(a, 2.3f, pzs[0] - 0.3f, b, 2.37f, pzs[1] + 0.3f, (i & 1) ? 0xFFF0F0F0 : 0xFFD03A2E);
		}
	}
	if (lj.equip & 4) // kit de ferramentas (caixa vermelha com alça)
		lj_add(tx0 + 0.15f, 0.86f, tz0 + 0.2f, tx0 + 0.65f, 1.02f, tz0 + 0.55f, 0xFFC02828), lj_add(tx0 + 0.3f, 1.02f, tz0 + 0.3f, tx0 + 0.5f, 1.07f, tz0 + 0.45f, 0xFF404040);
	if (lj.equip & 8) { // ferro de solda no suporte
		lj_add(tx0 + 1.0f, 0.86f, tz0 + 0.2f, tx0 + 1.3f, 0.92f, tz0 + 0.5f, 0xFF3A3A44);
		lj_add(tx0 + 1.1f, 0.92f, tz0 + 0.3f, tx0 + 1.2f, 1.1f, tz0 + 0.4f, 0xFF9AA0A8);
		lj_add(tx0 + 1.13f, 1.1f, tz0 + 0.33f, tx0 + 1.17f, 1.16f, tz0 + 0.37f, 0xFFFF7A30);
	}
	if (lj.equip & 16) { // caixas de peças atrás da mesa
		lj_add(tx0 + 0.1f, 0.0f, tz1 + 0.15f, tx0 + 0.8f, 0.5f, tz1 + 0.75f, 0xFFB8905A);
		lj_add(tx0 + 0.9f, 0.0f, tz1 + 0.15f, tx0 + 1.5f, 0.38f, tz1 + 0.7f, 0xFFA88050);
		lj_add(tx0 + 0.2f, 0.5f, tz1 + 0.25f, tx0 + 0.6f, 0.8f, tz1 + 0.65f, 0xFFC8A06A);
	}
	if (lj.equip & 32) // lâmpada pendurada
		lj_add((tx0 + tx1) * 0.5f - 0.08f, 2.05f, (tz0 + tz1) * 0.5f - 0.08f, (tx0 + tx1) * 0.5f + 0.08f, 2.3f, (tz0 + tz1) * 0.5f + 0.08f, night ? 0xFFFFF0A0 : 0xFFE8E0C0);
    /* A loja cresce visualmente por estágio dentro do terreno adquirido. */
    if (lj.tier >= 2) { /* quiosque: cobertura rígida e balcão maior */
        lj_add(LOJA_X0 + 0.7f, 2.35f, LOJA_Z1 - 2.0f, LOJA_X1 - 0.7f, 2.48f, LOJA_Z1 - 0.7f, 0xFF9B7548);
        lj_add(LOJA_X0 + 0.7f, 0.0f, LOJA_Z1 - 2.0f, LOJA_X0 + 0.82f, 2.4f, LOJA_Z1 - 0.7f, 0xFF795B3A);
        lj_add(LOJA_X1 - 0.82f, 0.0f, LOJA_Z1 - 2.0f, LOJA_X1 - 0.7f, 2.4f, LOJA_Z1 - 0.7f, 0xFF795B3A);
    }
    if (lj.tier >= 3) { /* lojinha: paredes traseira e laterais */
        lj_add(LOJA_X0 + 0.75f, 0.0f, LOJA_Z1 - 0.82f, LOJA_X1 - 0.75f, 2.45f, LOJA_Z1 - 0.68f, 0xFFB7A58B);
        lj_add(LOJA_X0 + 0.72f, 0.0f, LOJA_Z1 - 2.0f, LOJA_X0 + 0.86f, 2.45f, LOJA_Z1 - 0.68f, 0xFF9A8872);
        lj_add(LOJA_X1 - 0.86f, 0.0f, LOJA_Z1 - 2.0f, LOJA_X1 - 0.72f, 2.45f, LOJA_Z1 - 0.68f, 0xFF9A8872);
    }
    if (lj.tier >= 4) { /* loja: vitrine frontal iluminada */
        lj_add(LOJA_X0 + 1.0f, 1.0f, LOJA_Z1 - 0.62f, LOJA_X0 + 2.6f, 2.0f, LOJA_Z1 - 0.54f, 0xFF5BA6C8);
        lj_add(LOJA_X1 - 2.6f, 1.0f, LOJA_Z1 - 0.62f, LOJA_X1 - 1.0f, 2.0f, LOJA_Z1 - 0.54f, 0xFF5BA6C8);
    }
    if (lj.tier >= 5) { /* superloja: fachada e letreiro */
        lj_add(LOJA_X0 + 1.0f, 2.55f, LOJA_Z1 - 0.78f, LOJA_X1 - 1.0f, 3.15f, LOJA_Z1 - 0.58f, 0xFF2456A0);
        lj_add(LOJA_X0 + 1.3f, 2.72f, LOJA_Z1 - 0.82f, LOJA_X1 - 1.3f, 2.80f, LOJA_Z1 - 0.80f, 0xFFFFD35A);
    }
    /* Equipamentos físicos: cada estação tem posição e colisão independentes. */
    for (int pc = 0; pc < LJ_COMPUTERS; pc++) if (lj.computers & (1 << pc)) {
        const float x = tx0 + 0.25f + (float)pc * 0.72f, z = tz1 + 1.05f;
        lj_add(x - 0.28f, 0.78f, z - 0.22f, x + 0.28f, 0.88f, z + 0.22f, 0xFF654A32);
        lj_add(x - 0.20f, 0.90f, z - 0.16f, x + 0.20f, 1.28f, z - 0.10f, 0xFF20252E);
        lj_add(x - 0.17f, 0.94f, z - 0.18f, x + 0.17f, 1.23f, z - 0.17f, (pc == 2 && lj_model_count() ? 0xFF39A8D8 : 0xFF3A754A));
        lj_add(x - 0.12f, 0.89f, z + 0.02f, x + 0.12f, 0.92f, z + 0.18f, 0xFF30343A);
    }
    /* Vitrine 3D: até oito modelos selecionados usam a geometria real do acervo de 65. */
    if (lj.computers & 4) {
        int shown = 0;
        for (int mi = 0; mi < 65 && shown < 8; mi++) if (lj_model_on(mi)) {
            const Model *m = &model[mi];
            const float x = tx0 + 0.25f + (float)(shown % 4) * 0.50f;
            const float z = tz0 - 0.28f + (float)(shown / 4) * 0.38f;
            const float hx = 0.005f * (float)m->w, hz = 0.005f * (float)m->d;
            const float base_y = 0.90f, body_h = 0.010f + 0.003f * (float)m->h;
            /* base de exposição, sombra e carcaça dão volume sem trocar a identidade de cada modelo */
            lj_add(x - hx - 0.025f, 0.88f, z - hz - 0.025f, x + hx + 0.025f, 0.90f, z + hz + 0.025f, 0xFF303640);
            lj_add(x - hx, base_y - 0.002f, z - hz, x + hx, base_y, z + hz, 0xFF101820);
            lj_add(x - hx, base_y, z - hz, x + hx, base_y + body_h, z + hz, mpal[m->c]);
            for (int bi = 0; bi < 9 && m->bit[bi].w; bi++) {
                const MBit *mb = &m->bit[bi];
                const float bx = x - 0.005f * (float)mb->x, bz = z + 0.005f * (float)mb->z;
                const float bw = 0.005f * (float)mb->w, bd = 0.005f * (float)mb->d;
                const uint32_t color = mb->c == S ? 0xFF50C8FF : mpal[mb->c];
                lj_add(bx - bw, base_y + body_h, bz - bd, bx + bw, base_y + body_h + 0.0025f, bz + bd, color);
                if (mb->c == S) /* reflexo fino sobre o vidro/tela */
                    lj_add(bx - bw * 0.65f, base_y + body_h + 0.0026f, bz - bd * 0.72f,
                        bx - bw * 0.42f, base_y + body_h + 0.0032f, bz + bd * 0.72f, 0xFFDAF4FF);
            }
            shown++;
        }
    }
    /* Funcionários: personagens simples persistentes por função, sem compartilhar estado. */
    for (int st = 0; st < LJ_STAFF; st++) for (int k = 0; k < lj.staff[st]; k++) {
        const float x = tx0 + 0.35f + (float)st * 0.42f + (float)k * 0.18f, z = tz1 + 1.75f + (float)(k % 2) * 0.24f;
        const uint32_t c = st == 0 ? 0xFF3D78C8 : st == 1 ? 0xFF3E9A58 : st == 2 ? 0xFFB58A42 : 0xFF8A55B8;
        lj_add(x - 0.10f, 0.0f, z - 0.08f, x + 0.10f, 0.62f, z + 0.08f, c);
        lj_add(x - 0.09f, 0.64f, z - 0.08f, x + 0.09f, 0.84f, z + 0.08f, 0xFFD8A880);
    }
    if (loja_aberta()) {
        lj_add(pxs[0] - 0.05f, 2.3f, pzs[0] - 0.05f, pxs[0] + 0.45f, 2.55f, pzs[0] + 0.05f, 0xFF3FD050); // bandeira "aberto"
		for (int i = 0; i < LJ_Q; i++) {
			if (!lj_q[i].kind)
				continue;
			const float x = (tx0 + tx1) * 0.5f + (float)(i - 1) * 0.8f, z = tz0 - 1.0f;
			lj_add(x - 0.15f, 0.0f, z - 0.1f, x + 0.15f, 0.5f, z + 0.1f, 0xFF30343C);
			lj_add(x - 0.19f, 0.5f, z - 0.12f, x + 0.19f, 1.0f, z + 0.12f, lj_q[i].kind == 1 ? 0xFF3A70D0 : 0xFF40B060);
			lj_add(x - 0.11f, 1.02f, z - 0.11f, x + 0.11f, 1.26f, z + 0.11f, 0xFFD8A880);
		}
	}
	if (lj.equip & 64) { // placa azul em cima, de frente para o norte
		lj_add(tx0 - 0.1f, 2.45f, pzs[0] - 0.35f, tx1 + 0.1f, 2.95f, pzs[0] - 0.27f, 0xFF2858B8);
		lj_add(tx0 + 0.1f, 2.58f, pzs[0] - 0.4f, tx1 - 0.1f, 2.64f, pzs[0] - 0.3f, 0xFFF4F4F4);
		lj_add(tx0 + 0.1f, 2.74f, pzs[0] - 0.4f, tx1 - 0.1f, 2.80f, pzs[0] - 0.3f, 0xFFFFD35A);
	}
}

static void loja_draw(void)
{
	if (!lj.offer)
		return;
	const float cx = (LOJA_X0 + LOJA_X1) * 0.5f, cz = (LOJA_Z0 + LOJA_Z1) * 0.5f;
	if (fabsf(cx - rm.ex) > 45.0f || fabsf(cz - rm.ez) > 45.0f)
		return;
	const uint32_t g = lj.land ? (night ? 0xFF3E3426 : 0xFF8C7A5A) : (night ? 0xFF2C3220 : 0xFF6E7A3C);
	quad((V3){ LOJA_X1, 0.003f, LOJA_Z0 }, (V3){ LOJA_X0, 0.003f, LOJA_Z0 }, (V3){ LOJA_X0, 0.003f, LOJA_Z1 }, (V3){ LOJA_X1, 0.003f, LOJA_Z1 }, g, -1.0f);
	lj_build();
	float dd[sizeof lj_b / sizeof lj_b[0]];
	int ord[sizeof lj_b / sizeof lj_b[0]];
	for (int i = 0; i < lj_n; i++) {
		const float dx = (lj_b[i].x0 + lj_b[i].x1) * 0.5f - rm.ex, dz = (lj_b[i].z0 + lj_b[i].z1) * 0.5f - rm.ez;
		ord[i] = i;
		dd[i] = dx * dx + dz * dz;
	}
	for (int i = 1; i < lj_n; i++) { // do mais longe ao mais perto (sem z-buffer)
		const int o = ord[i];
		int j = i - 1;
		while (j >= 0 && dd[ord[j]] < dd[o])
			ord[j + 1] = ord[j], j--;
		ord[j + 1] = o;
	}
	for (int i = 0; i < lj_n; i++) {
		const LjBox *b = &lj_b[ord[i]];
		box(b->x0, b->y0, b->z0, b->x1, b->y1, b->z1, b->c, 1);
	}
}

// ---- telas ----
static void loja_minimap(float mx, float my, float s)
{
	if (lj.offer)
		ui_rect(mx + (LOJA_X0 - WORLD_XMIN) * s, my + (WORLD_ZMAX - LOJA_Z1) * s, (LOJA_X1 - LOJA_X0) * s, (LOJA_Z1 - LOJA_Z0) * s, lj.land ? 0xFFE0A040 : 0xFFD03030);
}

static void loja_prompt(float w, float h)
{
	if (!lj_aim)
		return;
	char t[96];
	ui_rect(w * 0.5f - 270, h * 0.70f, 540, 62, 0xB0000000);
	ui_rect(w * 0.5f - 270, h * 0.70f, 540, 2, lj.land ? 0xFFE0A040 : 0xFFD03030);
    if (!lj.land) {
        snprintf(t, sizeof t, "Terreno à venda");
    } else if (lj_aim >= 3) {
        snprintf(t, sizeof t, "%s", lj_pc[lj_aim - 3].name);
    } else if (loja_aberta()) {
		int n = 0;
		for (int i = 0; i < LJ_Q; i++)
			n += lj_q[i].kind != 0;
		snprintf(t, sizeof t, "Sua barraquinha - ABERTA - %d cliente(s)", n);
	} else {
		snprintf(t, sizeof t, loja_ready() ? "Sua barraquinha - falta a burocracia" : "Sua barraquinha - falta equipar");
	}
	ui_text_center(w * 0.5f, h * 0.70f + 12, 1, 0xFFFFFFFF, t);
    ui_text_center(w * 0.5f, h * 0.70f + 36, 1, 0xFFFFE070, lj.land ? "A  Interagir" : "A  Ver o terreno");
}

static void lj_clock(char *out, int n, int frames) { snprintf(out, (size_t)n, "%d:%02d", frames / 3600, frames / 60 % 60); }

static void loja_panel_draw(float w, float h)
{
	char t[160], b[48];
	const float pw = 900, px = w * 0.5f - pw * 0.5f, py = h * 0.08f;
	if (!lj.land) {
		ui_rect(px, py, pw, 230, 0xE0000000);
		ui_rect(px, py, pw, 3, 0xFFD03030);
		ui_text(px + 16, py + 14, 1, 0xFFFFD35A, "TERRENO À VENDA");
		ui_text(px + 16, py + 50, 1, 0xFFFFFFFF, "Terreno de 9,5 x 12 m, no fim do bairro, entre as duas ruas.");
		ui_text(px + 16, py + 78, 1, 0xFFC8D0DC, "Comece com uma barraquinha e cresça até uma super loja.");
		snprintf(t, sizeof t, "Preço: R$ %d", LOJA_PRECO);
		ui_text(px + 16, py + 120, 1, 0xFFFFE070, t);
		snprintf(t, sizeof t, "Seu dinheiro: R$ %d", shop_money());
		ui_text(px + 16, py + 150, 1, shop_money() >= LOJA_PRECO ? 0xFF8BEA6A : 0xFFFF8A70, t);
		ui_text(px + 16, py + 194, 1, 0xFF9AA4B4, "A  comprar o terreno    B  fechar");
		return;
	}
    static const char *const tname[LJ_TABS] = { "ATENDIMENTO", "ESTOQUE", "DOCUMENTOS", "EQUIPAMENTO", "COMPUTADORES", "FINANCEIRO", "FUNCIONÁRIOS", "VITRINE", "EXPANSÃO" };
	const int n = lj_rows(), vis = n < 8 ? n : 8;
	const float ph = 150.0f + 30.0f * (float)vis;
	ui_rect(px, py, pw, ph, 0xE0000000);
	ui_rect(px, py, pw, 3, 0xFFE0A040);
	float tx = px + 16;
    for (int i = 0; i < LJ_TABS; i++) {
        if (!lj_avail(i)) continue;
        snprintf(t, sizeof t, i == lj_tab ? "[ %s ]" : "  %s  ", tname[i]);
		ui_text(tx, py + 14, 1, i == lj_tab ? 0xFFFFD35A : 0xFF707884, t);
		tx += ui_text_width(1, t) + 12;
	}
	snprintf(t, sizeof t, "R$ %d", shop_money());
	ui_text(px + pw - 16 - ui_text_width(1, t), py + 14, 1, 0xFFFFE070, t);
	const int top = n <= 8 ? 0 : (lj_sel < 4 ? 0 : (lj_sel > n - 5 ? n - 8 : lj_sel - 4));
	const char *info = "";
	char infobuf[160];
	for (int k = 0; k < vis; k++) {
		const int i = top + k;
		const float ry = py + 50.0f + 30.0f * (float)k;
		uint32_t col = i == lj_sel ? 0xFFFFFFFF : 0xFFC8D0DC, pc = 0xFFFFE070;
		t[0] = b[0] = 0;
		if (lj_tab == T_EQUIP) {
			const bool own = lj.equip >> i & 1;
			snprintf(t, sizeof t, "%s", lj_item[i].name);
			snprintf(b, sizeof b, own ? "COMPRADO" : "R$ %d", lj_item[i].price);
			if (own)
				col = pc = 0xFF8BEA6A;
			if (i == lj_sel)
				info = lj_item[i].info;
		} else if (lj_tab == T_DOCS) {
			snprintf(t, sizeof t, "%d. %s", i + 1, lj_doc[i].name);
			if (lj.docs >> i & 1)
				snprintf(b, sizeof b, "APROVADO"), col = pc = 0xFF8BEA6A;
			else if (lj.pend && i == lj.doc_cur)
				snprintf(b, sizeof b, "PENDÊNCIA R$ %d", LJ_PEND_FEE), pc = 0xFFFF8A70;
			else if (i == lj.doc_cur)
				lj_clock(b, (int)sizeof b, lj.doc_t), pc = 0xFF8AB4FF, snprintf(t + strlen(t), sizeof t - strlen(t), "  (em análise)");
			else
				snprintf(b, sizeof b, "R$ %d  %ds", lj_doc[i].fee, lj_doc[i].secs);
			if (i == lj_sel)
				info = lj_doc[i].info;
        } else if (lj_tab == T_COMPUTERS) {
            const bool own = (lj.computers >> i) & 1;
            snprintf(t, sizeof t, "%s", lj_pc[i].name);
            snprintf(b, sizeof b, own ? "INSTALADO" : "R$ %d", lj_pc[i].price);
            if (own) col = pc = 0xFF8BEA6A;
            if (i == lj_sel) info = lj_pc[i].info;
        } else if (lj_tab == T_FINANCE) {
            snprintf(t, sizeof t, "Resumo financeiro da loja");
            snprintf(b, sizeof b, "Caixa R$ %d", shop_money());
            if (i == lj_sel) info = "Receita acumulada, atendimentos e folha salarial aparecem no rodapé deste painel.";
        } else if (lj_tab == T_STAFF) {
            snprintf(t, sizeof t, "%s (%d contratado(s))", lj_role[i].name, lj.staff[i]);
            snprintf(b, sizeof b, "R$ %d/turno  |  contratar R$ %d", lj_role[i].wage, lj_role[i].price);
            if (i == lj_sel) info = lj_role[i].info;
        } else if (lj_tab == T_SHOWCASE) {
            snprintf(t, sizeof t, "%02d  %s", i + 1, shop_cat_name(i));
            snprintf(b, sizeof b, lj_model_on(i) ? "NA VITRINE" : "FORA DA VITRINE");
            if (lj_model_on(i)) col = pc = 0xFF8BEA6A;
            if (i == lj_sel) info = "A alterna o modelo. Até 8 aparelhos selecionados aparecem fisicamente na vitrine.";
        } else if (lj_tab == T_EXPAND) {
            snprintf(t, sizeof t, "Próxima expansão: %s", lj_tier[lj.tier - 1].name);
            snprintf(b, sizeof b, "R$ %d | %d atendimentos", lj_tier[lj.tier - 1].price, lj_tier[lj.tier - 1].served);
            if (i == lj_sel) info = "A expansão libera capacidade para contratar funcionários.";
        } else if (lj_tab == T_ATEND) {
			const LjCust *c = &lj_q[i];
			if (!c->kind) {
				snprintf(t, sizeof t, "(vazio)");
				col = 0xFF707884;
			} else {
				snprintf(t, sizeof t, "%s - %s: %s", c->kind == 1 ? "CONSERTAR" : "COMPRAR USADO", shop_cat_name(c->item), shop_fault_text(c->fault));
				if (lj_work_t > 0 && lj_work_who == i)
					snprintf(b, sizeof b, "consertando %d%%", 100 - lj_work_t * 100 / lj_work_total), pc = 0xFF8AB4FF;
				else
					snprintf(b, sizeof b, c->kind == 1 ? "+R$ %d" : "paga R$ %d", c->pay), pc = c->kind == 1 ? 0xFF8BEA6A : 0xFFFFE070;
				if (i == lj_sel) {
					snprintf(infobuf, sizeof infobuf, "Peças necessárias: %d    Paciência: %ds", lj_need(shop_fault_parts(c->fault)), c->wait / 60);
					info = infobuf;
				}
			}
		} else if (i == 0) {
			snprintf(t, sizeof t, "Comprar %d peças (estoque: %d)", LJ_PACK, lj.stock);
			snprintf(b, sizeof b, "R$ %d", LJ_PACK_PRICE);
			if (i == lj_sel)
				info = "Peças genéricas para todos os consertos.";
		} else {
			const LjUsed *u = &lj.used[i - 1];
			snprintf(t, sizeof t, "%s - %s", shop_cat_name(u->item), u->fixed ? "consertado, à venda" : shop_fault_text(u->fault));
			if (u->fixed)
				snprintf(b, sizeof b, "R$ %d", shop_cat_value(u->item) * 92 / 100), col = pc = 0xFF8BEA6A;
			else if (lj_work_t > 0 && lj_work_who == LJ_Q + i - 1)
				snprintf(b, sizeof b, "consertando %d%%", 100 - lj_work_t * 100 / lj_work_total), pc = 0xFF8AB4FF;
			else
				snprintf(b, sizeof b, "%d peça(s)", lj_need(shop_fault_parts(u->fault)));
		}
		if (i == lj_sel)
			ui_rect(px + 8, ry - 4, pw - 16, 28, 0x50FFD35A);
		ui_text(px + 16, ry, 1, col, t);
		ui_text(px + pw - 16 - ui_text_width(1, b), ry, 1, pc, b);
	}
	const float fy = py + ph - 78;
	ui_text(px + 16, fy, 1, 0xFFB8C0CC, info);
    if (lj_tab == T_EQUIP)
        ui_text(px + 16, fy + 26, 1, loja_ready() ? 0xFF8BEA6A : 0xFF9AA4B4, loja_ready() ? "Barraquinha equipada! Vá em DOCUMENTOS." : "Compre tudo para poder pedir os documentos.");
    else if (lj_tab == T_DOCS)
        ui_text(px + 16, fy + 26, 1, loja_aberta() ? 0xFF8BEA6A : 0xFF9AA4B4, loja_aberta() ? "Tudo aprovado: a loja está aberta." : "Em ordem, um por vez. O prazo só corre com o quarto aberto.");
    else {
        int wage = 0;
        for (int i = 0; i < LJ_STAFF; i++) wage += lj.staff[i] * lj_role[i].wage;
        snprintf(t, sizeof t, "Peças: %d  |  Atendidos: %d  |  Receita acumulada: R$ %d", lj.stock, lj.served, lj.earned);
        ui_text(px + 16, fy + 26, 1, 0xFF9AA4B4, t);
        snprintf(t, sizeof t, "PCs: %d/3  |  Equipe: %d  |  Folha/min: R$ %d  |  Vitrine: %d/65  |  Estágio: %d/5",
            __builtin_popcount((unsigned)lj.computers), lj_staff_total(), wage, lj_model_count(), lj.tier);
        ui_text(px + 16, fy + 48, 1, 0xFF9AA4B4, t);
    }
    ui_text(px + 16, fy + 70, 1, 0xFF9AA4B4, lj_tab == T_ATEND ? "Cima/Baixo    Esq/Dir aba    A atender    Y dispensar    B fecha" : "Cima/Baixo    Esq/Dir aba    A escolhe/alternar    B fecha");
}

#endif
