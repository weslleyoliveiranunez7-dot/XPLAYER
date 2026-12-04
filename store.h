// Favoritas, playlists e configurações, salvas em game:/xplayer.dat (ao lado do .xex).
#ifndef XPLAYER_STORE_H
#define XPLAYER_STORE_H

#include <stdbool.h>
#include <stdint.h>

#include "library.h"

enum { LIST_COUNT = 5 }; // 0 = Favoritas; 1 a 4 = playlists
enum { SET_SHUFFLE, SET_REPEAT, SET_VOLUME, SET_WALL, SET_SHOW, SET_ANIMATE, SET_DIM, SET_MODE, SET_FADE, SET_BASS, SET_MID, SET_TREBLE, SET_SLEEP, SET_SYNC, SET_RECORD, SET_COUNT };

extern uint8_t store_mask[MAX_TRACKS]; // bit n: a faixa está na lista n

void store_load(int32_t settings[SET_COUNT]); // depois da biblioteca; mantém os padrões do que não achar
bool store_save(const int32_t settings[SET_COUNT]);

#endif
