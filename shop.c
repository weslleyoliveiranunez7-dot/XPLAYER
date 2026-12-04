#include "shop.h"
#include "sfx.h"
#include "ui.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#ifndef SHOP_PATH
#define SHOP_PATH "game:/oficina.dat"
#endif
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define FPS 60
#define ADS 5
#define SLOTS 6
#define FEED 7

// Acervo: nome, categoria, nível (1 a 3), valor consertado.
static const struct { const char *name, *cat; int tier, value; } item[] = {
	{ "Nokia 3310", "Celular", 1, 140 }, { "Motorola V3", "Celular", 1, 180 }, { "Game Boy Color", "Videogame", 1, 250 },
	{ "PlayStation 1", "Videogame", 1, 220 }, { "MP3 Player Sony", "Outros", 1, 120 }, { "PC Positivo", "PC", 1, 300 },
	{ "Samsung Galaxy S3", "Celular", 1, 260 }, { "Super Nintendo", "Videogame", 1, 320 },
	{ "iPhone 6", "Celular", 2, 550 }, { "Xbox 360", "Videogame", 2, 500 }, { "PlayStation 3", "Videogame", 2, 650 },
	{ "Notebook Dell", "Computador", 2, 900 }, { "Nintendo Wii", "Videogame", 2, 420 }, { "TV de tubo Philips", "Outros", 2, 380 },
	{ "Xiaomi Redmi Note", "Celular", 2, 600 }, { "PSP", "Videogame", 2, 450 },
	{ "iPhone 13", "Celular", 3, 2200 }, { "PlayStation 5", "Videogame", 3, 2800 }, { "Xbox Series X", "Videogame", 3, 2600 },
	{ "MacBook Air", "Computador", 3, 3500 }, { "PC Gamer RTX", "PC", 3, 4500 }, { "Nintendo Switch", "Videogame", 3, 1700 },
	{ "Galaxy S23", "Celular", 3, 2400 }, { "Óculos VR Meta", "Outros", 3, 1900 },
	// v51: mais aparelhos (nome, categoria, nível, valor). Game Boy e Switch são RAROS (ver is_rare).
	{ "R36S", "Portátil", 1, 230 }, { "R36H", "Portátil", 1, 260 }, { "R36 Max", "Portátil", 2, 420 }, { "R36 Ultra", "Portátil", 2, 520 },
	{ "Game Boy", "Videogame", 1, 210 }, { "Game Boy Advance", "Videogame", 1, 280 }, { "Game Boy Advance SP", "Videogame", 1, 350 },
	{ "NES", "Videogame", 1, 260 }, { "Nintendo DS", "Videogame", 1, 300 }, { "Nintendo DS Lite", "Videogame", 1, 320 },
	{ "PlayStation 2", "Videogame", 1, 340 }, { "Xbox Original", "Videogame", 1, 350 },
	{ "iPhone 4", "Celular", 1, 200 }, { "iPhone 5", "Celular", 1, 230 },
	{ "Nintendo 64", "Videogame", 2, 480 }, { "GameCube", "Videogame", 2, 520 }, { "Nintendo 3DS", "Videogame", 2, 650 },
	{ "Wii U", "Videogame", 2, 720 }, { "PS Vita", "Videogame", 2, 700 }, { "PlayStation 3 Slim", "Videogame", 2, 600 },
	{ "Xbox 360 Slim", "Videogame", 2, 520 }, { "Xbox One", "Videogame", 2, 800 }, { "Xbox One S", "Videogame", 2, 850 },
	{ "PlayStation 4", "Videogame", 2, 1000 }, { "PlayStation 4 Slim", "Videogame", 2, 950 },
	{ "iPhone 6S", "Celular", 2, 600 }, { "iPhone 7", "Celular", 2, 800 }, { "iPhone 8", "Celular", 2, 900 }, { "iPhone SE", "Celular", 2, 700 },
	{ "Xbox One X", "Videogame", 3, 1500 }, { "Xbox Series S", "Videogame", 3, 1500 }, { "PlayStation 4 Pro", "Videogame", 3, 1400 },
	{ "PlayStation 5 Slim", "Videogame", 3, 2900 }, { "PlayStation 5 Pro", "Videogame", 3, 3600 },
	{ "Switch Lite", "Videogame", 3, 1200 }, { "Switch OLED", "Videogame", 3, 2000 },
	{ "iPhone X", "Celular", 3, 1500 }, { "iPhone 11", "Celular", 3, 1800 }, { "iPhone 12", "Celular", 3, 2300 },
	{ "iPhone 14", "Celular", 3, 3200 }, { "iPhone 15 Pro", "Celular", 3, 4200 },
};
enum { ITEMS = COUNT(item), OLD_ITEMS = 24 };

// v51: Game Boy (todos) e Nintendo Switch (todos) quebram só de vez em quando.
static bool is_rare(int i) { return strstr(item[i].name, "Game Boy") || strstr(item[i].name, "Switch"); }

static const char *const part_name[] = { "Tela", "Bateria", "Chip", "Armazenamento", "Cooler", "Fonte", "Botões", "Conector" };
enum { PARTS = COUNT(part_name) };

// Defeitos: texto, peças (bits), precisa de solda, preço do usado (% do valor).
static const struct { const char *text; unsigned parts; int solder, price; } fault[] = {
	{ "Tela trincada, liga mas não mostra imagem", 1u << 0, 0, 45 }, { "Bateria estufada, desliga sozinho", 1u << 1, 0, 48 },
	{ "Não liga: chip queimado na placa", 1u << 2, 1, 35 }, { "Não guarda dados, memória com defeito", 1u << 3, 0, 46 },
	{ "Esquenta e trava: cooler parado", 1u << 4, 0, 47 }, { "Fonte queimada, cheiro de queimado", 1u << 5, 1, 40 },
	{ "Botões afundados e conector solto", 1u << 6 | 1u << 7, 1, 38 }, { "Caiu no chão: tela e bateria ruins", 1u << 0 | 1u << 1, 0, 36 },
};
enum { FAULTS = COUNT(fault) };

enum { EMPTY, TRANSIT, BOXED, OWNED, LISTED };
typedef struct {
	int state, item, fault, eta; // eta em quadros
	int opened, cleaned, soldered, closed, bonus;
	unsigned ordered, boxed, have, fitted; // peças (bits)
	int part_eta;
} Dev;
typedef struct { int item, fault, price, left, rare; } Ad;

static struct {
	int money, xp, sold, bought, cleaned, perfect, task, profit;
	int count[ITEMS];
	int up[3], order; // melhorias (0 a 3) e aparelho encomendado
	int day, dframe, week; // v60: semana do jogo (dia 0 = segunda), quadros dentro do dia, número da semana
	Dev dev[SLOTS];
	Ad ad[ADS];
	unsigned seed;
} s;

static struct { int open, where, tab, sel, dev, work, job, solder; float mark, dir; } v;
// Minijogos de reparo (v36): parafusos (setas), limpeza (A rápido) e encaixe da peça certa.
enum { RP_NONE, RP_SCREW, RP_CLEAN, RP_FIT };
static struct { int type, step, n, err, sel, seq[6], opt[3], want; float fill; } rp;
static char feed[FEED][96], notice[96];
static int rescue_cd; // quadros até o tio_beto poder ajudar de novo
static int notice_t, streak; // soldas perfeitas seguidas

