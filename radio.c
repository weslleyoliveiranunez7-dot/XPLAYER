// Rádios: só MP3 por HTTP (sem TLS e sem AAC no xplayer). O link vem do catálogo ou de game:/radios.txt. Rádio que
// provar não ter http/MP3 (https obrigatório, erro 4xx, AAC/OGG/playlist) é marcada `dead` e some das listas.
//
// radios.txt ao lado do .xex, uma rádio por linha:  Nome|Gênero|Cidade|http://servidor:porta/caminho

#include "radio.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include "xsdk/log.h"

enum { MAX_STATIONS = 96, CONNECT_MS = 6000, RECV_MS = 4000, HEADER_MAX = 4096, API_MAX = 48 * 1024 };

static Station stations[MAX_STATIONS];
static uint32_t station_count;
static char last_error[80];
static bool last_fatal; // a última falha é definitiva (a rádio não tem http/MP3), não só rede ruim
static char last_ctype[48];
static uint32_t dead_total;

// nome|gênero|cidade|link. Só entram rádios com link direto (as antigas, que dependiam de busca e quase nunca tinham
// http/MP3, foram tiradas). Link https:// é tentado como http:// (o console não tem TLS); a que não responder é escondida.
static const char *const catalog[][4] = {
	{ "Hunter FM Sertanejo", "Sertanejo", "Online", "https://live.hunter.fm/sertanejo_stream?ag=mp3" },
	{ "Hunter FM Moda Sertaneja", "Sertanejo", "Online", "https://live.hunter.fm/modasertaneja_stream?ag=mp3" },
	{ "Hunter FM Pop", "Pop", "Online", "https://live.hunter.fm/pop_stream?ag=mp3" },
	{ "Hunter FM Pop 2000", "Pop", "Online", "https://live.hunter.fm/pop2k_stream?ag=mp3" },
	{ "Hunter FM Pagode", "Pagode", "Online", "https://live.hunter.fm/pagode_stream?ag=mp3" },
	{ "Hunter FM Rock", "Rock", "Online", "https://live.hunter.fm/rock_stream?ag=mp3" },
	{ "Hunter FM Gospel", "Gospel", "Online", "https://live.hunter.fm/gospel_stream?ag=mp3" },
	{ "Hunter FM Hits Brasil", "Hits", "Online", "https://live.hunter.fm/hitsbrasil_stream?ag=mp3" },
	{ "Hunter FM MPB", "MPB", "Online", "https://live.hunter.fm/mpb_stream?ag=mp3" },
	{ "Hunter FM Anos 80", "Anos 80", "Online", "https://live.hunter.fm/80s_stream?ag=mp3" },
	{ "Hunter FM Master", "Variedades", "Online", "https://live.hunter.fm/master_stream?ag=mp3" },
	{ "Hunter FM Pisadinha", "Forró", "Online", "https://live.hunter.fm/pisadinha_stream?ag=mp3" },
	{ "Hunter FM Tropical", "Tropical", "Online", "https://live.hunter.fm/tropical_stream?ag=mp3" },
	{ "Hunter FM Lo-fi", "Lo-fi", "Online", "https://live.hunter.fm/lofi_stream?ag=mp3" },
	{ "Hunter FM K-Pop", "K-Pop", "Online", "https://live.hunter.fm/kpop_stream?ag=mp3" },
	{ "Rádio Cajá 87.5 FM", "Outras", "FM 87,5", "https://server21.srvsh.com.br:8590/stream" },
	{ "Rádio Web 1", "Outras", "Online", "https://stm10.xcast.com.br:7624" },
	{ "Rádio Web 2", "Outras", "Online", "https://stream.zeno.fm/c45wbq2us3buv" },
	{ "Rádio Web 3", "Outras", "Online", "https://s25.maxcast.com.br:8136/live" },
	{ "Jovem Pan Itajaí", "Pop", "Online", "https://radio02.zas.media/proxy/jovempanitajai/stream" },
	{ "Rádio Web 4", "Outras", "Online", "https://stream.streamgenial.stream/87eu2988rm0uv" },
	{ "Rádio Web 5", "Outras", "Online", "https://srv1.braudio.com.br/sc/7008" },
	{ "Mix FM São Paulo", "Pop", "Online", "https://playerservices.streamtheworld.com/api/livestream-redirect/MIXFM_SAOPAULO.mp3" },
	{ "CBN Rio", "Notícias", "Online", "https://playerservices.streamtheworld.com/api/livestream-redirect/CBN_RJ.mp3" },
	{ "Saudade FM", "Flashback", "Online", "https://playerservices.streamtheworld.com/api/livestream-redirect/SAUDADE_FM.mp3" },
	{ "Rádio Web 6", "Outras", "Online", "https://servidor25.brlogic.com:7018/live" },
};

