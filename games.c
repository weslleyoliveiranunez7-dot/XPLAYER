#include "games.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "xsdk/log.h"

// A chamada do sistema que abre outro .xex. Declarada fraca de propósito: o xsdk não documenta nenhuma função para
// isso (HANDOFF: não inventar nomes). Se o SDK não a oferecer, o endereço fica 0 e o estojo avisa em vez de travar.
extern uint32_t XLaunchNewImage(const char *path, uint32_t flags) __attribute__((weak));

#define MAX_GAMES 128
static GameEntry list[MAX_GAMES];
static uint32_t count;

static char lower(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }

static int compare_nocase(const char *a, const char *b)
{
	while (*a && lower(*a) == lower(*b))
		a++, b++;
	return (unsigned char)lower(*a) - (unsigned char)lower(*b);
}

static bool ends_with(const char *s, const char *suffix)
{
	const size_t n = strlen(s), m = strlen(suffix);
	return n >= m && compare_nocase(s + n - m, suffix) == 0;
}

static bool join(char *out, size_t size, const char *dir, const char *name)
{
	const size_t n = strlen(dir);
	return snprintf(out, size, "%s%s%s", dir, n && dir[n - 1] == '/' ? "" : "/", name) < (int)size;
}

static void add(const char *name, const char *path, bool package)
{
	for (uint32_t i = 0; i < count; i++)
		if (compare_nocase(list[i].path, path) == 0) {
			snprintf(list[i].name, sizeof list[i].name, "%.39s", name); // jogos.txt renomeia
			return;
		}
	if (count >= MAX_GAMES)
		return;
	snprintf(list[count].name, sizeof list[count].name, "%.39s", name);
	snprintf(list[count].path, sizeof list[count].path, "%.199s", path);
	list[count].package = package;
	count++;
}

static bool exists(const char *path)
{
	struct stat info;
	if (stat(path, &info) == 0)
		return true;
	FILE *const f = fopen(path, "rb"); // reserva: há sistemas em que stat falha
	if (f)
		fclose(f);
	return f != NULL;
}

static bool is_dir(const char *path) // abrir como pasta é mais confiável que stat
{
	DIR *const d = opendir(path);
	if (d)
		closedir(d);
	return d != NULL;
}

// default.xex de `dir`; senão o primeiro .xex. false se não há nenhum.
static bool find_xex(const char *dir, char *out, size_t size)
{
	if (join(out, size, dir, "default.xex") && exists(out))
		return true;
	DIR *const d = opendir(dir);
	if (!d)
		return false;
	const struct dirent *e;
	bool found = false;
	while (!found && (e = readdir(d)) != NULL)
		found = e->d_name[0] != '.' && ends_with(e->d_name, ".xex") && join(out, size, dir, e->d_name);
	closedir(d);
	return found;
}

// Também olha um nível abaixo (ex.: Games/Nome/Disco1/default.xex).
static bool find_xex_deep(const char *dir, char *out, size_t size)
{
	if (find_xex(dir, out, size))
		return true;
	DIR *const d = opendir(dir);
	if (!d)
		return false;
	const struct dirent *e;
	bool found = false;
	while (!found && (e = readdir(d)) != NULL) {
		char sub[200];
		found = e->d_name[0] != '.' && join(sub, sizeof sub, dir, e->d_name) && is_dir(sub) && find_xex(sub, out, size);
	}
	closedir(d);
	return found;
}

// <raiz>/<pasta>/default.xex (nome = pasta) e .xex soltos na própria raiz.
static void scan_games(const char *root)
{
	DIR *const d = opendir(root);
	if (!d)
		return;
	const struct dirent *e;
	while (count < MAX_GAMES && (e = readdir(d)) != NULL) {
		char path[200], xex[200], name[40];
		if (e->d_name[0] == '.' || !join(path, sizeof path, root, e->d_name))
			continue;
		if (is_dir(path)) {
			if (find_xex_deep(path, xex, sizeof xex)) {
				snprintf(name, sizeof name, "%.39s", e->d_name);
				add(name, xex, false);
			}
		} else if (ends_with(e->d_name, ".xex")) {
			snprintf(name, sizeof name, "%.*s", (int)(strlen(e->d_name) - 4 < 39 ? strlen(e->d_name) - 4 : 39), e->d_name);
			add(name, path, false);
		}
	}
	closedir(d);
}

