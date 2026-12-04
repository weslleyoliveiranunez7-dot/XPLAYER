// Rádios na internet: catálogo (embutido + game:/radios.txt), busca do link MP3/HTTP e conexão. Veja radio.c.
#ifndef XPLAYER_RADIO_H
#define XPLAYER_RADIO_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
	char name[48];
	char genre[24];
	char city[24];
	char query[48]; // nome buscado no diretório radio-browser quando não há link
	char url[256]; // http://servidor:porta/caminho (MP3); https:// é tentado como http://; vazio: buscar
	bool dead; // sem fluxo http/MP3 (provado ao conectar): some das listas
} Station;

void radio_load(void); // monta o catálogo; chamar uma vez
uint32_t radio_count(void);
const Station *radio_get(uint32_t i);
// Abre o fluxo da rádio i e devolve o socket já depois dos cabeçalhos HTTP; -1 se falhou (radio_error diz por quê).
int radio_connect(uint32_t i);
const char *radio_error(void);
void radio_close(int fd);
uint32_t radio_dead_count(void); // quantas rádios foram tiradas da lista por não terem http/MP3
bool radio_contains(const char *text, const char *needle); // busca sem maiúsculas nem acentos; needle vazio: true

#endif