void radio_close(int fd)
{
	(void)close(fd); // se o SDK pedir closesocket, é só trocar aqui
}

static void fail(const char *text)
{
	snprintf(last_error, sizeof last_error, "%s", text);
	xsdk_log_write("xplayer: rádio: %s", text);
}

static void fail_fatal(const char *text)
{
	last_fatal = true;
	fail(text);
}

const char *radio_error(void) { return last_error; }
uint32_t radio_dead_count(void) { return dead_total; }
uint32_t radio_count(void) { return station_count; }
const Station *radio_get(uint32_t i) { return i < station_count ? &stations[i] : NULL; }

static void copy(char *to, size_t capacity, const char *from, size_t length)
{
	if (length >= capacity)
		length = capacity - 1;
	memcpy(to, from, length);
	to[length] = 0;
}

void radio_load(void)
{
	station_count = 0;
	for (size_t i = 0; i < sizeof catalog / sizeof catalog[0] && station_count < MAX_STATIONS; i++) {
		Station *const s = &stations[station_count++];
		memset(s, 0, sizeof *s);
		copy(s->name, sizeof s->name, catalog[i][0], strlen(catalog[i][0]));
		copy(s->genre, sizeof s->genre, catalog[i][1], strlen(catalog[i][1]));
		copy(s->city, sizeof s->city, catalog[i][2], strlen(catalog[i][2]));
		copy(s->url, sizeof s->url, catalog[i][3], strlen(catalog[i][3]));
	}
	FILE *const f = fopen("game:/radios.txt", "rb");
	if (!f)
		return;
	char line[400];
	while (fgets(line, sizeof line, f) && station_count < MAX_STATIONS) {
		line[strcspn(line, "\r\n")] = 0;
		char *part[4] = { line, NULL, NULL, NULL };
		int n = 1;
		for (char *p = line; *p && n < 4; p++)
			if (*p == '|') {
				*p = 0;
				part[n++] = p + 1;
			}
		if (n < 4 || (strncmp(part[3], "http://", 7) != 0 && strncmp(part[3], "https://", 8) != 0))
			continue;
		Station *const s = &stations[station_count++];
		memset(s, 0, sizeof *s);
		copy(s->name, sizeof s->name, part[0], strlen(part[0]));
		copy(s->genre, sizeof s->genre, part[1], strlen(part[1]));
		copy(s->city, sizeof s->city, part[2], strlen(part[2]));
		copy(s->url, sizeof s->url, part[3], strlen(part[3]));
	}
	fclose(f);
}

// ---------------------------------------------------------------------------------------------------------------
// Busca de texto (sem maiúsculas nem acentos)

static void fold_to(char *out, size_t capacity, const char *in)
{
	size_t n = 0;
	while (*in && n + 1 < capacity) {
		const unsigned char c = (unsigned char)*in;
		if (c == 0xC3 && in[1]) {
			const unsigned char d = (unsigned char)in[1];
			char r = '?';
			if ((d >= 0x80 && d <= 0x85) || (d >= 0xA0 && d <= 0xA5))
				r = 'a';
			else if (d == 0x87 || d == 0xA7)
				r = 'c';
			else if ((d >= 0x88 && d <= 0x8B) || (d >= 0xA8 && d <= 0xAB))
				r = 'e';
			else if ((d >= 0x8C && d <= 0x8F) || (d >= 0xAC && d <= 0xAF))
				r = 'i';
			else if ((d >= 0x92 && d <= 0x96) || (d >= 0xB2 && d <= 0xB6))
				r = 'o';
			else if ((d >= 0x99 && d <= 0x9C) || (d >= 0xB9 && d <= 0xBC))
				r = 'u';
			out[n++] = r;
			in += 2;
		} else {
			out[n++] = (char)tolower(c);
			in++;
		}
	}
	out[n] = 0;
}

bool radio_contains(const char *text, const char *needle)
{
	if (!needle || !needle[0])
		return true;
	char h[200], n[64];
	fold_to(h, sizeof h, text);
	fold_to(n, sizeof n, needle);
	return strstr(h, n) != NULL;
}

// ---------------------------------------------------------------------------------------------------------------
// HTTP

