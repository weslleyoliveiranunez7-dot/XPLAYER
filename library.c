#include <strings.h>
#include "library.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "stb_image.h"
#include "tags.h"

enum {
	MAX_DEPTH = 3,
	MAX_IMAGE_SIDE = 4096,
	MAX_IMAGE_PIXELS = 16 * 1000 * 1000,
	SAMPLES = 4, // amostras por eixo, por pixel da capa reduzida
};

static const uint32_t DEFAULT_ACCENT = 0xFF36A9E8;
static const char *const roots[] = { "usb:/Music", "hdd:/Music", "game:/music" };
static const char *const cover_names[] = { "cover.jpg", "folder.jpg", "front.jpg", "album.jpg", "cover.png", "folder.png",
	"Cover.jpg", "Folder.jpg", "AlbumArt.jpg" };

Track *tracks;
uint32_t hidden_first, hidden_count;
uint32_t track_count;
Album *albums;
uint32_t album_count;
Artist *artists;
uint32_t artist_count;
uint32_t *song_order;

static uint32_t ready;
static uint32_t progress;

bool library_ready(void) { return __atomic_load_n(&ready, __ATOMIC_ACQUIRE) != 0; }
uint32_t library_progress(void) { return __atomic_load_n(&progress, __ATOMIC_ACQUIRE); }

// ---------------------------------------------------------------------------------------------------------------
// Varredura

static bool join_path(char *out, size_t capacity, const char *dir, const char *name)
{
	const size_t a = strlen(dir);
	const size_t b = strlen(name);
	if (a + 1 + b + 1 > capacity)
		return false;
	memcpy(out, dir, a);
	out[a] = '/';
	memcpy(out + a + 1, name, b + 1);
	return true;
}

static bool is_mp3(const char *name)
{
	const char *const dot = strrchr(name, '.');
	return dot && strlen(dot) == 4 && tolower((unsigned char)dot[1]) == 'm' && tolower((unsigned char)dot[2]) == 'p' &&
		dot[3] == '3';
}

static void copy_text(char *out, const char *in)
{
	snprintf(out, TEXT_BYTES, "%.*s", TEXT_BYTES - 1, in);
}

// O nome da pasta que tem o arquivo: serve de álbum quando a tag não tem.
static void folder_of(const char *path, char *out)
{
	const char *end = strrchr(path, '/');
	out[0] = '\0';
	if (!end)
		return;
	const char *start = end;
	while (start > path && start[-1] != '/' && start[-1] != ':')
		start--;
	const size_t n = (size_t)(end - start);
	if (n > 0 && n < TEXT_BYTES) {
		memcpy(out, start, n);
		out[n] = '\0';
	}
}

static void add_track(const char *path, const char *file_name)
{
	Track *const t = &tracks[track_count];
	TagInfo tag;
	snprintf(t->path, sizeof t->path, "%s", path);
	tags_read(path, &tag);
	if (tag.title[0]) {
		copy_text(t->title, tag.title);
	} else {
		snprintf(t->title, sizeof t->title, "%.*s", (int)sizeof t->title - 1, file_name);
		char *const dot = strrchr(t->title, '.');
		if (dot)
			*dot = '\0';
	}
	copy_text(t->artist, tag.artist[0] ? tag.artist : tag.album_artist);
	copy_text(t->album_artist, tag.album_artist[0] ? tag.album_artist : tag.artist);
	if (!t->artist[0]) {
		copy_text(t->artist, "Artista desconhecido");
		copy_text(t->album_artist, "Artista desconhecido");
	}
	if (tag.album[0])
		copy_text(t->album, tag.album);
	else
		folder_of(path, t->album);
	if (!t->album[0])
		copy_text(t->album, "Álbum desconhecido");
	t->year = tag.year;
	t->number = tag.number;
	t->audio_off = tag.audio_off;
	t->cover_off = tag.cover_off;
	t->cover_len = tag.cover_len;
	track_count++;
	__atomic_store_n(&progress, track_count, __ATOMIC_RELEASE);
}

static void scan(const char *dir, uint32_t depth)
{
	DIR *const folder = opendir(dir);
	if (!folder)
		return;
	const struct dirent *entry;
	while (track_count < MAX_TRACKS && (entry = readdir(folder)) != NULL) {
		if (entry->d_name[0] == '.')
			continue;
		char path[PATH_BYTES];
		struct stat info;
		if (!join_path(path, sizeof path, dir, entry->d_name) || stat(path, &info) != 0)
			continue;
		if (S_ISDIR(info.st_mode)) {
			if (strcasecmp(entry->d_name, "Elyndra") == 0)
				continue; // músicas do jogo: fora da biblioteca (ver hidden_first)
			if (depth < MAX_DEPTH)
				scan(path, depth + 1);
		} else if (is_mp3(entry->d_name)) {
			add_track(path, entry->d_name);
		}
	}
	closedir(folder);
}