static const char *const task_name[] = { "Compre um aparelho usado", "Limpe um aparelho", "Venda 1 aparelho", "Faça uma solda perfeita",
	"Venda 3 aparelhos", "Chegue ao nível 3", "Venda 10 aparelhos", "Chegue ao nível 5", "Venda 25 aparelhos" };
static const int task_goal[] = { 1, 1, 1, 1, 3, 3, 10, 5, 25 };
static const int task_prize[] = { 50, 50, 100, 100, 200, 400, 800, 1500, 5000 };
enum { TASKS = COUNT(task_goal) };

static int level(void) { const int l = 1 + s.xp / 4; return l > 9 ? 9 : l; }
static int max_tier(void) { return level() >= 5 ? 3 : level() >= 3 ? 2 : 1; }
static int rnd(int n)
{
	s.seed = s.seed * 1103515245u + 12345u;
	return (int)((s.seed >> 16) % (unsigned)n);
}
static const char *const up_name[3] = { "Ferramentas (trabalho rápido)", "Estação de solda (mais fácil)", "Entrega expressa" };
static int up_price(int i) { return (i == 1 ? 600 : 400) * (s.up[i] + 1) * (s.up[i] + 1); }
static int work_frames(void) { return 2 * FPS - s.up[0] * 30; }
static float green(void) { return 0.18f + 0.04f * (float)s.up[1]; } // meia largura da faixa da solda

static int part_price(int it) { return item[it].value * 12 / 100; }

// v60: SEMANA DO JOGO. Cada dia dura 3 minutos com o quarto aberto; cada dia tem um evento. A Feira do Rolo abre sábado e domingo.
#define DAY_FRAMES (FPS * 60 * 3)
static const char *const day_name[7] = { "Segunda", "Terça", "Quarta", "Quinta", "Sexta", "Sábado", "Domingo" };
static const char *const day_event[7] = { "Entrega Expressa: peças novas chegam na metade do tempo", "Terça do Desmanche: aparelhos usados 15% mais baratos",
	"Quarta do Cliente: vendas pagam 10% a mais", "Quinta das Peças: peças novas 20% mais baratas",
	"Sexta do Pagamento: vendas pagam 15% a mais", "Sábado: Feira do Rolo aberta (peças usadas, baratas e arriscadas)",
	"Domingo: Feira do Rolo cheia, preço menor e menos peça ruim" };
static int week_part_pct(void) { return s.day == 3 ? 80 : 100; } // peça nova (% do preço)
static int week_ad_pct(void) { return s.day == 1 ? 85 : 100; } // aparelho usado do anúncio
static int week_sale_bonus(void) { return s.day == 2 ? 10 : s.day == 4 ? 15 : 0; } // % a mais na venda
static int week_eta_pct(void) { return s.day == 0 ? 50 : 100; } // tempo de entrega da peça nova
static int ad_cost(int price) { return price * week_ad_pct() / 100; }

static void say(const char *text)
{
	snprintf(notice, sizeof notice, "%.95s", text);
	notice_t = 4 * FPS;
}
static void post(const char *who, const char *text)
{
	memmove(feed[1], feed[0], sizeof feed - sizeof feed[0]);
	snprintf(feed[0], sizeof feed[0], "@%.40s: %.50s", who, text);
}

static int pick_item(void) // sorteia um aparelho liberado; os raros só passam 1 vez em 12
{
	int i;
	do
		i = rnd(ITEMS);
	while (item[i].tier > max_tier() || (is_rare(i) && rnd(12)));
	return i;
}

static void new_order(void)
{
	char t[80];
	s.order = pick_item();
	snprintf(t, sizeof t, "procuro um %s, pago 30%% a mais!", item[s.order].name);
	post("cliente", t);
}

static void new_ad(Ad *ad, bool announce)
{
	const int i = pick_item();
	ad->item = i;
	ad->fault = rnd(FAULTS);
	ad->price = item[i].value * fault[ad->fault].price / 100;
	ad->left = (60 + rnd(120)) * FPS;
	ad->rare = rnd(8) == 0; // relíquia: vale 40% a mais
	if (is_rare(i))
		post("sucata_games", "RARO: um portátil da Nintendo quebrou, olha os anúncios!");
	if (ad->rare)
		post("colecionador", "RELIQUIA nos anúncios, corre!");
	if (!ad->rare && rnd(5) == 0) { // cliente: traz o aparelho de graça e paga só o serviço
		ad->rare = 2;
		ad->price = 0;
		if (announce) {
			char t[80];
			snprintf(t, sizeof t, "deixei um %s na sua loja, conserta pra mim?", item[i].name);
			post("cliente", t);
		}
	}
	if (announce && rnd(2)) {
		char t[64];
		snprintf(t, sizeof t, "anunciei um %s com defeito!", item[i].name);
		post(rnd(2) ? "brecho_do_ze" : "sucata_games", t);
	}
}

void shop_save(void)
{
	FILE *const f = fopen(SHOP_PATH, "w");
	if (!f)
		return;
	fprintf(f, "OFICINA2 %d %d %d %d %d %d %d %d %u\n", s.money, s.xp, s.sold, s.bought, s.cleaned, s.perfect, s.task, s.profit, s.seed);
	for (int i = 0; i < ITEMS; i++)
		fprintf(f, "%d ", s.count[i]);
	for (int i = 0; i < SLOTS; i++) {
		const Dev *d = &s.dev[i];
		fprintf(f, "\n%d %d %d %d %d %d %d %d %d %u %u %u %u %d", d->state, d->item, d->fault, d->eta, d->opened, d->cleaned, d->soldered,
			d->closed, d->bonus, d->ordered, d->boxed, d->have, d->fitted, d->part_eta);
	}
	fprintf(f, "\n%d %d %d %d", s.up[0], s.up[1], s.up[2], s.order);
	fprintf(f, "\n%d %d %d", s.day, s.dframe, s.week); // v60
	fclose(f);
}

static bool read_save(void)
{
	FILE *const f = fopen(SHOP_PATH, "r");
	if (!f)
		return false;
	bool ok = fscanf(f, "OFICINA2 %d %d %d %d %d %d %d %d %u", &s.money, &s.xp, &s.sold, &s.bought, &s.cleaned, &s.perfect, &s.task,
		&s.profit, &s.seed) == 9 && s.task >= 0 && s.task <= TASKS;
	for (int i = 0; ok && i < ITEMS; i++)
		ok = fscanf(f, "%d", &s.count[i]) == 1;
	for (int i = 0; ok && i < SLOTS; i++) {
		Dev *d = &s.dev[i];
		ok = fscanf(f, "%d %d %d %d %d %d %d %d %d %u %u %u %u %d", &d->state, &d->item, &d->fault, &d->eta, &d->opened, &d->cleaned,
			&d->soldered, &d->closed, &d->bonus, &d->ordered, &d->boxed, &d->have, &d->fitted, &d->part_eta) == 14
			&& d->item >= 0 && d->item < ITEMS && d->fault >= 0 && d->fault < FAULTS;
	}
	if (ok && fscanf(f, "%d %d %d %d", &s.up[0], &s.up[1], &s.up[2], &s.order) != 4)
		s.up[0] = s.up[1] = s.up[2] = 0, s.order = 0;
	if (ok && fscanf(f, "%d %d %d", &s.day, &s.dframe, &s.week) != 3) // saves antigos não têm semana
		s.day = s.dframe = s.week = 0;
	if (s.day < 0 || s.day > 6 || s.dframe < 0 || s.week < 0)
		s.day = s.dframe = s.week = 0;
	for (int i = 0; i < 3; i++)
		if (s.up[i] < 0 || s.up[i] > 3)
			s.up[i] = 0;
	if (s.order < 0 || s.order >= ITEMS)
		s.order = 0;
	fclose(f);
	return ok;
}

