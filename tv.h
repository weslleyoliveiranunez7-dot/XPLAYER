// A TV de tubo (teste): lê game:/tv/{abertura,chamadas,videos}/*.xtv (vídeo MJPEG) e o .mp3 de mesmo nome (áudio).
// O áudio toca pelo motor do XPlayer (vaga TV_TRACK); o relógio do vídeo é player_position().
#ifndef XPLAYER_TV_H
#define XPLAYER_TV_H

#include <stdbool.h>
#include <stdint.h>

#include "xsdk/texture.h"

typedef struct {
	bool up, down, a, b, y;
} TvPad;

// Entra na TV: lê as pastas e abre a thread de vídeo. false se faltou memória/thread (a TV não abre).
bool tv_open(void);
// Para tudo e devolve a memória. Seguro chamar sem tv_open.
void tv_close(void);
// Uma vez por quadro. Devolve true quando o usuário pediu para sair da TV (B na lista).
bool tv_update(const TvPad *pad);
void tv_draw(float width, float height);
// true enquanto um vídeo toca ou está carregando (o app não deve mexer na música).
bool tv_busy(void);

// TV ligada dentro do quarto: 2 s de cores, depois chamada -> episódio -> chamada no meio -> resto do episódio -> outro
// episódio... (a abertura não toca). false se não há episódio em tv/videos.
bool tv_room_start(void);
// true durante os 2 s de cores logo ao ligar (o quarto desenha as barras no vidro).
bool tv_room_bars(void);
// Uma vez por quadro. false quando deu erro (desligue com tv_close).
bool tv_room_update(void);
// Imagem atual para desenhar na tela 3D; NULL enquanto carrega.
const XsdkTexture *tv_frame(void);

#endif