// Nome guardado no cabeçalho do pacote (CON/LIVE/PIRS): UTF-16 big-endian em 0x411 (nome) ou 0x1691 (título).
static bool package_name(const char *path, char *out, size_t size)
{
	FILE *const f = fopen(path, "rb");
	if (!f)
		return false;
	unsigned char magic[4], raw[80];
	size_t n = 0;
	if (fread(magic, 1, 4, f) == 4 && (!memcmp(magic, "CON ", 4) || !memcmp(magic, "LIVE", 4) || !memcmp(magic, "PIRS", 4))) {
		static const long at[2] = { 0x411, 0x1691 };
		for (int k = 0; k < 2 && n == 0; k++) {
			if (fseek(f, at[k], SEEK_SET) != 0 || fread(raw, 1, sizeof raw, f) != sizeof raw)
				break;
			for (size_t i = 0; i + 1 < sizeof raw && n + 2 < size; i += 2) {
				const unsigned c = (unsigned)raw[i] << 8 | raw[i + 1];
				if (c == 0)
					break;
				if (c >= 32 && c < 127)
					out[n++] = (char)c;
				else if (c >= 0xA0 && c <= 0xFF && c != 0xAE) { // Latin-1 em UTF-8 (sem o símbolo de marca)
					out[n++] = (char)(0xC0 | c >> 6);
					out[n++] = (char)(0x80 | (c & 0x3F));
				}
			}
		}
	}
	fclose(f);
	out[n] = 0;
	return n > 0;
}

// Content/0000000000000000/<TITULO>/<tipo>/<pacote>: 00007000 = Games on Demand, 000D0000 = Arcade.
static void scan_content(const char *drive)
{
	static const char *const types[] = { "00007000", "000D0000" };
	char root[48];
	snprintf(root, sizeof root, "%s/Content/0000000000000000", drive);
	DIR *const d = opendir(root);
	if (!d)
		return;
	const struct dirent *e;
	while (count < MAX_GAMES && (e = readdir(d)) != NULL) {
		char title[200];
		if (e->d_name[0] == '.' || strlen(e->d_name) != 8 || !join(title, sizeof title, root, e->d_name))
			continue;
		for (int t = 0; t < 2; t++) {
			char dir[200];
			if (!join(dir, sizeof dir, title, types[t]))
				continue;
			DIR *const g = opendir(dir);
			if (!g)
				continue;
			const struct dirent *f;
			while ((f = readdir(g)) != NULL) {
				char path[200], name[40];
				if (f->d_name[0] == '.' || ends_with(f->d_name, ".data") || !join(path, sizeof path, dir, f->d_name) || is_dir(path))
					continue;
				if (!package_name(path, name, sizeof name))
					snprintf(name, sizeof name, "Jogo %.8s", e->d_name);
				add(name, path, true);
				break;
			}
			closedir(g);
		}
	}
	closedir(d);
}

// Aceita o formato da Aurora ("Hdd1:\Games\X\default.xex") e o do xsdk ("hdd:/Games/X/default.xex").
static void normalize(const char *in, char *out, size_t size)
{
	size_t n = 0;
	if (lower(in[0]) == 'h' && lower(in[1]) == 'd' && lower(in[2]) == 'd') {
		const char *rest = in + 3;
		if (*rest == '1')
			rest++;
		if (*rest == ':') {
			n = (size_t)snprintf(out, size, "hdd:");
			in = rest + 1;
		}
	}
	for (; *in && n + 1 < size; in++)
		out[n++] = *in == '\\' ? '/' : *in;
	out[n] = 0;
}

// game:/jogos.txt, uma linha por jogo:  Nome|Hdd1:\Games\Pasta\default.xex  (renomeia ou adiciona).
static void read_list(void)
{
	FILE *const f = fopen("game:/jogos.txt", "r");
	if (!f)
		return;
	char line[300];
	while (fgets(line, sizeof line, f)) {
		char *const bar = strchr(line, '|');
		if (!bar)
			continue;
		*bar = 0;
		char *const raw = bar + 1;
		raw[strcspn(raw, "\r\n")] = 0;
		const char *name = line;
		if (!strncmp(name, "\xEF\xBB\xBF", 3)) // marca do Bloco de Notas
			name += 3;
		char path[200];
		normalize(raw, path, sizeof path);
		if (name[0] && path[0])
			add(name, path, ends_with(path, ".xex") ? false : true);
	}
	fclose(f);
}

static int by_name(const void *a, const void *b)
{
	return compare_nocase(((const GameEntry *)a)->name, ((const GameEntry *)b)->name);
}

