// MY ROOM 2000s: o quarto em primeira pessoa, um módulo do XPlayer (não é outro app).
// Fase 1: quarto vazio, câmera em primeira pessoa, abre e fecha pelo menu.
// Fase 2: paredes, piso, teto, porta e janela. Tudo é desenhado com ui_quad4 (polígonos projetados), sem modelos.
#ifndef XPLAYER_ROOM_H
#define XPLAYER_ROOM_H

#include <stdbool.h>
#include <stdint.h>

#include "xsdk/texture.h"

// move/strafe/turn/look vão de -1 a 1 (D-pad hoje; trocar por analógico depois é só preencher estes campos).
typedef struct {
	float move; // +1 anda para frente
	float strafe; // +1 anda para a direita
	float turn; // +1 gira para a direita
	float look; // +1 olha para cima
	bool up, down; // navegação do menu de pausa
	bool a, menu, y; // A confirma; menu = B ou Start (abre/fecha a pausa); Y mostra/esconde as dicas
	float rotate; // objeto na mão: +1 RB, -1 LB
	float strafe_stick; // andar de lado só pelo analógico (enquanto segura um objeto)
	bool left, right; // D-pad (um toque cada): celular e Game Boy
	float gas; // v56: RT segurado = +1 (acelera), LT = -1 (freia/ré); só kart e carro usam
} RoomPad;

// Entra no quarto (câmera na porta). false só se faltar algo; hoje não aloca nada.
bool room_open(void);
// v46: painel ADM do menu inicial (mod menu): comandos de teste e resumo do estado.
void room_admin(int cmd);
void room_admin_status(char *out, int n);
void room_close(void);
// Uma vez por quadro. Devolve true quando o usuário escolheu "Sair do quarto".
bool room_update(const RoomPad *pad);
void room_draw(float width, float height);

// Música pedida pelo Switch (parte do caminho; "" = pausar) uma vez; NULL se não há pedido.
const char *room_song_request(void);

// true uma vez quando o jogador apertou A olhando para a TV de tubo.
bool room_tv_requested(void);
// true uma vez quando o jogador apertou A na Jukebox: tocar uma música sorteada.
bool room_jukebox_request(void);

// A estante mostra os álbuns da biblioteca: o app entrega capa (pode ser NULL), nome, artista e cor.
typedef struct {
	const XsdkTexture *cover;
	const char *name;
	const char *artist;
	uint32_t color; // 0xAARRGGBB
} RoomAlbum;
typedef void (*RoomAlbumFn)(uint32_t index, RoomAlbum *out);
void room_set_albums(uint32_t count, RoomAlbumFn get);
// Estado da música para a vitrola (disco gira, agulha desce e avança). Chamar todo quadro com o quarto aberto.
void room_set_music(bool playing, int32_t album, float progress); // album -1: nenhum
bool room_vinyl_started(void); // true uma vez quando a mão começa a mexer: desligue a TV e pause a música
int32_t room_vinyl_placed(void); // uma vez, quando o jogador baixa a agulha: toque (ou continue) este álbum; senão -1
// TV de tubo 3D: room_tv_requested() pede para ligar/desligar; o app informa o estado e a imagem todo quadro.
void room_set_tv(bool on, const XsdkTexture *frame);
// true nos 2 s de cores de teste logo ao ligar (frame NULL): desenha as barras no vidro.
void room_set_tv_bars(bool on);

// Guitarra no suporte: A olhando para ela pega e afina; ao terminar room_guitar_ready() dá true uma vez e o app começa o jogo
// de ritmo por cima do quarto. Chame room_update() todo quadro durante o jogo e room_set_guitar() com os trastes apertados.
// Ao sair ou acabar, room_guitar_put() roda a animação de verificar e guardar (e volta o controle no quarto).
bool room_guitar_ready(void);
void room_guitar_put(void);
void room_set_guitar(uint32_t held, bool strum); // held: bits 0 a 4 = LT LB RB RT A

// Rádio em cima do amplificador: A olhando para ele abaixa a câmera até o aparelho. Enquanto room_radio_active() o app
// repassa o controle ao modo rádio (menos B, que volta) e informa o estado todo quadro com room_set_radio().
// touch: 1 girando o volume, 2 girando a sintonia, 0 nada (a mão do jogador segue o botão).
bool room_radio_active(void);
bool room_radio_opened(void); // true uma vez ao chegar ao rádio: o app monta a lista de rádios
void room_set_radio(const char *name, const char *info, int volume, float tune, bool on, bool searching, int index, int count, int touch);

#ifdef ROOM_PREVIEW
void room_preview_games(void);
void room_preview_set(float x, float z, float yaw, float pitch, bool paused, uint32_t frame);
#endif

#endif
