// Pranchas do jogo de ritmo: 4 embutidas e, se existir, game:/prancha.png (até 1024x2048).
#ifndef XPLAYER_BOARD_H
#define XPLAYER_BOARD_H
#include "xsdk/texture.h"
void board_step(int delta);
const char *board_name(void);
// A textura da prancha escolhida e a faixa horizontal dela; NULL se não carregou.
const XsdkTexture *board_texture(float *u0, float *u1);
#endif