static int visits; // limite para o console não ficar parado

// Procura default.xex em qualquer pasta, até `depth` níveis. O nome é o da pasta.
static void scan_any(const char *dir, const char *name, int depth, FILE *log)
{
	char path[200];
	if (count >= MAX_GAMES || visits <= 0)
		return;
	visits--;
	if (name[0] && join(path, sizeof path, dir, "default.xex") && exists(path)) {
		char n[40];
		snprintf(n, sizeof n, "%.39s", name);
		add(n, path, false);
		return;
	}
	if (depth <= 0)
		return;
	DIR *const d = opendir(dir);
	if (!d)
		return;
	const struct dirent *e;
	while ((e = readdir(d)) != NULL) {
		if (log && !name[0])
			fprintf(log, "  %s\n", e->d_name);
		if (e->d_name[0] != '.' && compare_nocase(e->d_name, "Content") != 0 && join(path, sizeof path, dir, e->d_name) && is_dir(path))
			scan_any(path, e->d_name, depth - 1, log);
	}
	closedir(d);
}

void games_scan(void)
{
	static const char *const drives[] = { "hdd:", "hdd1:", "usb:", "usb0:", "usb1:" };
	static const char *const folders[] = { "Games", "Jogos", "Xbox360" };
	count = 0;
	visits = 3000;
	FILE *const log = fopen("game:/jogos_log.txt", "w");
	for (int d = 0; d < 5; d++) {
		char root[32];
		snprintf(root, sizeof root, "%s/", drives[d]);
		const bool ok = is_dir(root);
		if (log)
			fprintf(log, "%s %s\n", root, ok ? "abriu" : "NAO abriu");
		if (!ok)
			continue;
		for (int i = 0; i < 3; i++) {
			char sub[48];
			snprintf(sub, sizeof sub, "%s/%s", drives[d], folders[i]);
			scan_games(sub);
		}
		scan_content(drives[d]);
		scan_any(root, "", 3, log);
		if (log)
			fprintf(log, "  total ate aqui: %u\n", (unsigned)count);
	}
	if (log)
		fclose(log);
	read_list();
	qsort(list, count, sizeof list[0], by_name);
	xsdk_log_write("%s: games: %u jogo(s) encontrado(s)", count ? "PASS" : "FAIL", (unsigned)count);
}

uint32_t games_count(void) { return count; }

const GameEntry *games_get(uint32_t i) { return i < count ? &list[i] : NULL; }

bool games_launch(uint32_t i, char *err, size_t err_size)
{
	if (i >= count) {
		snprintf(err, err_size, "Jogo inválido");
		return false;
	}
	if (list[i].package) {
		snprintf(err, err_size, "Pacote GOD/Arcade: abra pela Aurora");
		return false;
	}
	if (!XLaunchNewImage) {
		snprintf(err, err_size, "Este SDK não tem a chamada para abrir jogos");
		xsdk_log_write("FAIL: games: XLaunchNewImage não existe neste xsdk");
		return false;
	}
	// hdd:/Games/X/default.xex -> \Device\Harddisk0\Partition1\Games\X\default.xex
	char path[260] = "\\Device\\Harddisk0\\Partition1\\";
	const char *src = list[i].path;
	if (strncmp(src, "hdd:", 4) == 0)
		src += 4;
	else if (strncmp(src, "hdd1:", 5) == 0)
		src += 5;
	else {
		snprintf(err, err_size, "Só abre jogos do HD interno");
		return false;
	}
	while (*src == '/')
		src++;
	size_t n = strlen(path);
	for (; *src && n + 1 < sizeof path; src++)
		path[n++] = *src == '/' ? '\\' : *src;
	path[n] = 0;
	xsdk_log_write("games: abrindo %s", path);
	const uint32_t r = XLaunchNewImage(path, 0); // só volta se falhou
	snprintf(err, err_size, "Não abriu (erro 0x%08X)", (unsigned)r);
	xsdk_log_write("FAIL: games: %s", err);
	return false;
}

#ifdef ROOM_PREVIEW
void games_preview_fill(void)
{
	static const char *const names[] = { "Halo 3", "Forza Horizon", "Gears of War 2", "Fable II", "Bully", "Jogo 4D5307E6", "Minecraft", "Skate 3" };
	count = 0;
	for (int i = 0; i < 8; i++) {
		char p[64];
		snprintf(p, sizeof p, "hdd:/Games/%d/default.xex", i);
		add(names[i], p, false);
	}
}
#endif
