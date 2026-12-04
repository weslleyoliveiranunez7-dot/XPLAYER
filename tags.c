#include "tags.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
	TEXT_FRAME_MAX = 512, // bytes lidos de um quadro de texto
	APIC_HEAD_MAX = 512, // bytes lidos do começo de um quadro de capa, para achar onde a imagem começa
	COVER_MAX = 8 * 1024 * 1024,
};

static uint32_t synchsafe(const uint8_t *p)
{
	return (uint32_t)(p[0] & 0x7F) << 21 | (uint32_t)(p[1] & 0x7F) << 14 | (uint32_t)(p[2] & 0x7F) << 7 | (p[3] & 0x7F);
}

static uint32_t be32(const uint8_t *p)
{
	return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

// Acrescenta um ponto de código em UTF-8, se couber (deixa 1 byte para o '\0').
static size_t put_utf8(char *out, size_t capacity, size_t n, uint32_t cp)
{
	uint8_t bytes[4];
	size_t length;
	if (cp < 0x80) {
		bytes[0] = (uint8_t)cp;
		length = 1;
	} else if (cp < 0x800) {
		bytes[0] = (uint8_t)(0xC0 | cp >> 6);
		bytes[1] = (uint8_t)(0x80 | (cp & 0x3F));
		length = 2;
	} else if (cp < 0x10000) {
		bytes[0] = (uint8_t)(0xE0 | cp >> 12);
		bytes[1] = (uint8_t)(0x80 | (cp >> 6 & 0x3F));
		bytes[2] = (uint8_t)(0x80 | (cp & 0x3F));
		length = 3;
	} else {
		bytes[0] = (uint8_t)(0xF0 | cp >> 18);
		bytes[1] = (uint8_t)(0x80 | (cp >> 12 & 0x3F));
		bytes[2] = (uint8_t)(0x80 | (cp >> 6 & 0x3F));
		bytes[3] = (uint8_t)(0x80 | (cp & 0x3F));
		length = 4;
	}
	if (n + length + 1 > capacity)
		return n;
	memcpy(out + n, bytes, length);
	return n + length;
}

static void trim(char *s)
{
	size_t n = strlen(s);
	while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\r' || s[n - 1] == '\n'))
		s[--n] = '\0';
}

// Texto de um quadro: o primeiro byte é a codificação (0 Latin-1, 1 UTF-16 com BOM, 2 UTF-16 BE, 3 UTF-8).
static void decode_text(char *out, size_t capacity, const uint8_t *p, size_t length)
{
	size_t n = 0;
	out[0] = '\0';
	if (length < 1)
		return;
	const uint8_t encoding = p[0];
	p++;
	length--;
	if (encoding == 0 || encoding == 3) {
		for (size_t i = 0; i < length && p[i]; i++) {
			if (encoding == 0 || p[i] < 0x80)
				n = put_utf8(out, capacity, n, p[i]);
			else if (n < capacity - 1)
				out[n++] = (char)p[i]; // UTF-8 já pronto: copia byte a byte
		}
	} else {
		bool little = false;
		if (length >= 2 && p[0] == 0xFF && p[1] == 0xFE) {
			little = true;
			p += 2;
			length -= 2;
		} else if (length >= 2 && p[0] == 0xFE && p[1] == 0xFF) {
			p += 2;
			length -= 2;
		}
		for (size_t i = 0; i + 1 < length; i += 2) {
			uint32_t unit = little ? (uint32_t)(p[i] | p[i + 1] << 8) : (uint32_t)(p[i] << 8 | p[i + 1]);
			if (unit == 0)
				break;
			if (unit >= 0xD800 && unit < 0xDC00 && i + 3 < length) {
				const uint32_t low = little ? (uint32_t)(p[i + 2] | p[i + 3] << 8) : (uint32_t)(p[i + 2] << 8 | p[i + 3]);
				if (low >= 0xDC00 && low < 0xE000) {
					unit = 0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00);
					i += 2;
				}
			}
			n = put_utf8(out, capacity, n, unit);
		}
	}
	out[n] = '\0';
	trim(out);
}

static uint16_t first_number(const char *s)
{
	return (uint16_t)atoi(s);
}

// Onde a imagem começa num quadro de capa: depois do tipo MIME (ou do formato de 3 letras, na v2.2), do tipo da
// imagem e da descrição. Devolve o deslocamento dentro do quadro, ou 0 se estiver estranho.
static uint32_t apic_data_offset(const uint8_t *p, size_t length, bool v22, uint8_t *picture_type)
{
	if (length < 6)
		return 0;
	const uint8_t encoding = p[0];
	size_t i = 1;
	if (v22) {
		i += 3;
	} else {
		while (i < length && p[i])
			i++;
		i++;
	}
	if (i >= length)
		return 0;
	*picture_type = p[i++];
	if (encoding == 1 || encoding == 2) {
		while (i + 1 < length && !(p[i] == 0 && p[i + 1] == 0))
			i += 2;
		i += 2;
	} else {
		while (i < length && p[i])
			i++;
		i++;
	}
	return i < length ? (uint32_t)i : 0;
}