void shop_load(void)
{
	memset(&s, 0, sizeof s);
	memset(&v, 0, sizeof v);
	memset(feed, 0, sizeof feed);
	notice_t = 0;
	if (!read_save()) {
		memset(&s, 0, sizeof s);
		s.money = 500;
		s.seed = 2000u;
	}
	post("xplayer_tec", "Bem-vindo! Compre, conserte e venda.");
	for (int i = 0; i < ADS; i++)
		new_ad(&s.ad[i], true);
	new_order();
}

static int task_value(int t)
{
	switch (t) {
	case 0: return s.bought;
	case 1: return s.cleaned;
	case 3: return s.perfect;
	case 5: case 7: return level();
	default: return s.sold;
	}
}

static void sell(Dev *d);

static void week_tick(void)
{
	if (++s.dframe < DAY_FRAMES)
		return;
	s.dframe = 0;
	if (++s.day > 6) {
		s.day = 0;
		s.week++;
	}
	char t[160];
	snprintf(t, sizeof t, "%s: %s", day_name[s.day], day_event[s.day]);
	say(t);
	post("xplayer_tec", t);
	shop_save();
}

void shop_tick(void)
{
	week_tick();
	if (notice_t > 0)
		notice_t--;
	if (rescue_cd > 0)
		rescue_cd--;
	for (int i = 0; i < ADS; i++)
		if (--s.ad[i].left <= 0) {
			new_ad(&s.ad[i], true);
			if (v.open && v.where == SHOP_PC && v.tab == 0 && v.sel == i)
				say("Esse anúncio acabou, entrou outro.");
		}
	for (int i = 0; i < SLOTS; i++) {
		Dev *d = &s.dev[i];
		if (d->state == TRANSIT && --d->eta <= 0) {
			d->state = BOXED;
			say("Entrega! Tem caixa na entrada do quarto.");
			sfx_play(SFX_DROP);
		}
		if (d->state == LISTED && --d->eta <= 0) { // comprador da RedeTec
			sell(d);
			say("Anúncio vendido na RedeTec!");
			shop_save();
		}
		if (d->ordered && --d->part_eta <= 0) {
			d->boxed |= d->ordered;
			d->ordered = 0;
			say("Peça chegou! Caixa na entrada do quarto.");
			sfx_play(SFX_DROP);
		}
	}
	if (s.task < TASKS && task_value(s.task) >= task_goal[s.task]) {
		s.money += task_prize[s.task];
		s.task++;
		say("Tarefa concluída! Prêmio recebido.");
		shop_save();
	}
}

int shop_boxes(void)
{
	int n = 0;
	for (int i = 0; i < SLOTS; i++)
		n += (s.dev[i].state == BOXED) + (s.dev[i].boxed != 0);
	return n;
}

void shop_unbox(void)
{
	for (int i = 0; i < SLOTS; i++) {
		Dev *d = &s.dev[i];
		char t[96];
		if (d->state == BOXED) {
			d->state = OWNED;
			snprintf(t, sizeof t, "Abriu: %s. Foi para a bancada.", item[d->item].name);
		} else if (d->boxed) {
			d->have |= d->boxed;
			d->boxed = 0;
			snprintf(t, sizeof t, "Peças do %s guardadas na bancada.", item[d->item].name);
		} else {
			continue;
		}
		say(t);
		sfx_play(SFX_PICK);
		shop_save();
		return;
	}
}

const char *shop_notice(void) { return notice_t > 0 ? notice : NULL; }
void shop_say(const char *text) { say(text); }
void shop_post(const char *who, const char *text) { post(who, text); } // v54: mensagem na RedeTec
// v55: acesso ao acervo e aos defeitos para a lojinha (loja.h)
int shop_cat_count(void) { return ITEMS; }
const char *shop_cat_name(int i) { return i >= 0 && i < ITEMS ? item[i].name : ""; }
int shop_cat_value(int i) { return i >= 0 && i < ITEMS ? item[i].value : 0; }
int shop_cat_tier(int i) { return i >= 0 && i < ITEMS ? item[i].tier : 1; }
bool shop_cat_rare(int i) { return i >= 0 && i < ITEMS && is_rare(i); }
int shop_fault_count(void) { return FAULTS; }
const char *shop_fault_text(int f) { return f >= 0 && f < FAULTS ? fault[f].text : ""; }
unsigned shop_fault_parts(int f) { return f >= 0 && f < FAULTS ? fault[f].parts : 0; }
int shop_fault_pct(int f) { return f >= 0 && f < FAULTS ? fault[f].price : 40; }
// v49: peça comprada numa casa do mundo aberto vai direto para o 1º aparelho em conserto que precisa dela.
static Dev *part_target(int part)
{
	for (int i = 0; i < SLOTS; i++) {
		Dev *d = &s.dev[i];
		if (d->state == OWNED && (fault[d->fault].parts >> part & 1u) && !((d->have | d->ordered | d->boxed | d->fitted) >> part & 1u))
			return d;
	}
	return NULL;
}
int shop_part_ask(int part, int pct)
{
	const Dev *d = part >= 0 && part < PARTS ? part_target(part) : NULL;
	return d ? part_price(d->item) * pct / 100 : -1;
}
bool shop_part_take(int part, int pct)
{
	Dev *d = part >= 0 && part < PARTS ? part_target(part) : NULL;
	if (!d) {
		say("Nenhum aparelho seu precisa dessa peça agora.");
		return false;
	}
	if (s.money < part_price(d->item) * pct / 100) {
		say("Dinheiro insuficiente.");
		return false;
	}
	s.money -= part_price(d->item) * pct / 100;
	d->have |= 1u << part;
	shop_save();
	say("Peça comprada: está com você para o conserto.");
	return true;
}
bool shop_part_give(int part)
{
	Dev *d = part >= 0 && part < PARTS ? part_target(part) : NULL;
	if (!d)
		return false;
	d->have |= 1u << part;
	shop_save();
	return true;
}
int shop_week_day(void) { return s.day; }
int shop_week_number(void) { return s.week + 1; }
const char *shop_week_dayname(void) { return day_name[s.day]; }
const char *shop_week_event(void) { return day_event[s.day]; }
bool shop_feira_open(void) { return s.day >= 5; }
int shop_feira_pct(void) { return s.day == 6 ? 35 : 45; } // % do preço da peça nova
// v60: Feira do Rolo. Peça usada barata, direto para o aparelho que precisa; pode vir ruim (perde o dinheiro).
// Retorno: -1 não comprou (aviso na tela), 0 comprou e funciona, 1 comprou mas veio ruim.
int shop_part_rolo(int part)
{
	if (!shop_feira_open()) {
		say("A Feira do Rolo só abre no sábado e no domingo.");
		return -1;
	}
	Dev *d = part >= 0 && part < PARTS ? part_target(part) : NULL;
	if (!d) {
		say("Nenhum aparelho seu precisa dessa peça agora.");
		return -1;
	}
	const int price = part_price(d->item) * shop_feira_pct() / 100;
	if (s.money < price) {
		say("Dinheiro insuficiente.");
		return -1;
	}
	s.money -= price;
	if (rnd(100) < (s.day == 6 ? 15 : 25)) {
		say("Peça do rolo veio ruim! Perdeu o dinheiro.");
		shop_save();
		return 1;
	}
	d->have |= 1u << part;
	say("Peça do rolo boa! Está com você para o conserto.");
	shop_save();
	return 0;
}
const char *shop_part_label(int part) { return part >= 0 && part < PARTS ? part_name[part] : ""; }
int shop_money(void) { return s.money; }
int shop_level(void) { return level(); }
void shop_admin_level(int lvl)
{
	s.xp = (lvl < 1 ? 0 : lvl > 9 ? 8 : lvl - 1) * 4;
	shop_save();
}
void shop_earn(int n)
{
	s.money += n;
	shop_save();
}
bool shop_spend(int n)
{
	if (s.money < n) {
		say("Dinheiro insuficiente.");
		return false;
	}
	s.money -= n;
	shop_save();
	return true;
}
void shop_open(int where)
{
	memset(&v, 0, sizeof v);
	memset(&rp, 0, sizeof rp);
	v.open = 1;
	v.where = where;
	v.dev = -1;
}
bool shop_active(void) { return v.open != 0; }

