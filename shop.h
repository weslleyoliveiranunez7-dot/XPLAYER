// Oficina (v25): assistência técnica do anexo. Compra no PC, entrega em caixas, conserto na bancada e venda.
#ifndef XPLAYER_SHOP_H
#define XPLAYER_SHOP_H

#include <stdbool.h>

enum { SHOP_PC, SHOP_BENCH };

void shop_load(void);
void shop_save(void);
void shop_tick(void); // uma vez por quadro com o quarto aberto (60 por segundo)
void shop_open(int where);
bool shop_active(void);
void shop_update(bool up, bool down, bool left, bool right, bool a, bool back);
void shop_draw(float w, float h);
// Aparelho em conserto, para o quarto desenhar em 3D na bancada.
typedef struct {
	int item; // índice no acervo
	bool opened, cleaned, closed, working; // working: ferramenta em uso
	unsigned need, fitted; // peças (bits)
} ShopView;
bool shop_view(ShopView *out);
int shop_boxes(void); // caixas esperando na entrada
void shop_unbox(void); // abre uma caixa
const char *shop_notice(void); // aviso curto na tela, ou NULL
// v36: dinheiro compartilhado com o quarto (loja do PC, recordes do fliperama) e aviso na tela.
int shop_money(void);
int shop_level(void); // v46
void shop_admin_level(int lvl); // v46: painel ADM
void shop_earn(int n);
bool shop_spend(int n); // false (com aviso) se faltar dinheiro
void shop_say(const char *text);
void shop_post(const char *who, const char *text); // v54: mensagem na RedeTec do PC
// v55: acervo e defeitos da oficina, usados pela lojinha
int shop_cat_count(void);
const char *shop_cat_name(int i);
int shop_cat_value(int i);
int shop_cat_tier(int i);
bool shop_cat_rare(int i);
int shop_fault_count(void);
const char *shop_fault_text(int f);
unsigned shop_fault_parts(int f);
int shop_fault_pct(int f);
// Catálogo da aba Loja: mora no quarto (room_final.h).
// v49: peças de conserto vendidas nas casas do mundo aberto (world.h). pct = preço em % do valor da peça.
int shop_part_ask(int part, int pct); // preço para o 1º aparelho que precisa da peça, ou -1
bool shop_part_take(int part, int pct);
bool shop_part_give(int part); // v49: entrega a peça (já paga) ao 1º aparelho que precisa; false se nenhum precisa // compra e entrega a peça ao aparelho (aviso na tela)
const char *shop_part_label(int part);
// v60: semana do jogo e Feira do Rolo (peça usada barata, só sábado e domingo, pode vir ruim).
int shop_week_day(void); // 0 segunda ... 6 domingo
int shop_week_number(void);
const char *shop_week_dayname(void);
const char *shop_week_event(void);
bool shop_feira_open(void);
int shop_feira_pct(void); // % do preço da peça nova
int shop_part_rolo(int part); // -1 não comprou, 0 boa, 1 ruim
int store_count(void);
void store_info(int i, char *name, int n, int *price, char *state, int sn);
bool store_buy(int i);
// v45: peças do carro da garagem (aba AutoPeças): mora em garage.h.
int car_count(void);
void car_info(int i, char *name, int n, int *price, char *state, int sn);
bool car_buy(int i);

#endif