static void read_v2(FILE *file, TagInfo *info)
{
	uint8_t head[10];
	if (fseek(file, 0, SEEK_SET) != 0 || fread(head, 1, 10, file) != 10 || memcmp(head, "ID3", 3) != 0)
		return;
	const unsigned version = head[3];
	if (version < 2 || version > 4)
		return;
	const uint32_t size = synchsafe(head + 6);
	uint32_t end = 10 + size;
	info->audio_off = end + ((head[5] & 0x10) && version == 4 ? 10 : 0);
	uint32_t pos = 10;
	if ((head[5] & 0x40) && version >= 3) {
		uint8_t ext[4];
		if (fseek(file, 10, SEEK_SET) != 0 || fread(ext, 1, 4, file) != 4)
			return;
		pos += version == 4 ? synchsafe(ext) : 4 + be32(ext);
	}
	const bool v22 = version == 2;
	const uint32_t id_bytes = v22 ? 3 : 4;
	const uint32_t header_bytes = v22 ? 6 : 10;
	uint8_t best_type = 255;
	while (pos + header_bytes <= end) {
		uint8_t fh[10];
		if (fseek(file, (long)pos, SEEK_SET) != 0 || fread(fh, 1, header_bytes, file) != header_bytes || fh[0] == 0)
			break;
		uint32_t length;
		if (v22)
			length = (uint32_t)fh[3] << 16 | (uint32_t)fh[4] << 8 | fh[5];
		else
			length = version == 4 ? synchsafe(fh + 4) : be32(fh + 4);
		if (length == 0 || pos + header_bytes + length > end)
			break;
		char id[5] = { 0 };
		memcpy(id, fh, id_bytes);
		const uint32_t body = pos + header_bytes;
		pos = body + length;

		char *target = NULL;
		bool is_year = false;
		bool is_track = false;
		if (!strcmp(id, "TIT2") || !strcmp(id, "TT2"))
			target = info->title;
		else if (!strcmp(id, "TPE1") || !strcmp(id, "TP1"))
			target = info->artist;
		else if (!strcmp(id, "TPE2") || !strcmp(id, "TP2"))
			target = info->album_artist;
		else if (!strcmp(id, "TALB") || !strcmp(id, "TAL"))
			target = info->album;
		else if (!strcmp(id, "TYER") || !strcmp(id, "TYE") || !strcmp(id, "TDRC"))
			is_year = true;
		else if (!strcmp(id, "TRCK") || !strcmp(id, "TRK"))
			is_track = true;
		if (target || is_year || is_track) {
			uint8_t buf[TEXT_FRAME_MAX];
			const size_t want = length < sizeof buf ? length : sizeof buf;
			if (fseek(file, (long)body, SEEK_SET) != 0 || fread(buf, 1, want, file) != want)
				continue;
			char text[TAG_TEXT_BYTES];
			decode_text(text, sizeof text, buf, want);
			if (target)
				memcpy(target, text, sizeof text);
			else if (is_year && !info->year)
				info->year = first_number(text);
			else if (is_track && !info->number)
				info->number = first_number(text);
		} else if (!strcmp(id, "APIC") || !strcmp(id, "PIC")) {
			uint8_t buf[APIC_HEAD_MAX];
			const size_t want = length < sizeof buf ? length : sizeof buf;
			if (fseek(file, (long)body, SEEK_SET) != 0 || fread(buf, 1, want, file) != want)
				continue;
			uint8_t type = 0;
			const uint32_t skip = apic_data_offset(buf, want, v22, &type);
			// Prefere a capa da frente (tipo 3); senão, a primeira.
			if (skip && length - skip <= COVER_MAX && (best_type == 255 || (type == 3 && best_type != 3))) {
				best_type = type;
				info->cover_off = body + skip;
				info->cover_len = length - skip;
			}
		}
	}
}

static void v1_field(char *out, const uint8_t *p, size_t length)
{
	size_t n = 0;
	char tmp[31] = { 0 };
	for (size_t i = 0; i < length && p[i]; i++)
		tmp[i] = (char)p[i];
	for (size_t i = 0; tmp[i]; i++)
		n = put_utf8(out, TAG_TEXT_BYTES, n, (unsigned char)tmp[i]);
	out[n] = '\0';
	trim(out);
}

static void read_v1(FILE *file, TagInfo *info)
{
	uint8_t t[128];
	if (fseek(file, -128, SEEK_END) != 0 || fread(t, 1, 128, file) != 128 || memcmp(t, "TAG", 3) != 0)
		return;
	if (!info->title[0])
		v1_field(info->title, t + 3, 30);
	if (!info->artist[0])
		v1_field(info->artist, t + 33, 30);
	if (!info->album[0])
		v1_field(info->album, t + 63, 30);
	if (!info->year) {
		char y[5] = { 0 };
		memcpy(y, t + 93, 4);
		info->year = first_number(y);
	}
	if (!info->number && t[125] == 0 && t[126] != 0)
		info->number = t[126];
}

bool tags_read(const char *path, TagInfo *info)
{
	memset(info, 0, sizeof *info);
	FILE *const file = fopen(path, "rb");
	if (!file)
		return false;
	read_v2(file, info);
	read_v1(file, info);
	fclose(file);
	return true;
}