// ---------------------------------------------------------------------------------------------------------------
// Ordem e agrupamento

static int compare_text(const char *x, const char *y)
{
	for (; *x && *y; x++, y++) {
		const int cx = tolower((unsigned char)*x);
		const int cy = tolower((unsigned char)*y);
		if (cx != cy)
			return cx - cy;
	}
	return (unsigned char)*x - (unsigned char)*y;
}

static int compare_tracks(const void *a, const void *b)
{
	const Track *x = a;
	const Track *y = b;
	int c = compare_text(x->album_artist, y->album_artist);
	if (!c)
		c = compare_text(x->album, y->album);
	if (!c)
		c = (int)x->number - (int)y->number;
	if (!c)
		c = compare_text(x->title, y->title);
	return c;
}

static int compare_songs(const void *a, const void *b)
{
	return compare_text(tracks[*(const uint32_t *)a].title, tracks[*(const uint32_t *)b].title);
}

static void group(void)
{
	for (uint32_t i = 0; i < track_count; i++) {
		const Track *const t = &tracks[i];
		const bool new_artist = artist_count == 0 || compare_text(artists[artist_count - 1].name, t->album_artist) != 0;
		const bool new_album = new_artist || compare_text(albums[album_count - 1].name, t->album) != 0;
		if (new_artist && artist_count < MAX_ARTISTS) {
			Artist *const a = &artists[artist_count++];
			copy_text(a->name, t->album_artist);
			a->first_album = album_count;
		}
		if (new_album && album_count < MAX_ALBUMS) {
			Album *const a = &albums[album_count++];
			copy_text(a->name, t->album);
			copy_text(a->artist, t->album_artist);
			a->first = i;
			a->artist_index = artist_count - 1;
			a->cover_track = i;
			a->accent = DEFAULT_ACCENT;
			artists[artist_count - 1].album_count++;
		}
		Album *const a = &albums[album_count - 1];
		Artist *const r = &artists[artist_count - 1];
		a->count++;
		r->track_count++;
		if (!a->year)
			a->year = t->year;
		if (tracks[a->cover_track].cover_len == 0 && t->cover_len > 0)
			a->cover_track = i;
		tracks[i].album_index = album_count - 1;
	}
}

uint32_t library_thread(void *context)
{
	(void)context;
	tracks = calloc(MAX_TRACKS + 1, sizeof *tracks); // +1: vaga TV_TRACK
	albums = calloc(MAX_ALBUMS, sizeof *albums);
	artists = calloc(MAX_ARTISTS, sizeof *artists);
	song_order = calloc(MAX_TRACKS, sizeof *song_order);
	if (tracks && albums && artists && song_order) {
		for (uint32_t i = 0; i < sizeof roots / sizeof roots[0]; i++)
			scan(roots[i], 0);
		qsort(tracks, track_count, sizeof *tracks, compare_tracks);
		group();
		for (uint32_t i = 0; i < track_count; i++)
			song_order[i] = i;
		qsort(song_order, track_count, sizeof *song_order, compare_songs);
		// Músicas do Elyndra: lidas depois e deixadas fora de track_count (só o Switch toca).
		const uint32_t shown = track_count;
		for (uint32_t i = 0; i < sizeof roots / sizeof roots[0]; i++) {
			char dir[PATH_BYTES];
			if (join_path(dir, sizeof dir, roots[i], "Elyndra"))
				scan(dir, 1);
		}
		hidden_first = shown, hidden_count = track_count - shown;
		track_count = shown;
	}
	__atomic_store_n(&ready, 1, __ATOMIC_RELEASE);
	return 0;
}

// ---------------------------------------------------------------------------------------------------------------
// Capas

static uint8_t *read_file_range(const char *path, uint32_t offset, uint32_t length, uint32_t *got)
{
	FILE *const file = fopen(path, "rb");
	if (!file)
		return NULL;
	if (length == 0) {
		fseek(file, 0, SEEK_END);
		const long size = ftell(file);
		length = size > 0 && size < 8 * 1024 * 1024 ? (uint32_t)size : 0;
	}
	uint8_t *buffer = length ? malloc(length) : NULL;
	if (buffer && (fseek(file, (long)offset, SEEK_SET) != 0 || fread(buffer, 1, length, file) != length)) {
		free(buffer);
		buffer = NULL;
	}
	fclose(file);
	*got = buffer ? length : 0;
	return buffer;
}

