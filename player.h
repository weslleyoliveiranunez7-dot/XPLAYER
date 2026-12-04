// O motor de áudio: toca uma faixa de tracks[] por vez. Veja player.c.
#ifndef XPLAYER_PLAYER_H
#define XPLAYER_PLAYER_H

#include <stdbool.h>
#include <stdint.h>

#include "xsdk/kernel.h"

bool player_open(void);
void player_close(void);
void player_start(uint32_t track);
void player_stop(void);
void player_start_radio(uint32_t station); // índice de radio_get()
int32_t player_radio(void); // rádio pedida, ou -1
uint32_t player_radio_state(void); // 0 nada, 1 conectando, 2 ao vivo, 3 falhou ou caiu
void player_toggle_pause(void);
bool player_paused(void);
uint32_t player_elapsed_s(void);
uint32_t player_duration_s(void);
// early: com crossfade ligado e outra faixa a seguir, avisa antes para as duas se misturarem.
bool player_finished(bool early);
void player_start_fade(uint32_t track);
void player_set_fade(uint32_t seconds); // 0 a 4
void player_set_eq(uint32_t band, int level); // 0 graves, 1 médios, 2 agudos; -4 a 4 (2 dB cada)
uint32_t player_position(void); // amostras de 48 kHz tocadas da faixa
// Análise a cada 1024 amostras (guarda as últimas 512): força do ataque e a banda que mais subiu (0 a 2).
uint32_t player_hop_count(void);
void player_hop(uint32_t i, float *flux, int *band);
uint32_t player_volume(void);
void player_set_volume(uint32_t percent);
void thread_join(HANDLE thread, const char *name);

#endif
