// Leitor de tags ID3 (v2.2, v2.3, v2.4 e v1) de um MP3: título, artista, álbum, ano, faixa e onde está a capa.
// Só C padrão, sem nada do xsdk: dá para testar no PC.
#ifndef XPLAYER_TAGS_H
#define XPLAYER_TAGS_H

#include <stdbool.h>
#include <stdint.h>

enum {
	TAG_TEXT_BYTES = 64,
};

typedef struct {
	char title[TAG_TEXT_BYTES];
	char artist[TAG_TEXT_BYTES];
	char album_artist[TAG_TEXT_BYTES];
	char album[TAG_TEXT_BYTES];
	uint16_t year;
	uint16_t number; // número da faixa no álbum, 0 se não houver
	uint32_t audio_off; // onde o áudio começa (depois da tag ID3v2)
	uint32_t cover_off; // onde estão os bytes da imagem da capa dentro do arquivo
	uint32_t cover_len; // 0 se a tag não tem capa
} TagInfo;

// Preenche info (zerado antes). Devolve false só se o arquivo não abre.
bool tags_read(const char *path, TagInfo *info);

#endif