static int dial(const char *host, const char *port)
{
	struct addrinfo hints;
	memset(&hints, 0, sizeof hints);
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	struct addrinfo *list = NULL;
	if (getaddrinfo(host, port, &hints, &list) != 0 || !list) {
		fail("DNS falhou (sem rede?)");
		return -1;
	}
	const int fd = socket(list->ai_family, list->ai_socktype, list->ai_protocol);
	if (fd < 0) {
		freeaddrinfo(list);
		fail("sem socket");
		return -1;
	}
	const int flags = fcntl(fd, F_GETFL, 0);
	(void)fcntl(fd, F_SETFL, flags | O_NONBLOCK);
	int r = connect(fd, list->ai_addr, list->ai_addrlen);
	freeaddrinfo(list);
	if (r != 0) {
		struct pollfd p = { fd, POLLOUT, 0 };
		r = poll(&p, 1, CONNECT_MS);
		if (r <= 0 || (p.revents & (POLLERR | POLLHUP | POLLNVAL)) || !(p.revents & POLLOUT)) {
			radio_close(fd);
			fail("não conectou");
			return -1;
		}
	}
	(void)fcntl(fd, F_SETFL, flags);
	struct timeval tv = { RECV_MS / 1000, 0 };
	(void)setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
	(void)setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
	return fd;
}

// "http://host:porta/caminho" em partes. false se não for http://.
static bool split_url(const char *url, char *host, size_t hc, char *port, size_t pc, char *path, size_t pathc)
{
	if (strncmp(url, "http://", 7) != 0)
		return false;
	const char *h = url + 7;
	const char *slash = strchr(h, '/');
	const size_t hl = slash ? (size_t)(slash - h) : strlen(h);
	const char *colon = memchr(h, ':', hl);
	copy(host, hc, h, colon ? (size_t)(colon - h) : hl);
	if (colon)
		copy(port, pc, colon + 1, hl - (size_t)(colon - h) - 1);
	else
		snprintf(port, pc, "80");
	snprintf(path, pathc, "%s", slash ? slash : "/");
	return host[0] != 0;
}

// Pede path e lê os cabeçalhos byte a byte (o corpo fica intacto no socket). Devolve o código HTTP (ICY 200 = 200) e
// o Location, se houver. -1 se falhou.
static int request(int fd, const char *host, const char *path, char *location, size_t lc)
{
	char req[512];
	const int n = snprintf(req, sizeof req,
		"GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: XPlayer/1.0\r\nAccept: */*\r\nConnection: close\r\n\r\n", path, host);
	if (send(fd, req, (size_t)n, 0) != n) {
		fail("não enviou o pedido");
		return -1;
	}
	static char head[HEADER_MAX];
	size_t used = 0;
	while (used < sizeof head - 1) {
		if (recv(fd, head + used, 1, 0) != 1) {
			fail("sem resposta");
			return -1;
		}
		used++;
		if (used >= 4 && memcmp(head + used - 4, "\r\n\r\n", 4) == 0)
			break;
	}
	head[used] = 0;
	int code = -1;
	if (strncmp(head, "ICY 200", 7) == 0)
		code = 200;
	else if (strncmp(head, "HTTP/", 5) == 0 && strlen(head) > 12)
		code = atoi(head + 9);
	location[0] = 0;
	last_ctype[0] = 0;
	for (char *p = head; (p = strstr(p, "\n")) != NULL; ) {
		p++;
		if (strncasecmp(p, "location:", 9) == 0) {
			p += 9;
			while (*p == ' ')
				p++;
			copy(location, lc, p, strcspn(p, "\r\n"));
		} else if (strncasecmp(p, "content-type:", 13) == 0) {
			p += 13;
			while (*p == ' ')
				p++;
			copy(last_ctype, sizeof last_ctype, p, strcspn(p, "\r\n;"));
		}
	}
	return code;
}

// Formatos que o decoder do xplayer não toca (só MP3 puro): a rádio é escondida.
static bool bad_type(const char *type)
{
	static const char *const bad[] = { "aac", "ogg", "opus", "mpegurl", "html", "flac", "mp4", "scpls" };
	for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++)
		if (radio_contains(type, bad[i]))
			return true;
	return false;
}

