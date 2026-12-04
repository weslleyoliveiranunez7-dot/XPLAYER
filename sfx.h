// Sons curtos de interação do quarto (pegar, soltar, TV, agulha, celular), sintetizados na partida: sem arquivos.
// sfx_play só na thread principal; sfx_mix só no alimentador de áudio (player.c).
#ifndef XPLAYER_SFX_H
#define XPLAYER_SFX_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { SFX_PICK, SFX_DROP, SFX_TV_ON, SFX_TV_OFF, SFX_NEEDLE, SFX_PHONE, SFX_BEEP, SFX_GO, SFX_ITEM, SFX_BOOST, SFX_FRUIT, SFX_FINISH, SFX_COUNT } Sfx;

// Gera os sons (antes das threads de áudio). false se faltou memória: os sons ficam mudos, o resto funciona.
bool sfx_init(void);
void sfx_free(void);
void sfx_play(Sfx sound);
// Chuva contínua (liga e desliga com suavidade) e um trovão distante. Tocam junto da música ou no silêncio.
void sfx_rain(bool on);
void sfx_thunder(void);
// Música de chip do Kart (sintetizada, sem arquivos): 0 a 5 = pistas, 6 = menu; -1 desliga (some com suavidade).
void sfx_music(int song);
// Soma os sons que estão tocando em n amostras dos canais esquerdo e direito. gain: 0 a 1 (acompanha o volume).
void sfx_mix(volatile float *left, volatile float *right, uint32_t n, float gain);

#endif