static void buy(int i)
{
	Ad *ad = &s.ad[i];
	int slot = 0;
	while (slot < SLOTS && s.dev[slot].state != EMPTY)
		slot++;
	if (slot == SLOTS) {
		say("Bancada cheia: venda algum aparelho.");
	} else if (s.money < ad_cost(ad->price)) {
		say("Dinheiro insuficiente.");
	} else {
		s.money -= ad_cost(ad->price);
		s.bought++;
		s.dev[slot] = (Dev){ .state = TRANSIT, .item = ad->item, .fault = ad->fault, .bonus = ad->rare == 2 ? -45 : ad->rare ? 40 : 0, .eta = (20 + 10 * item[ad->item].tier) * FPS * (4 - s.up[2]) / 4 };
		new_ad(ad, false);
		say("Comprado! Aguarde a entrega.");
		sfx_play(SFX_PHONE);
		shop_save();
	}
}

// Passos da bancada, na ordem. -1: pronto para vender.
enum { J_OPEN, J_CLEAN, J_ORDER, J_FIT, J_SOLDER, J_CLOSE, J_SELL };
static const char *const job_name[] = { "Abrir o aparelho", "Fazer a limpeza", "Comprar peças que faltam", "Trocar as peças",
	"Consertar (solda)", "Fechar o aparelho", "Vender" };

static int next_job(const Dev *d)
{
	const unsigned need = fault[d->fault].parts;
	if (d->closed)
		return J_SELL;
	if (!d->opened)
		return J_OPEN;
	if (!d->cleaned)
		return J_CLEAN;
	if (d->fitted != need)
		return (d->have & need) == need ? J_FIT : J_ORDER;
	return fault[d->fault].solder && !d->soldered ? J_SOLDER : J_CLOSE;
}

static int reputation(void) { return s.sold / 3 > 10 ? 10 : s.sold / 3; } // % a mais em toda venda
static int sale_price(const Dev *d)
{
	return item[d->item].value * (100 + d->bonus + reputation() + (d->item == s.order ? 30 : 0) + (d->state == LISTED ? 20 : 0) + week_sale_bonus()) / 100;
}

static void sell(Dev *d)
{
	const int price = sale_price(d), old = max_tier();
	s.money += price;
	s.profit += price;
	s.sold++;
	s.xp += item[d->item].tier;
	s.count[d->item]++;
	char t[80];
	snprintf(t, sizeof t, "meu %s ficou %s", item[d->item].name, d->bonus ? "como novo! 5 estrelas" : "funcionando, valeu!");
	post(s.sold % 2 ? "ana_2000" : "dudu_gamer", t);
	if (max_tier() > old)
		post("xplayer_tec", "Acervo novo liberado! Veja os anúncios.");
	d->state = EMPTY;
	say(d->item == s.order ? "Encomenda entregue! +30%" : "Vendido!");
	if (d->item == s.order)
		new_order();
	sfx_play(SFX_PHONE);
}

static void finish_job(Dev *d)
{
	switch (v.job) {
	case J_OPEN: d->opened = 1; break;
	case J_CLEAN: d->cleaned = 1; s.cleaned++; break;
	case J_FIT: d->fitted = fault[d->fault].parts; break;
	case J_CLOSE: d->closed = 1; break;
	default: break;
	}
	sfx_play(SFX_DROP);
	shop_save();
}

static int next_missing(const Dev *d, int from)
{
	for (int p = from; p < PARTS; p++)
		if ((fault[d->fault].parts & ~d->fitted) & (1u << p))
			return p;
	return -1;
}

static void fit_options(const Dev *d)
{
	rp.want = next_missing(d, 0);
	rp.sel = rnd(3);
	for (int k = 0; k < 3; k++) {
		int p;
		bool again;
		do {
			p = k == rp.sel ? rp.want : rnd(PARTS);
			again = p == rp.want && k != rp.sel;
			for (int j = 0; j < k; j++)
				again |= rp.opt[j] == p;
		} while (again);
		rp.opt[k] = p;
	}
	rp.sel = (rp.sel + 1 + rnd(2)) % 3; // o cursor não começa na certa
}

static void rp_start(const Dev *d)
{
	memset(&rp, 0, sizeof rp);
	rp.type = v.job == J_OPEN ? RP_SCREW : v.job == J_CLEAN ? RP_CLEAN : RP_FIT;
	if (rp.type == RP_SCREW) {
		rp.n = 3 + item[d->item].tier;
		for (int i = 0; i < rp.n; i++)
			rp.seq[i] = rnd(4);
	} else if (rp.type == RP_FIT) {
		rp.n = __builtin_popcount(fault[d->fault].parts & ~d->fitted);
		fit_options(d);
	}
}

static void rp_done(Dev *d)
{
	if (rp.err == 0) {
		d->bonus += 2;
		say("Sem erros! +2% no preço");
	}
	rp.type = RP_NONE;
	finish_job(d);
}

static void rp_update(bool up, bool down, bool left, bool right, bool a, bool back)
{
	Dev *const d = &s.dev[v.dev];
	if (back) {
		rp.type = RP_NONE;
		return;
	}
	if (rp.type == RP_SCREW) {
		const int dir = up ? 0 : down ? 1 : left ? 2 : right ? 3 : -1;
		if (dir < 0)
			return;
		if (dir == rp.seq[rp.step]) {
			sfx_play(SFX_PICK);
			if (++rp.step >= rp.n)
				rp_done(d);
		} else {
			rp.err++;
			say("Errou o parafuso! Tente a seta certa.");
		}
	} else if (rp.type == RP_CLEAN) {
		rp.fill = rp.fill > 0.004f ? rp.fill - 0.004f : 0.0f;
		if (a) {
			rp.fill += 0.085f + 0.01f * (float)s.up[0];
			sfx_play(SFX_PICK);
		}
		if (rp.fill >= 1.0f)
			rp_done(d);
	} else if (rp.type == RP_FIT) {
		rp.sel = (rp.sel + (right ? 1 : 0) + (left ? 2 : 0)) % 3;
		if (!a)
			return;
		if (rp.opt[rp.sel] == rp.want) {
			d->fitted |= 1u << rp.want;
			sfx_play(SFX_DROP);
			if (next_missing(d, 0) < 0) {
				d->fitted = fault[d->fault].parts;
				rp_done(d);
			} else {
				fit_options(d);
			}
		} else {
			rp.err++;
			say("Peça errada! Não encaixa.");
		}
	}
}