// Abre url seguindo até 3 redirecionamentos. https:// é tentado como http:// (sem TLS no console); se o servidor
// mandar de volta para https, a rádio não serve. Socket pronto para o corpo, ou -1.
static int open_http(const char *url_in)
{
	char url[256];
	snprintf(url, sizeof url, "%s", url_in);
	bool https_seen = false;
	for (int hop = 0; hop < 4; hop++) {
		if (strncmp(url, "https://", 8) == 0) {
			if (https_seen) {
				fail_fatal("só funciona com https (sem TLS)");
				return -1;
			}
			https_seen = true;
			memmove(url + 4, url + 5, strlen(url + 5) + 1); // "https://x" -> "http://x"
		}
		char host[96], port[8], path[200], location[256];
		if (!split_url(url, host, sizeof host, port, sizeof port, path, sizeof path)) {
			fail_fatal("endereço sem http://");
			return -1;
		}
		const int fd = dial(host, port);
		if (fd < 0)
			return -1;
		const int code = request(fd, host, path, location, sizeof location);
		if (code == 200) {
			if (bad_type(last_ctype)) {
				radio_close(fd);
				fail_fatal("formato sem suporte (só MP3)");
				return -1;
			}
			return fd;
		}
		radio_close(fd);
		if ((code == 301 || code == 302 || code == 303 || code == 307 || code == 308) && location[0]) {
			if (location[0] == '/')
				snprintf(url, sizeof url, "http://%.90s:%.7s%.150s", host, port, location);
			else
				snprintf(url, sizeof url, "%s", location);
			continue;
		}
		char text[48];
		snprintf(text, sizeof text, "servidor respondeu %d", code);
		if (code >= 400 && code < 500)
			fail_fatal(text);
		else
			fail(text);
		return -1;
	}
	fail("redirecionamentos demais");
	return -1;
}

// ---------------------------------------------------------------------------------------------------------------
// Busca no diretório radio-browser

static const char *json_str(const char *chunk, const char *key, char *out, size_t capacity)
{
	char pattern[40];
	snprintf(pattern, sizeof pattern, "\"%s\":\"", key);
	const char *p = strstr(chunk, pattern);
	if (!p)
		return NULL;
	p += strlen(pattern);
	size_t n = 0;
	while (*p && *p != '"' && n < capacity - 1)
		out[n++] = *p++;
	out[n] = 0;
	return out;
}

static bool lookup(Station *s)
{
	char name[160];
	size_t n = 0;
	for (const unsigned char *p = (const unsigned char *)s->query; *p && n < sizeof name - 4; p++) {
		if (isalnum(*p))
			name[n++] = (char)*p;
		else
			n += (size_t)snprintf(name + n, 4, "%%%02X", *p);
	}
	name[n] = 0;
	const int fd = dial("all.api.radio-browser.info", "80");
	if (fd < 0)
		return false;
	char path[320], location[8];
	snprintf(path, sizeof path,
		"/json/stations/search?name=%s&countrycode=BR&hidebroken=true&order=clickcount&reverse=true&limit=25", name);
	const int code = request(fd, "all.api.radio-browser.info", path, location, sizeof location);
	if (code != 200) {
		radio_close(fd);
		if (code > 0)
			fail("diretório de rádios indisponível");
		return false;
	}
	char *const body = malloc(API_MAX);
	if (!body) {
		radio_close(fd);
		return false;
	}
	size_t used = 0;
	for (;;) {
		const ssize_t got = recv(fd, body + used, API_MAX - 1 - used, 0);
		if (got <= 0)
			break;
		used += (size_t)got;
		if (used >= API_MAX - 1)
			break;
	}
	radio_close(fd);
	body[used] = 0;
	bool found = false;
	char *chunk = body;
	while (!found && chunk) {
		char *next = strstr(chunk + 1, "\"changeuuid\"");
		if (next)
			*next = 0;
		char url[256], codec[16], hls[4];
		if (json_str(chunk, "url_resolved", url, sizeof url) && strncmp(url, "http://", 7) == 0
			&& json_str(chunk, "codec", codec, sizeof codec) && strcasecmp(codec, "MP3") == 0
			&& (!json_str(chunk, "hls", hls, sizeof hls) || hls[0] != '1')) {
			snprintf(s->url, sizeof s->url, "%s", url);
			found = true;
		}
		chunk = next ? next + 1 : NULL;
	}
	free(body);
	if (!found)
		fail_fatal("sem fluxo MP3 em http para esta rádio");
	return found;
}

int radio_connect(uint32_t i)
{
	last_error[0] = 0;
	last_fatal = false;
	if (i >= station_count)
		return -1;
	Station *const s = &stations[i];
	if (!s->url[0] && !lookup(s)) {
		if (last_fatal && !s->dead) {
			s->dead = true;
			dead_total++;
		}
		return -1;
	}
	const int fd = open_http(s->url);
	if (fd < 0 && last_fatal && !s->dead) {
		s->dead = true;
		dead_total++;
		xsdk_log_write("xplayer: rádio '%s' escondida (%s)", s->name, last_error);
	}
	if (fd < 0 && s->query[0])
		s->url[0] = 0; // da próxima vez, busca de novo
	return fd;
}
