// As telas e o controle do xplayer: biblioteca (álbuns, artistas, músicas, fila), detalhe do álbum e Reproduzindo agora.
#ifndef XPLAYER_APP_H
#define XPLAYER_APP_H

#include <stdint.h>

// Roda até o usuário sair (segurar Back) ou o título ser deixado pelo Guide.
void app_run(uint32_t width, uint32_t height);

#endif