static void bench_action(Dev *d)
{
	v.job = next_job(d);
	if (v.job == J_ORDER) {
		const unsigned miss = fault[d->fault].parts & ~(d->have | d->ordered | d->boxed);
		if (!miss) {
			say("Peça a caminho, na caixa da entrada, ou já com você.");
		} else {
			int p = 0; // v60: compra manual, UMA peça por vez (a primeira que falta). Outra opção: Feira do Rolo (mundo), fim de semana.
			while (!(miss >> p & 1u))
				p++;
			const int cost = part_price(d->item) * week_part_pct() / 100;
			char t[128];
			if (s.money < cost) {
				snprintf(t, sizeof t, "Falta dinheiro: %s nova custa R$ %d.", part_name[p], cost);
			} else {
				const bool had = d->ordered != 0;
				s.money -= cost;
				d->ordered |= 1u << p;
				if (!had)
					d->part_eta = 20 * FPS * (4 - s.up[2]) / 4 * week_eta_pct() / 100;
				snprintf(t, sizeof t, "Comprou %s nova por R$ %d. %s", part_name[p], cost, (miss & ~(1u << p)) ? "Ainda faltam peças." : "Aguarde a entrega.");
				shop_save();
			}
			say(t);
		}
	} else if (v.job == J_SOLDER) {
		v.solder = 1;
		v.mark = 0.0f;
		v.dir = 1.0f;
	} else if (v.job == J_SELL) {
		sell(d);
		v.dev = -1;
		v.sel = 0;
		shop_save();
	} else if (v.job == J_OPEN || v.job == J_CLEAN || v.job == J_FIT) {
		rp_start(d);
	} else {
		v.work = work_frames();
	}
}

// Ajuda para não travar o jogo: sem aparelho nenhum e sem dinheiro para o anúncio mais barato.
static void rescue(void)
{
	for (int i = 0; i < SLOTS; i++)
		if (s.dev[i].state != EMPTY) {
			// aparelho parado por falta de dinheiro para peças
			const Dev *d = &s.dev[i];
			if (d->state != OWNED || next_job(d) != J_ORDER || d->ordered || d->boxed || s.money >= 2 * part_price(d->item))
				return;
		}
	if (s.money >= 150 || rescue_cd > 0)
		return;
	rescue_cd = 600 * FPS; // no máximo uma ajuda a cada 10 minutos
	s.money += item[0].value * 3;
	post("tio_beto", "te paguei um bico de formatação. Toma!");
}

void shop_update(bool up, bool down, bool left, bool right, bool a, bool back)
{
	if (!v.open)
		return;
	if (rp.type && v.dev >= 0) {
		rp_update(up, down, left, right, a, back);
		return;
	}
	if (v.work > 0) {
		if (--v.work == 0)
			finish_job(&s.dev[v.dev]);
		return;
	}
	if (v.solder) { // A com o marcador na faixa verde
		v.mark += (0.012f + 0.002f * (float)(streak > 5 ? 5 : streak)) * v.dir; // combo acelera
		if (v.mark >= 1.0f || v.mark <= 0.0f)
			v.dir = -v.dir;
		if (back) {
			v.solder = 0;
		} else if (a) {
			const float off = v.mark > 0.5f ? v.mark - 0.5f : 0.5f - v.mark;
			if (off > green()) {
				streak = 0;
				say("Solda falhou, tente de novo.");
				return;
			}
			Dev *d = &s.dev[v.dev];
			d->soldered = 1;
			streak = off < 0.06f ? streak + 1 : 0;
			d->bonus += off < 0.06f ? 10 + 5 * (streak > 4 ? 4 : streak) : 0;
			s.perfect += off < 0.06f;
			v.solder = 0;
			char m[64];
			snprintf(m, sizeof m, "PERFEITA! Combo x%d", streak);
			say(streak ? m : "Solda boa.");
			shop_save();
		}
		return;
	}
	int rows = SLOTS;
	if (v.where == SHOP_PC) {
		const int old = v.tab;
		v.tab = (v.tab + (right ? 1 : 0) - (left ? 1 : 0) + 7) % 7;
		if (v.tab != old)
			v.sel = 0;
		rows = v.tab == 0 ? ADS : v.tab == 2 ? ITEMS : v.tab == 4 ? 3 : v.tab == 5 ? store_count() : v.tab == 6 ? car_count() : 1;
	}
	if (v.dev >= 0) {
		if (back)
			v.dev = -1;
		else if (a)
			bench_action(&s.dev[v.dev]);
		else if (right && next_job(&s.dev[v.dev]) == J_SELL) {
			s.dev[v.dev].state = LISTED;
			s.dev[v.dev].eta = 60 * FPS;
			say("Anunciado! Alguém compra em 1 minuto.");
			v.dev = -1;
			v.sel = 0;
			shop_save();
		}
	} else if (back) {
		v.open = 0;
	} else {
		v.sel = (v.sel + (down ? 1 : 0) - (up ? 1 : 0) + rows) % rows;
		if (a && v.where == SHOP_PC && v.tab == 0)
			buy(v.sel);
		else if (a && v.where == SHOP_PC && v.tab == 4) {
			const int i = v.sel;
			if (s.up[i] >= 3) {
				say("Já está no máximo.");
			} else if (s.money < up_price(i)) {
				say("Dinheiro insuficiente.");
			} else {
				s.money -= up_price(i);
				s.up[i]++;
				say("Melhoria instalada!");
				sfx_play(SFX_PHONE);
				shop_save();
			}
		}
		else if (a && v.where == SHOP_PC && v.tab == 5)
			store_buy(v.sel);
		else if (a && v.where == SHOP_PC && v.tab == 6)
			car_buy(v.sel);
		else if (a && v.where == SHOP_BENCH && s.dev[v.sel].state == OWNED)
			v.dev = v.sel;
	}
	rescue();
}

bool shop_view(ShopView *out)
{
	if (!v.open || v.dev < 0)
		return false;
	const Dev *d = &s.dev[v.dev];
	*out = (ShopView){ .item = d->item, .opened = d->opened, .cleaned = d->cleaned, .closed = d->closed,
		.working = v.work > 0 || v.solder || rp.type, .need = fault[d->fault].parts, .fitted = d->fitted };
	return true;
}

static void row(float w, float y, bool on, uint32_t color, const char *text)
{
	if (on)
		ui_rect(60, y - 6, w - 120, 52, 0xFF2A5AA8);
	ui_text(80, y, 2, color, text);
}

static void bar(float x, float y, float w, float k)
{
	ui_rect(x, y, w, 24, 0xFF202830);
	ui_rect(x, y, w * k, 24, 0xFF7BE02A);
}

// ---- Interface do PC (v38): janela com abas, lista à esquerda e ficha do item à direita ----
enum { PC_BG = 0xFF111A2E, PC_CARD = 0xFF1A2742, PC_SEL = 0xFF2C62C4 };
#define PC_GOLD 0xFFFFD35Au
#define PC_GREEN 0xFF8BEA6Au
#define PC_WHITE 0xFFF4F7FFu
#define PC_SOFT 0xFFA9B7D6u
#define PC_RED 0xFFFF8A70u

