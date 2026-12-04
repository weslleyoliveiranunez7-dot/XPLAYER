// A biblioteca: faixas com tags, álbuns e artistas, montada por uma thread enquanto a tela mostra o progresso.
#ifndef XPLAYER_LIBRARY_H
#define XPLAYER_LIBRARY_H

#include <stdbool.h>
#include <stdint.h>

enum {
	MAX_TRACKS = 2048,
	MAX_ALBUMS = 512,
	MAX_ARTISTS = 256,
	PATH_BYTES = 256,
	TEXT_BYTES = 64,
	COVER_SIZE = 128, // as capas ficam em COVER_SIZE x COVER_SIZE
	TV_TRACK = MAX_TRACKS, // vaga escondida de tracks[] para o áudio da TV (fora da biblioteca)
};

typedef struct {
	char path[PATH_BYTES];
	char title[TEXT_BYTES];
	char artist[TEXT_BYTES];
	char album[TEXT_BYTES];
	char album_artist[TEXT_BYTES];
	uint16_t year;
	uint16_t number;
	uint32_t audio_off;
	uint32_t cover_off;
	uint32_t cover_len;
	uint32_t album_index; // índice em albums
} Track;

// As faixas de um álbum ficam seguidas em tracks[], e os álbuns de um artista seguidos em albums[].
typedef struct {
	char name[TEXT_BYTES];
	char artist[TEXT_BYTES];
	uint32_t first; // primeira faixa
	uint32_t count;
	uint32_t artist_index;
	uint16_t year;
	uint32_t cover_track; // faixa de onde sai a capa
	uint32_t accent; // cor da capa, 0xAARRGGBB; vale o padrão até a capa ser lida
} Album;

typedef struct {
	char name[TEXT_BYTES];
	uint32_t first_album;
	uint32_t album_count;
	uint32_t track_count;
} Artist;

extern Track *tracks;
extern uint32_t track_count;
extern uint32_t hidden_first, hidden_count; // faixas escondidas (Elyndra) em tracks[hidden_first...], fora de track_count
extern Album *albums;
extern uint32_t album_count;
extern Artist *artists;
extern uint32_t artist_count;
extern uint32_t *song_order; // índices de tracks[] em ordem alfabética de título

// Corpo da thread que varre as pastas, lê as tags e agrupa (para xsdk_thread_create_on).
uint32_t library_thread(void *context);
bool library_ready(void);
uint32_t library_progress(void); // faixas lidas até agora

// Lê e reduz a capa do álbum para COVER_SIZE^2 pixels 0xAARRGGBB e calcula a cor de destaque. false se não tem capa.
bool library_load_cover(uint32_t album, uint32_t *pixels, uint32_t *accent);

#endif
