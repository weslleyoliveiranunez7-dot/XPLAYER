// As capas dos álbuns como texturas: uma thread decodifica os JPEG/PNG, a principal os envia à GPU, e um cache
// guarda as mais recentes.
#ifndef XPLAYER_COVERS_H
#define XPLAYER_COVERS_H

#include <stdbool.h>
#include <stdint.h>

#include "xsdk/kernel.h"
#include "xsdk/texture.h"

bool covers_open(void); // depois de a biblioteca estar pronta
void covers_close(void);
// A textura da capa, ou NULL se ainda não chegou (e então pede). Chamar a cada quadro em que a capa aparece.
const XsdkTexture *covers_get(uint32_t album, uint32_t frame);
// Sobe para a GPU as capas que a thread terminou. Uma vez por quadro.
void covers_update(uint32_t frame);

#endif