static uint32_t clamp255(float v)
{
	return v < 0.0f ? 0 : (v > 255.0f ? 255 : (uint32_t)v);
}

// Reduz o centro quadrado da imagem para COVER_SIZE^2, por média de SAMPLES x SAMPLES amostras.
static bool decode_cover(const uint8_t *data, uint32_t length, uint32_t *pixels, uint32_t *accent)
{
	int w = 0;
	int h = 0;
	int n = 0;
	if (!stbi_info_from_memory(data, (int)length, &w, &h, &n) || w < 8 || h < 8 || w > MAX_IMAGE_SIDE ||
		h > MAX_IMAGE_SIDE || (long)w * h > MAX_IMAGE_PIXELS)
		return false;
	uint8_t *const rgba = stbi_load_from_memory(data, (int)length, &w, &h, &n, 4);
	if (!rgba)
		return false;
	const int side = w < h ? w : h;
	const int ox = (w - side) / 2;
	const int oy = (h - side) / 2;
	const float scale = (float)side / (float)COVER_SIZE;
	uint32_t sum[3] = { 0, 0, 0 };
	for (int y = 0; y < COVER_SIZE; y++) {
		for (int x = 0; x < COVER_SIZE; x++) {
			uint32_t acc[3] = { 0, 0, 0 };
			for (int j = 0; j < SAMPLES; j++) {
				for (int i = 0; i < SAMPLES; i++) {
					int sx = ox + (int)(((float)x + ((float)i + 0.5f) / SAMPLES) * scale);
					int sy = oy + (int)(((float)y + ((float)j + 0.5f) / SAMPLES) * scale);
					if (sx >= w)
						sx = w - 1;
					if (sy >= h)
						sy = h - 1;
					const uint8_t *const p = rgba + ((size_t)sy * (size_t)w + (size_t)sx) * 4;
					acc[0] += p[0];
					acc[1] += p[1];
					acc[2] += p[2];
				}
			}
			const uint32_t r = acc[0] / (SAMPLES * SAMPLES);
			const uint32_t g = acc[1] / (SAMPLES * SAMPLES);
			const uint32_t b = acc[2] / (SAMPLES * SAMPLES);
			pixels[y * COVER_SIZE + x] = 0xFF000000u | r << 16 | g << 8 | b;
			sum[0] += r;
			sum[1] += g;
			sum[2] += b;
		}
	}
	stbi_image_free(rgba);
	// A cor de destaque: a média, mais saturada e clareada até um brilho que lê bem sobre o fundo escuro.
	const float count = (float)(COVER_SIZE * COVER_SIZE);
	float c[3] = { (float)sum[0] / count, (float)sum[1] / count, (float)sum[2] / count };
	const float gray = (c[0] + c[1] + c[2]) / 3.0f;
	float peak = 1.0f;
	for (int k = 0; k < 3; k++) {
		c[k] = gray + (c[k] - gray) * 1.6f;
		if (c[k] < 0.0f)
			c[k] = 0.0f;
		if (c[k] > peak)
			peak = c[k];
	}
	const float lift = 200.0f / peak;
	*accent = 0xFF000000u | clamp255(c[0] * lift) << 16 | clamp255(c[1] * lift) << 8 | clamp255(c[2] * lift);
	return true;
}

bool library_load_cover(uint32_t album, uint32_t *pixels, uint32_t *accent)
{
	if (album >= album_count)
		return false;
	const Track *const t = &tracks[albums[album].cover_track];
	uint32_t length = 0;
	if (t->cover_len > 0) {
		uint8_t *const data = read_file_range(t->path, t->cover_off, t->cover_len, &length);
		if (data) {
			const bool ok = decode_cover(data, length, pixels, accent);
			free(data);
			if (ok)
				return true;
		}
	}
	// Sem capa na tag (ou ilegível): uma imagem na pasta.
	char dir[PATH_BYTES];
	snprintf(dir, sizeof dir, "%s", t->path);
	char *const slash = strrchr(dir, '/');
	if (!slash)
		return false;
	*slash = '\0';
	for (uint32_t i = 0; i < sizeof cover_names / sizeof cover_names[0]; i++) {
		char path[PATH_BYTES];
		if (!join_path(path, sizeof path, dir, cover_names[i]))
			continue;
		uint8_t *const data = read_file_range(path, 0, 0, &length);
		if (!data)
			continue;
		const bool ok = decode_cover(data, length, pixels, accent);
		free(data);
		if (ok)
			return true;
	}
	return false;
}
