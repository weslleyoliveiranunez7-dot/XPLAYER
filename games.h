// Jogos do HD para o estojo de CDs do quarto: lê o HDD1 (Games, Jogos, Xbox360, Content) e game:/jogos.txt.
#ifndef XPLAYER_GAMES_H
#define XPLAYER_GAMES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
	char name[40];
	char path[200]; // ex.: hdd:/Games/Halo3/default.xex
	bool package; // GOD/Arcade: aparece na lista, mas não é um .xex
} GameEntry;

void games_scan(void); // lê de novo (chamado ao abrir o estojo)
uint32_t games_count(void);
const GameEntry *games_get(uint32_t i);
// Abre o jogo i. Só volta se falhou (err recebe o motivo em português).
bool games_launch(uint32_t i, char *err, size_t err_size);

#ifdef ROOM_PREVIEW
void games_preview_fill(void);
#endif

#endif