// Texto que cabe em maxw: reduz a escala e, se ainda passar, corta com "..." (sem partir acentos).
static void pc_text(float x, float y, uint32_t scale, uint32_t color, float maxw, const char *str)
{
	while (scale > 1 && ui_text_width(scale, str) > maxw)
		scale--;
	if (ui_text_width(scale, str) <= maxw) {
		ui_text(x, y, scale, color, str);
		return;
	}
	char t[192];
	size_t n = strlen(str);
	n = n > sizeof t - 4 ? sizeof t - 4 : n;
	while (n > 0) {
		do
			n--;
		while (n > 0 && ((unsigned char)str[n] & 0xC0) == 0x80);
		memcpy(t, str, n);
		memcpy(t + n, "...", 4);
		if (ui_text_width(scale, t) <= maxw)
			break;
	}
	ui_text(x, y, scale, color, t);
}

static void pc_right(float right, float y, uint32_t scale, uint32_t color, const char *str)
{
	ui_text(right - ui_text_width(scale, str), y, scale, color, str);
}

// Quebra em linhas por palavras; devolve o y depois da última.
static float pc_wrap(float x, float y, float maxw, uint32_t color, const char *str)
{
	char line[128] = "";
	while (*str) {
		const char *end = strchr(str, ' ');
		const int len = end ? (int)(end - str) : (int)strlen(str);
		char next[128];
		snprintf(next, sizeof next, "%.80s%s%.*s", line, line[0] ? " " : "", len > 40 ? 40 : len, str);
		if (line[0] && ui_text_width(1, next) > maxw) {
			ui_text(x, y, 1, color, line);
			y += 26;
			snprintf(line, sizeof line, "%.*s", len > 40 ? 40 : len, str);
		} else {
			memcpy(line, next, sizeof line);
		}
		str += len;
		while (*str == ' ')
			str++;
	}
	if (line[0]) {
		ui_text(x, y, 1, color, line);
		y += 26;
	}
	return y;
}

static void pc_card(float y, float h, bool on)
{
	ui_rect(52, y, 748, h, on ? 0xFF8CC2FF : 0xFF25365A);
	ui_gradient(54, y + 2, 744, h - 4, on ? 0xFF3A78DC : PC_CARD, on ? PC_SEL : 0xFF15203A);
	if (on)
		ui_rect(54, y + 2, 8, h - 4, PC_GOLD);
}

static void pc_meter(float x, float y, float w, float h, float k, uint32_t color)
{
	ui_rect(x, y, w, h, 0xFF0A1020);
	ui_rect(x, y, w * (k < 0 ? 0 : k > 1 ? 1 : k), h, color);
}

static void pc_scroll(int first, int shown, int n)
{
	if (n <= shown)
		return;
	const float h = 428.0f;
	ui_rect(806, 156, 8, h, 0xFF0A1020);
	ui_rect(806, 156 + h * (float)first / (float)n, 8, h * (float)shown / (float)n, 0xFF6FA8F0);
}

static void pc_row(float *y, const char *label, const char *value, uint32_t color)
{
	ui_text(850, *y, 1, PC_SOFT, label);
	pc_right(1208, *y, 1, color, value);
	*y += 30;
}

