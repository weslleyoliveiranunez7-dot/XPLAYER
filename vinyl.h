// Modo Vinil: caixa de discos, abertura da capa, disco indo para o prato e toca-discos. Só aparência; o áudio fica em player.c.
#ifndef XPLAYER_VINYL_H
#define XPLAYER_VINYL_H

#include <stdbool.h>
#include <stdint.h>

#include "xsdk/texture.h"

enum { VINYL_HALF = 8, VINYL_WINDOW = 2 * VINYL_HALF + 1 };

typedef struct {
	const XsdkTexture *cover; // pode ser NULL (usa fallback)
	uint32_t fallback;
	uint32_t accent;
	bool valid;
} VinylSleeve;

// Uma vez por quadro, mesmo fora da tela.
void vinyl_update(bool playing);
// Desenha a cena toda. window[VINYL_HALF] é o álbum sel; os vizinhos são sel-8..sel+8. disc é o que vai no prato.
void vinyl_draw(const VinylSleeve window[VINYL_WINDOW], int32_t sel, const VinylSleeve *disc, float progress);
const char *vinyl_state(void); // PRONTO, INICIANDO, TOCANDO, PAUSANDO ou PAUSADO

float vinyl_phase(void); // 0 = caixa de discos; 1 = disco no prato; no meio = animação
bool vinyl_busy(void); // animação em andamento
void vinyl_start(void); // pega o disco escolhido e coloca no prato
void vinyl_lift(void); // tira o disco do prato e volta à caixa (pause antes!)
void vinyl_enter(bool has_track); // ao entrar no modo: com música vai ao prato, sem música abre a caixa
bool vinyl_take_placed(void); // true uma vez quando o disco acaba de assentar: comece a tocar

#endif
