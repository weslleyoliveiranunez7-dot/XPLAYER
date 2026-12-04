// Wallpapers animados (walls/wNN.xpw: "XPW1", quadros, ms, e cada quadro como tamanho + JPEG; inteiros big-endian).
#ifndef XPLAYER_WALL_H
#define XPLAYER_WALL_H

#include <stdbool.h>
#include <stdint.h>

#include "xsdk/texture.h"

void wall_open(void);
void wall_close(void);
void wall_step(int32_t delta);
void wall_update(bool animate); // uma vez por quadro
const XsdkTexture *wall_texture(void); // NULL enquanto não há imagem
uint32_t wall_number(void); // 1 a wall_count(); 0 se não há
uint32_t wall_count(void);

#endif