static void draw_pc(float w, float h)
{
	static const char *const tab[7] = { "Usados", "RedeTec", "Acervo", "Tarefas", "Melhorias", "Loja", "AutoPeças" };
	char t[192];
	ui_gradient(0, 0, w, h, 0xFF17406E, 0xFF07101F);
	ui_rect(28, 14, 1224, 640, 0xFF5E9BE8);
	ui_rect(31, 17, 1218, 634, PC_BG);
	ui_gradient(31, 17, 1218, 60, 0xFF3D83E6, 0xFF1A4699);
	ui_text(52, 28, 2, PC_WHITE, "XPlayer Tec");
	snprintf(t, sizeof t, "R$ %d", s.money);
	pc_right(1228, 28, 2, PC_GOLD, t);
	snprintf(t, sizeof t, "Nível %d", level());
	ui_text(560, 25, 1, PC_WHITE, t);
	pc_meter(560, 55, 180, 10, level() >= 9 ? 1.0f : (float)(s.xp % 4) / 4.0f, PC_GREEN);
	snprintf(t, sizeof t, "Fama +%d%%", reputation());
	ui_text(780, 25, 1, PC_WHITE, t);
	snprintf(t, sizeof t, "Semana %d - %s%s", s.week + 1, day_name[s.day], s.day >= 5 ? "  FEIRA DO ROLO ABERTA" : "");
	ui_text(780, 55, 1, s.day >= 5 ? PC_GOLD : PC_WHITE, t);

	for (int i = 0; i < 7; i++) {
		const bool on = i == v.tab;
		const float x = 52 + (float)i * 169;
		ui_gradient(x, 88, 163, 50, on ? 0xFF3A78DC : 0xFF22314F, on ? PC_SEL : 0xFF18233C);
		if (on)
			ui_rect(x, 138, 163, 5, PC_GOLD);
		ui_text_center(x + 81, 103, 1, on ? PC_WHITE : PC_SOFT, tab[i]);
	}
	ui_rect(828, 156, 402, 428, 0xFF25365A);
	ui_rect(830, 158, 398, 424, 0xFF0F1830);
	float y = 224;
	const char *hint = "Cima/Baixo escolher";

	if (v.tab == 0) {
		for (int i = 0; i < ADS; i++) {
			const Ad *ad = &s.ad[i];
			const float cy = 156 + (float)i * 86;
			pc_card(cy, 80, i == v.sel);
			pc_text(76, cy + 8, 2, ad->rare ? PC_GOLD : PC_WHITE, 460, item[ad->item].name);
			snprintf(t, sizeof t, "R$ %d", ad_cost(ad->price));
			pc_right(782, cy + 8, 2, ad_cost(ad->price) <= s.money ? PC_GREEN : PC_RED, t);
			ui_text(76, cy + 52, 1, PC_SOFT, item[ad->item].cat);
			if (ad->rare)
				ui_text(260, cy + 52, 1, PC_GOLD, ad->rare == 2 ? "CLIENTE" : "RARO");
			pc_meter(450, cy + 58, 240, 8, (float)ad->left / (180.0f * FPS), ad->left < 20 * FPS ? PC_RED : 0xFF6FA8F0);
			snprintf(t, sizeof t, "%ds", ad->left / FPS);
			pc_right(782, cy + 52, 1, PC_SOFT, t);
		}
		const Ad *ad = &s.ad[v.sel];
		const int bonus = ad->rare == 2 ? -45 : ad->rare ? 40 : 0;
		const int sale = item[ad->item].value * (100 + bonus + reputation() + (ad->item == s.order ? 30 : 0)) / 100;
		const int parts = __builtin_popcount(fault[ad->fault].parts) * part_price(ad->item);
		pc_text(850, 172, 2, PC_WHITE, 360, item[ad->item].name);
		y = pc_wrap(850, y, 356, PC_RED, fault[ad->fault].text) + 10;
		for (int p = 0; p < PARTS; p++)
			if (fault[ad->fault].parts & (1u << p)) {
				snprintf(t, sizeof t, "R$ %d", part_price(ad->item));
				pc_row(&y, part_name[p], t, PC_WHITE);
			}
		pc_row(&y, "Solda", fault[ad->fault].solder ? "precisa" : "não", PC_WHITE);
		y += 8;
		ui_rect(850, y - 6, 358, 2, 0xFF25365A);
		snprintf(t, sizeof t, "R$ %d", ad_cost(ad->price) + parts);
		pc_row(&y, "Custo total", t, PC_WHITE);
		snprintf(t, sizeof t, "R$ %d", sale);
		pc_row(&y, ad->rare == 2 ? "Cliente paga" : "Revenda", t, PC_WHITE);
		snprintf(t, sizeof t, "R$ %d", sale - ad_cost(ad->price) - parts);
		pc_row(&y, "Lucro previsto", t, sale > ad_cost(ad->price) + parts ? PC_GREEN : PC_RED);
		snprintf(t, sizeof t, "Encomenda: %s +30%%", item[s.order].name);
		pc_text(850, 548, 1, PC_GOLD, 360, t);
		hint = "A comprar";
	} else if (v.tab == 1) {
		for (int i = 0; i < FEED; i++) {
			const float cy = 156 + (float)i * 62;
			pc_card(cy, 57, false);
			if (!feed[i][0])
				continue;
			const char *sep = strchr(feed[i], ':');
			char who[32] = "";
			if (sep)
				snprintf(who, sizeof who, "%.*s", (int)(sep - feed[i]), feed[i]);
			uint32_t k = 0;
			for (const char *c = who; *c; c++)
				k = k * 31u + (unsigned char)*c;
			ui_rect(66, cy + 9, 38, 38, 0xFF000000u | (0x406080u + (k & 0x7F5F3Fu)));
			pc_text(120, cy + 5, 1, PC_GOLD, 660, who);
			pc_text(120, cy + 30, 1, PC_WHITE, 660, sep ? sep + 2 : feed[i]);
		}
		ui_text(850, 172, 2, PC_WHITE, "RedeTec");
		snprintf(t, sizeof t, "%d", s.sold);
		pc_row(&y, "Vendas", t, PC_WHITE);
		snprintf(t, sizeof t, "+%d%%", reputation());
		pc_row(&y, "Fama no preço", t, PC_GREEN);
		snprintf(t, sizeof t, "R$ %d", s.profit);
		pc_row(&y, "Total vendido", t, PC_GOLD);
		y = pc_wrap(850, y + 20, 356, PC_SOFT, "Encomenda aberta:");
		pc_wrap(850, y, 356, PC_GOLD, item[s.order].name);
		hint = "Novidades";
	} else if (v.tab == 2) {
		const int first = v.sel / 7 * 7;
		for (int i = first; i < first + 7 && i < ITEMS; i++) {
			const bool open = item[i].tier <= max_tier();
			const float cy = 156 + (float)(i - first) * 62;
			pc_card(cy, 57, i == v.sel);
			pc_text(76, cy + 10, 2, open ? PC_WHITE : 0xFF66728Eu, 450, open ? item[i].name : "??????");
			ui_text(550, cy + 20, 1, PC_SOFT, item[i].cat);
			snprintf(t, sizeof t, "x%d", s.count[i]);
			pc_right(782, cy + 20, 1, s.count[i] ? PC_GREEN : PC_SOFT, t);
		}
		pc_scroll(first, 7, ITEMS);
		const bool open = item[v.sel].tier <= max_tier();
		pc_text(850, 172, 2, PC_WHITE, 360, open ? item[v.sel].name : "Bloqueado");
		if (open) {
			snprintf(t, sizeof t, "R$ %d", item[v.sel].value);
			pc_row(&y, "Valor consertado", t, PC_GOLD);
			snprintf(t, sizeof t, "R$ %d", part_price(v.sel));
			pc_row(&y, "Cada peça", t, PC_WHITE);
			snprintf(t, sizeof t, "%d", s.count[v.sel]);
			pc_row(&y, "Já vendidos", t, PC_WHITE);
		} else {
			snprintf(t, sizeof t, "Libera no nível %d.", item[v.sel].tier == 2 ? 3 : 5);
			pc_wrap(850, y, 356, PC_SOFT, t);
		}
	} else if (v.tab == 3) {
		const int first = s.task > 3 ? (s.task - 3 > TASKS - 7 ? TASKS - 7 : s.task - 3) : 0;
		for (int i = first; i < TASKS && i < first + 7; i++) {
			const float cy = 156 + (float)(i - first) * 62;
			pc_card(cy, 57, i == s.task);
			ui_rect(76, cy + 14, 28, 28, i < s.task ? PC_GREEN : 0xFF0A1020);
			pc_text(122, cy + 20, 1, i < s.task ? PC_GREEN : PC_WHITE, 500, task_name[i]);
			snprintf(t, sizeof t, "R$ %d", task_prize[i]);
			pc_right(782, cy + 20, 1, PC_GOLD, t);
		}
		pc_scroll(first, 7, TASKS);
		ui_text(850, 172, 2, PC_WHITE, "Objetivo");
		if (s.task < TASKS) {
			y = pc_wrap(850, y, 356, PC_WHITE, task_name[s.task]) + 16;
			const int have = task_value(s.task), goal = task_goal[s.task];
			pc_meter(850, y, 358, 18, (float)have / (float)goal, PC_GREEN);
			y += 36;
			snprintf(t, sizeof t, "%d de %d", have > goal ? goal : have, goal);
			pc_row(&y, "Progresso", t, PC_WHITE);
			snprintf(t, sizeof t, "R$ %d", task_prize[s.task]);
			pc_row(&y, "Prêmio", t, PC_GOLD);
		} else {
			pc_wrap(850, y, 356, PC_GREEN, "Todas as tarefas concluídas!");
		}
		hint = "Os prêmios entram sozinhos";
	} else if (v.tab == 4) {
		static const char *const help[3] = { "Deixa o trabalho na bancada mais rápido e a limpeza rende mais.",
			"Aumenta a faixa verde da solda.", "Aparelhos e peças chegam mais cedo." };
		for (int i = 0; i < 3; i++) {
			const float cy = 156 + (float)i * 106;
			pc_card(cy, 98, i == v.sel);
			pc_text(76, cy + 12, 2, PC_WHITE, 520, up_name[i]);
			for (int k = 0; k < 3; k++)
				ui_rect(76 + (float)k * 70, cy + 68, 60, 12, k < s.up[i] ? PC_GREEN : 0xFF0A1020);
			if (s.up[i] >= 3) {
				pc_right(782, cy + 50, 2, PC_GREEN, "MÁX");
			} else {
				snprintf(t, sizeof t, "R$ %d", up_price(i));
				pc_right(782, cy + 50, 2, s.money >= up_price(i) ? PC_GOLD : PC_RED, t);
			}
		}
		ui_text(850, 172, 2, PC_WHITE, "Melhoria");
		y = pc_wrap(850, y, 356, PC_WHITE, help[v.sel]) + 16;
		snprintf(t, sizeof t, "%d de 3", s.up[v.sel]);
		pc_row(&y, "Nível atual", t, PC_GREEN);
		hint = "A instalar";
	} else {
		const bool cars = v.tab == 6;
		const int first = v.sel / 7 * 7, n = cars ? car_count() : store_count();
		char nm[48], st[40];
		int pr = 0;
		for (int i = first; i < first + 7 && i < n; i++) {
			const float cy = 156 + (float)(i - first) * 62;
			if (cars)
				car_info(i, nm, sizeof nm, &pr, st, sizeof st);
			else
				store_info(i, nm, sizeof nm, &pr, st, sizeof st);
			pc_card(cy, 57, i == v.sel);
			pc_text(76, cy + 10, 2, PC_WHITE, 520, nm);
			snprintf(t, sizeof t, "R$ %d", pr);
			pc_right(782, cy + 20, 1, s.money >= pr ? PC_GOLD : PC_RED, t);
		}
		pc_scroll(first, 7, n);
		if (cars)
			car_info(v.sel, nm, sizeof nm, &pr, st, sizeof st);
		else
			store_info(v.sel, nm, sizeof nm, &pr, st, sizeof st);
		ui_text(850, 172, 2, PC_WHITE, cars ? "AutoPeças" : "Loja");
		y = pc_wrap(850, y, 356, PC_WHITE, nm) + 16;
		snprintf(t, sizeof t, "R$ %d", pr);
		pc_row(&y, "Preço", t, PC_GOLD);
		snprintf(t, sizeof t, "R$ %d", s.money - pr);
		pc_row(&y, "Saldo depois", t, s.money >= pr ? PC_GREEN : PC_RED);
		if (st[0])
			pc_wrap(850, y + 12, 356, PC_SOFT, st);
		snprintf(t, sizeof t, "Item %d de %d", v.sel + 1, n);
		ui_text(850, 548, 1, PC_SOFT, t);
		hint = "A comprar";
	}
	if (notice_t > 0) {
		ui_rect(52, 596, 1178, 44, 0xFF05080F);
		ui_rect(52, 596, 8, 44, PC_GOLD);
		pc_text(76, 608, 1, PC_GOLD, 1140, notice);
	}
	ui_rect(0, 664, w, h - 664, 0xFF0B1426);
	ui_text(40, 682, 1, PC_WHITE, "Esq/Dir  Abas");
	ui_text_center(640, 682, 1, PC_WHITE, hint);
	pc_right(1240, 682, 1, PC_WHITE, "B  Sair");
}

