// Jogo de ritmo: 5 trastes (LT, LB, RB, RT, A), 4 dificuldades e 1 ou 2 jogadores (controles 1 e 2).
// BPM calculado do áudio que player.c analisa antes de tocar.
#ifndef XPLAYER_GAME_H
#define XPLAYER_GAME_H

#include <stdbool.h>
#include <stdint.h>

enum { GAME_DIFFS = 4 };

typedef struct {
	uint32_t frets; // bits 0 a 4 = trastes apertados neste quadro (LT LB RB RT A)
	uint32_t held; // os mesmos bits, segurados agora
	bool star; // ativar o poder
	bool pause; // Start
} GameInput;

void game_set_offset(int ms); // positivo: as notas chegam mais tarde
const char *game_diff_name(int diff);
const char *game_diff_info(int diff);
void game_config(int diff, int players); // chame antes de game_start
uint32_t game_score(void); // do jogador 1
void game_start(void); // a faixa já foi iniciada pelo chamador
// in[0] jogador 1, in[1] jogador 2. false quando mostra o resultado.
bool game_update(const GameInput in[2]);
void game_draw(const char *title);
void game_set_veil(bool light); // véu mais leve quando o fundo é o quarto

#endif