void shop_draw(float w, float h)
{
	if (!v.open)
		return;
	if (v.where == SHOP_PC) {
		draw_pc(w, h);
		return;
	}
	char t[160];
	const bool on_bench = v.dev >= 0; // conserto: o quarto 3D aparece, só com um painel à esquerda
	if (on_bench)
		ui_rect(0, 70, 470, h - 70, 0xD00C1426);
	else
		ui_rect(0, 0, w, h, 0xF00C1426);
	ui_rect(0, 0, w, 70, 0xFF1E4DB0);
	ui_text(40, 16, 2, 0xFFFFFFFF, "BANCADA");
	snprintf(t, sizeof t, "R$ %d   Nível %d   Fama +%d%%", s.money, level(), reputation());
	ui_text(w - 40 - ui_text_width(2, t), 16, 2, 0xFFFFE070, t);
	if (v.dev < 0) {
		for (int i = 0; i < SLOTS; i++) {
			const Dev *d = &s.dev[i];
			if (d->state == EMPTY)
				snprintf(t, sizeof t, "(vaga livre)");
			else if (d->state == TRANSIT)
				snprintf(t, sizeof t, "%s - chega em %ds", item[d->item].name, d->eta / FPS);
			else if (d->state == LISTED)
				snprintf(t, sizeof t, "%s - anunciado, %ds", item[d->item].name, d->eta / FPS);
			else if (d->state == BOXED)
				snprintf(t, sizeof t, "%s - na caixa da entrada", item[d->item].name);
			else
				snprintf(t, sizeof t, "%s - %s", item[d->item].name, job_name[next_job(d)]);
			row(w, 110 + (float)i * 60, i == v.sel, d->state == OWNED ? 0xFFFFFFFF : 0xFF8090B0, t);
		}
		ui_text(80, h - 56, 1, 0xFF8090B0, "Cima/Baixo escolher   A consertar   B sair");
	} else {
		const Dev *d = &s.dev[v.dev];
		const int job = next_job(d);
		ui_text(24, 90, 2, 0xFFFFFFFF, item[d->item].name);
		ui_text(24, 136, 1, 0xFFFFB070, fault[d->fault].text);
		float y = 180;
		for (int j = 0; j <= J_SELL; j++) {
			if (j == J_SOLDER && !fault[d->fault].solder)
				continue;
			snprintf(t, sizeof t, "%s %s", j < job ? "[x]" : j == job ? " > " : "[ ]", job_name[j]);
			ui_text(24, y, 1, j == job ? 0xFFFFE070 : j < job ? 0xFF9BF06A : 0xFF8090B0, t);
			y += 34;
		}
		for (int p = 0, k = 0; p < PARTS; p++)
			if (fault[d->fault].parts & (1u << p)) {
				const bool ok = (d->fitted & (1u << p)) != 0;
				snprintf(t, sizeof t, "%s: %s", part_name[p], ok ? "nova" : "com defeito");
				ui_text(24, 440 + (float)k++ * 28, 1, ok ? 0xFF70B0FF : 0xFFFF7060, t);
			}
		if (rp.type == RP_SCREW) {
			ui_text(24, 506, 1, 0xFFFFFFFF, "Parafusos: aperte a seta mostrada");
			for (int i = 0; i < rp.n; i++) {
				static const char *const arrow[4] = { "^", "v", "<", ">" };
				ui_text(24 + (float)i * 52, 540, 3, i < rp.step ? 0xFF9BF06A : i == rp.step ? 0xFFFFE070 : 0xFF6A7490, arrow[rp.seq[i]]);
			}
			ui_text(24, 592, 1, 0xFF8090B0, "Cima Baixo Esq Dir   B desistir");
		} else if (rp.type == RP_CLEAN) {
			ui_text(24, 506, 1, 0xFFFFFFFF, "Limpeza: aperte A bem rápido!");
			bar(24, 540, 420, rp.fill > 1.0f ? 1.0f : rp.fill);
		} else if (rp.type == RP_FIT) {
			snprintf(t, sizeof t, "Encaixe: ache a peça %s", part_name[rp.want]);
			ui_text(24, 506, 1, 0xFFFFFFFF, t);
			for (int k = 0; k < 3; k++) {
				ui_rect(24 + (float)k * 142, 536, 134, 48, k == rp.sel ? 0xFF2A5AA8 : 0xFF18223A);
				ui_text_center(91 + (float)k * 142, 550, 1, 0xFFFFFFFF, part_name[rp.opt[k]]);
			}
			ui_text(24, 592, 1, 0xFF8090B0, "Esq Dir escolher   A encaixar   B desistir");
		}
		if (v.work > 0)
			bar(24, 510, 420, 1.0f - (float)v.work / (float)work_frames());
		if (v.solder) {
			ui_text(24, 516, 1, 0xFFFFFFFF, "Aperte A no verde (centro = perfeito)");
			ui_rect(24, 550, 420, 24, 0xFF702820);
			ui_rect(24 + 420 * (0.5f - green()), 550, 420 * 2.0f * green(), 24, 0xFF2E7A2A);
			ui_rect(24 + 420 * 0.44f, 550, 420 * 0.12f, 24, 0xFF9BF06A);
			ui_rect(24 + 420 * v.mark - 4, 540, 8, 44, 0xFFFFFFFF);
		}
		if (job == J_SELL) {
			snprintf(t, sizeof t, "A  Vender por R$ %d", sale_price(d));
			ui_text(24, 540, 2, 0xFF9BF06A, t);
			ui_text(24, 590, 1, 0xFFFFD040, "Direita  Anunciar: +20%, espera 60s");
		}
		ui_text(24, h - 56, 1, 0xFF8090B0, "A próximo passo   B voltar");
	}
	if (notice_t > 0) {
		ui_rect(0, h - 106, w, 44, 0xFF000000);
		ui_text_center(w * 0.5f, h - 102, 2, 0xFFFFE070, notice);
	}
}
