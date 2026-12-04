// O motor de áudio do xplayer: o decoder (minimp3) lê o arquivo e põe 48 kHz estéreo num anel; o alimentador (feeder)
// tira 256 amostras do anel a cada 5,33 ms e entrega ao kernel. Cada variável tem uma só thread que escreve nela.

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/socket.h>
#include <unistd.h>

#include "library.h"
#include "minimp3.h"
#include "player.h"
#include "radio.h"
#include "sfx.h"
#include "xsdk/audio.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/thread.h"

enum {
	// O anel: frames estéreo já em 48 kHz, 5,4 s. Potência de 2, para a máscara.
	RING_FRAMES = 262144,
	RING_MASK = RING_FRAMES - 1,
	// O mais que um frame de MP3 gera em 48 kHz: 576 amostras a 8 kHz viram 3456.
	MAX_BLOCK_FRAMES = 4096,
	IN_BYTES = 32 * 1024,
	FEED_WAIT_MS = 100,
	FEEDER_STACK_BYTES = 64 * 1024,
	DECODER_STACK_BYTES = 256 * 1024,
	DECODER_HW_THREAD = 2,
	FEEDER_HW_THREAD = 3,
};

// 100 ns, relativo.
static const int64_t JOIN_TIMEOUT = -50000000;

#define LOAD(x) __atomic_load_n(&(x), __ATOMIC_ACQUIRE)
#define STORE(x, v) __atomic_store_n(&(x), (v), __ATOMIC_RELEASE)

// Estado entre as threads. Cada variável tem uma só thread que escreve nela.
static float *ring; // RING_FRAMES * 2 floats
static uint32_t ring_head; // decoder
static uint32_t ring_tail; // feeder
static uint32_t flush_epoch; // decoder pede para o feeder descartar o anel; o feeder confirma em flush_ack
static uint32_t flush_ack;
static uint32_t paused; // principal
static uint32_t volume = 80; // principal, 0 a 100
static uint32_t played_frames; // feeder: frames tocados da faixa atual
static int32_t want_track = -1; // principal; track_gen sobe depois de want_track
static uint32_t track_gen; // principal
static int32_t want_radio = -1; // principal: rádio pedida (-1: nenhuma); sobe antes de track_gen
static uint32_t radio_state; // decoder: 0 nada, 1 conectando, 2 ao vivo, 3 falhou ou caiu
static uint32_t done_gen; // decoder: a geração da faixa que acabou de ser lida até o fim
static uint32_t duration_s; // decoder: estimativa pelo tamanho e pelo bitrate do primeiro frame
static uint32_t quit; // principal

static uint32_t fade_s; // principal
static uint32_t fade_gen; // principal: a geração que entra misturada
static uint32_t switch_at; // decoder: onde começa a faixa que entrou misturada
static uint32_t switch_gen; // decoder
static int eq_level[3]; // principal
static uint32_t hop_flux[512]; // decoder: os bits de um float
static uint32_t hop_band[512];
static uint32_t hop_count;

// Separa graves (até ~250 Hz), médios e agudos (acima de ~4 kHz) com dois filtros de um polo.
static void split(float x, float state[2], float band[3])
{
	state[0] += 0.032f * (x - state[0]);
	state[1] += 0.41f * (x - state[1]);
	band[0] = state[0];
	band[2] = x - state[1];
	band[1] = x - band[0] - band[2];
}

// O alimentador: entrega ao kernel 256 amostras de 6 canais a cada 5,33 ms.

static uint32_t feed_thread(void *context)
{
	(void)context;
	uint32_t seen_epoch = 0;
	uint32_t seen_switch = 0;
	float state[2][2] = { { 0 } };
	for (;;) {
		float *frame;
		const NTSTATUS status = xsdk_audio_next_frame(FEED_WAIT_MS, &frame);
		if (status == STATUS_IO_TIMEOUT)
			continue;
		if (status != STATUS_SUCCESS)
			return 0;
		volatile float *const out = frame;
		uint32_t tail = LOAD(ring_tail);
		const uint32_t epoch = LOAD(flush_epoch);
		if (epoch != seen_epoch) {
			// O decoder trocou de faixa: o que há no anel é da faixa velha.
			tail = LOAD(ring_head);
			STORE(ring_tail, tail);
			STORE(played_frames, 0);
			seen_epoch = epoch;
			seen_switch = LOAD(switch_gen); // um salto cancela a troca misturada pendente
			STORE(flush_ack, epoch);
		}
		const uint32_t change = LOAD(switch_gen);
		if (change != seen_switch && (int32_t)(tail - LOAD(switch_at)) >= 0) {
			STORE(played_frames, tail - LOAD(switch_at));
			seen_switch = change;
		}
		static const float db[9] = { 0.398f, 0.501f, 0.631f, 0.794f, 1.0f, 1.259f, 1.585f, 1.995f, 2.512f };
		float eq[3];
		for (int b = 0; b < 3; b++)
			eq[b] = db[LOAD(eq_level[b]) + 4];
		const uint32_t head = LOAD(ring_head);
		if (!LOAD(paused) && head - tail >= XSDK_AUDIO_FRAME_SAMPLES) {
			const float level = (float)LOAD(volume) / 100.0f;
			const float gain = level * level;
			for (uint32_t i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; i++) {
				const uint32_t at = ((tail + i) & RING_MASK) * 2;
				for (int c = 0; c < 2; c++) {
					float band[3];
					split(ring[at + (uint32_t)c], state[c], band);
					float y = (band[0] * eq[0] + band[1] * eq[1] + band[2] * eq[2]) * gain;
					y = y > 1.0f ? 1.0f : (y < -1.0f ? -1.0f : y);
					out[(c ? XSDK_AUDIO_FRONT_RIGHT : XSDK_AUDIO_FRONT_LEFT) * XSDK_AUDIO_FRAME_SAMPLES + i] = y;
				}
				out[XSDK_AUDIO_CENTER * XSDK_AUDIO_FRAME_SAMPLES + i] = 0.0f;
				out[XSDK_AUDIO_LOW_FREQUENCY * XSDK_AUDIO_FRAME_SAMPLES + i] = 0.0f;
				out[XSDK_AUDIO_BACK_LEFT * XSDK_AUDIO_FRAME_SAMPLES + i] = 0.0f;
				out[XSDK_AUDIO_BACK_RIGHT * XSDK_AUDIO_FRAME_SAMPLES + i] = 0.0f;
			}
			STORE(ring_tail, tail + XSDK_AUDIO_FRAME_SAMPLES);
			__atomic_add_fetch(&played_frames, XSDK_AUDIO_FRAME_SAMPLES, __ATOMIC_RELEASE);
		} else {
			// Pausado, ou o decoder ainda não encheu o anel: silêncio, nos seis canais.
			for (uint32_t i = 0; i < XSDK_AUDIO_FRAME_FLOATS; i++)
				out[i] = 0.0f;
		}
		const float sfx_level = (float)LOAD(volume) / 100.0f; // sons de interação por cima da música (e do silêncio)
		sfx_mix(out + XSDK_AUDIO_FRONT_LEFT * XSDK_AUDIO_FRAME_SAMPLES, out + XSDK_AUDIO_FRONT_RIGHT * XSDK_AUDIO_FRAME_SAMPLES,
			XSDK_AUDIO_FRAME_SAMPLES, sfx_level);
		xsdk_audio_queue_frame();
	}
}

// ---------------------------------------------------------------------------------------------------------------
// O decoder: lê o MP3, decodifica e põe 48 kHz estéreo no anel.

// Pede ao alimentador que jogue fora o anel, e espera ele confirmar (ele roda a cada 5 ms).
static void flush_ring(void)
{
	const uint32_t epoch = LOAD(flush_epoch) + 1;
	STORE(flush_epoch, epoch);
	for (uint32_t i = 0; i < 100 && LOAD(flush_ack) != epoch && !LOAD(quit); i++)
		(void)xsdk_thread_sleep(2);
}

// A amostra k de um bloco: 0 é a última do bloco anterior, 1 em diante as deste.
static void fetch(const mp3d_sample_t *pcm, uint32_t channels, uint32_t k, const float prev[2], float out[2])
{
	if (k == 0) {
		out[0] = prev[0];
		out[1] = prev[1];
		return;
	}
	const mp3d_sample_t *const s = pcm + (size_t)(k - 1) * channels;
	out[0] = s[0];
	out[1] = channels > 1 ? s[1] : s[0];
}

static void finish_track(FILE **file, uint32_t gen)
{
	if (*file) {
		fclose(*file);
		*file = NULL;
	}
	STORE(done_gen, gen);
}

// A cada 1024 amostras: quanto a energia de cada banda subiu desde o bloco anterior.
static struct {
	float state[2], energy[3], previous[3];
	uint32_t at;
} beat;

static void analyse(float x)
{
	float band[3];
	split(x, beat.state, band);
	for (int b = 0; b < 3; b++)
		beat.energy[b] += band[b] * band[b];
	if (++beat.at % 1024)
		return;
	float flux = 0, most = 0;
	uint32_t best = 0;
	for (uint32_t b = 0; b < 3; b++) {
		const float level = __builtin_sqrtf(beat.energy[b] / 1024.0f);
		const float rise = level > beat.previous[b] ? level - beat.previous[b] : 0;
		flux += rise;
		if (rise > most) {
			most = rise;
			best = b;
		}
		beat.previous[b] = level;
		beat.energy[b] = 0;
	}
	const uint32_t n = LOAD(hop_count);
	uint32_t bits;
	memcpy(&bits, &flux, 4);
	STORE(hop_flux[n % 512], bits);
	STORE(hop_band[n % 512], best);
	STORE(hop_count, n + 1);
}

static uint32_t decode_thread(void *context)
{
	(void)context;
	mp3dec_t *const decoder = malloc(sizeof *decoder);
	uint8_t *const input = malloc(IN_BYTES);
	mp3d_sample_t *const pcm = malloc(MINIMP3_MAX_SAMPLES_PER_FRAME * sizeof *pcm);
	if (!decoder || !input || !pcm) {
		xsdk_log_write("xplayer: sem memória para o decoder");
		free(decoder);
		free(input);
		free(pcm);
		return 1;
	}
	FILE *file = NULL;
	int sock = -1;
	bool radio = false;
	uint32_t timeouts = 0;
	uint32_t gen = 0;
	uint32_t head = 0;
	uint32_t valid = 0;
	uint32_t size_bytes = 0;
	bool eof = false;
	bool first = false;
	float prev[2] = { 0.0f, 0.0f };
	float pos = 0.0f;
	uint32_t mix_start = 0;
	uint32_t mix_length = 0; // 0: sem mistura

	while (!LOAD(quit)) {
		const uint32_t want = LOAD(track_gen);
		if (want != gen) {
			gen = want;
			if (file) {
				fclose(file);
				file = NULL;
			}
			if (sock >= 0) {
				radio_close(sock);
				sock = -1;
			}
			radio = false;
			STORE(radio_state, 0);
			head = LOAD(ring_head);
			const uint32_t queued = head - LOAD(ring_tail);
			mix_length = 0;
			if (LOAD(fade_gen) == gen && queued > 9600) {
				// Volta a escrita: o começo da nova se soma ao fim da velha.
				mix_length = LOAD(fade_s) * XSDK_AUDIO_RATE_HZ;
				if (mix_length > queued - 4800)
					mix_length = queued - 4800;
				head -= mix_length;
				mix_start = head;
				STORE(switch_at, head);
				STORE(switch_gen, gen);
			} else {
				flush_ring();
			}
			memset(&beat, 0, sizeof beat);
			STORE(hop_count, 0);
			const int32_t ridx = LOAD(want_radio);
			if (ridx >= 0) {
				STORE(radio_state, 1);
				sock = radio_connect((uint32_t)ridx);
				if (sock < 0 || LOAD(track_gen) != gen) {
					if (sock >= 0) {
						radio_close(sock);
						sock = -1;
					}
					STORE(radio_state, LOAD(track_gen) != gen ? 0 : 3);
					continue;
				}
				mp3dec_init(decoder);
				valid = 0;
				eof = false;
				first = true;
				radio = true;
				timeouts = 0;
				prev[0] = prev[1] = 0.0f;
				pos = 0.0f;
				size_bytes = 0;
				STORE(duration_s, 0);
				STORE(radio_state, 2);
				xsdk_log_write("xplayer: rádio ao vivo");
				continue;
			}
			const int32_t index = LOAD(want_track);
			if (index >= 0 && ((uint32_t)index < track_count || (uint32_t)index == TV_TRACK ||
					((uint32_t)index >= hidden_first && (uint32_t)index < hidden_first + hidden_count))) {
				file = fopen(tracks[index].path, "rb");
				if (!file) {
					xsdk_log_write("xplayer: não abriu %s", tracks[index].path);
					STORE(done_gen, gen);
					continue;
				}
				fseek(file, 0, SEEK_END);
				const long size = ftell(file);
				// Pula a tag ID3 do começo (a capa embutida pode ter centenas de KB): o decoder só vê áudio.
				const uint32_t skip = tracks[index].audio_off;
				fseek(file, (long)skip, SEEK_SET);
				size_bytes = size > (long)skip ? (uint32_t)size - skip : 0;
				mp3dec_init(decoder);
				valid = 0;
				eof = false;
				first = true;
				prev[0] = prev[1] = 0.0f;
				pos = 0.0f;
				STORE(duration_s, 0);
				xsdk_log_write("xplayer: tocando %s (%u bytes)", tracks[index].path, (unsigned)size_bytes);
			}
			continue;
		}
		if (!file && sock < 0) {
			(void)xsdk_thread_sleep(20);
			continue;
		}
		if (RING_FRAMES - (head - LOAD(ring_tail)) < MAX_BLOCK_FRAMES) {
			(void)xsdk_thread_sleep(10);
			continue;
		}
		if (radio) {
			if (!eof && valid < IN_BYTES / 2) {
				const ssize_t got = recv(sock, input + valid, IN_BYTES - valid, 0);
				if (got > 0) {
					valid += (uint32_t)got;
					timeouts = 0;
				} else if (got < 0 && (errno == EAGAIN || errno == EWOULDBLOCK) && ++timeouts < 5) {
					continue; // a rede atrasou; o anel segura uns segundos
				} else {
					eof = true;
				}
			}
			if (eof && valid == 0) {
				radio_close(sock);
				sock = -1;
				radio = false;
				STORE(radio_state, 3);
				xsdk_log_write("xplayer: rádio caiu");
				continue;
			}
			if (!eof && valid < 8192)
				continue; // o minimp3 precisa de vários frames para achar o sincronismo
		} else if (!eof && valid < IN_BYTES / 2) {
			const size_t got = fread(input + valid, 1, IN_BYTES - valid, file);
			if (got == 0)
				eof = true;
			valid += (uint32_t)got;
		}
		if (valid == 0) {
			finish_track(&file, gen);
			continue;
		}
		mp3dec_frame_info_t info;
		const int samples = mp3dec_decode_frame(decoder, input, (int)valid, pcm, &info);
		if (info.frame_bytes <= 0) {
			// Sem frame no que há: no fim do arquivo é o fim da faixa; antes, lixo, que se descarta.
			if (eof && radio)
				valid = 0;
			else if (eof)
				finish_track(&file, gen);
			else
				valid = 0;
			continue;
		}
		const uint32_t used = (uint32_t)info.frame_bytes < valid ? (uint32_t)info.frame_bytes : valid;
		valid -= used;
		memmove(input, input + used, valid);
		if (samples <= 0 || info.hz <= 0 || info.channels <= 0)
			continue;
		if (first) {
			first = false;
			if (info.bitrate_kbps > 0 && !radio)
				STORE(duration_s, (uint32_t)((uint64_t)size_bytes * 8 / ((uint32_t)info.bitrate_kbps * 1000)));
			xsdk_log_write("xplayer: %d Hz, %d canais, %d kbps", info.hz, info.channels, info.bitrate_kbps);
		}
		const uint32_t channels = (uint32_t)info.channels;
		const uint32_t count = (uint32_t)samples;
		const float step = (float)info.hz / (float)XSDK_AUDIO_RATE_HZ;
		// Reamostra para 48 kHz por interpolação linear.
		while (pos < (float)count) {
			const uint32_t i = (uint32_t)pos;
			const float fraction = pos - (float)i;
			float a[2];
			float b[2];
			fetch(pcm, channels, i, prev, a);
			fetch(pcm, channels, i + 1, prev, b);
			const uint32_t at = (head & RING_MASK) * 2;
			const float t = mix_length && head - mix_start < mix_length ? (float)(head - mix_start) / (float)mix_length : 1.0f;
			for (int c = 0; c < 2; c++) {
				const float y = a[c] + (b[c] - a[c]) * fraction;
				ring[at + (uint32_t)c] = t < 1.0f ? ring[at + (uint32_t)c] * (1.0f - t) + y * t : y;
			}
			if (t >= 1.0f)
				mix_length = 0;
			analyse((a[0] + a[1]) * 0.5f);
			head++;
			pos += step;
		}
		pos -= (float)count;
		float last[2];
		fetch(pcm, channels, count, prev, last);
		prev[0] = last[0];
		prev[1] = last[1];
		if ((int32_t)(head - LOAD(ring_head)) > 0)
			STORE(ring_head, head);
	}
	if (file)
		fclose(file);
	if (sock >= 0)
		radio_close(sock);
	free(decoder);
	free(input);
	free(pcm);
	return 0;
}

void thread_join(HANDLE thread, const char *name)
{
	const NTSTATUS joined = NtWaitForSingleObjectEx(thread, USER_MODE, 0, &JOIN_TIMEOUT);
	if (joined != STATUS_SUCCESS)
		xsdk_log_write("xplayer: a thread %s não terminou: 0x%08X", name, (unsigned)joined);
	(void)NtClose(thread);
}

// ---------------------------------------------------------------------------------------------------------------
// A interface do motor, chamada pela thread principal.

static HANDLE decoder_handle;
static HANDLE feeder_handle;

bool player_open(void)
{
	ring = calloc((size_t)RING_FRAMES * 2, sizeof *ring);
	if (!ring)
		return false;
	if (!sfx_init())
		xsdk_log_write("xplayer: sons de interação sem memória (ficam mudos)");
	NTSTATUS status = xsdk_audio_open(0);
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("xplayer: xsdk_audio_open falhou: 0x%08X", (unsigned)status);
		return false;
	}
	status = xsdk_thread_create_on(&decoder_handle, DECODER_STACK_BYTES, decode_thread, NULL, DECODER_HW_THREAD);
	if (!NT_SUCCESS(status))
		xsdk_log_write("xplayer: thread do decoder falhou: 0x%08X", (unsigned)status);
	status = xsdk_thread_create_on(&feeder_handle, FEEDER_STACK_BYTES, feed_thread, NULL, FEEDER_HW_THREAD);
	if (!NT_SUCCESS(status))
		xsdk_log_write("xplayer: thread do feeder falhou: 0x%08X", (unsigned)status);
	return decoder_handle && feeder_handle;
}

void player_close(void)
{
	STORE(quit, 1);
	if (feeder_handle || decoder_handle) {
		const NTSTATUS status = xsdk_audio_close();
		if (!NT_SUCCESS(status))
			xsdk_log_write("xplayer: xsdk_audio_close falhou: 0x%08X", (unsigned)status);
	}
	if (feeder_handle)
		thread_join(feeder_handle, "do feeder");
	if (decoder_handle)
		thread_join(decoder_handle, "do decoder");
	sfx_free();
}

void player_start(uint32_t track)
{
	STORE(want_radio, -1);
	STORE(paused, 0);
	STORE(want_track, (int32_t)track);
	__atomic_add_fetch(&track_gen, 1, __ATOMIC_RELEASE);
}

void player_stop(void)
{
	STORE(want_radio, -1);
	STORE(want_track, -1);
	__atomic_add_fetch(&track_gen, 1, __ATOMIC_RELEASE);
}

void player_toggle_pause(void) { STORE(paused, !LOAD(paused)); }
bool player_paused(void) { return LOAD(paused) != 0; }
uint32_t player_elapsed_s(void) { return LOAD(played_frames) / XSDK_AUDIO_RATE_HZ; }
uint32_t player_duration_s(void) { return LOAD(duration_s); }
uint32_t player_volume(void) { return LOAD(volume); }
void player_set_volume(uint32_t v) { STORE(volume, v > 100 ? 100 : v); }

// A faixa foi lida até o fim e o anel esvaziou.
bool player_finished(bool early)
{
	if (LOAD(want_radio) >= 0)
		return false;
	const uint32_t fade = early && !LOAD(paused) ? LOAD(fade_s) * XSDK_AUDIO_RATE_HZ : 0;
	const uint32_t limit = fade ? fade + 4800 : XSDK_AUDIO_FRAME_SAMPLES;
	return LOAD(done_gen) == LOAD(track_gen) && LOAD(ring_head) - LOAD(ring_tail) < limit;
}

void player_start_fade(uint32_t track)
{
	STORE(fade_gen, LOAD(track_gen) + 1);
	player_start(track);
}

void player_set_fade(uint32_t seconds) { STORE(fade_s, seconds > 4 ? 4 : seconds); }
void player_set_eq(uint32_t band, int level) { STORE(eq_level[band % 3], level < -4 ? -4 : (level > 4 ? 4 : level)); }
uint32_t player_position(void) { return LOAD(played_frames); }
uint32_t player_hop_count(void) { return LOAD(hop_count); }

void player_hop(uint32_t i, float *flux, int *band)
{
	const uint32_t bits = LOAD(hop_flux[i % 512]);
	memcpy(flux, &bits, 4);
	*band = (int)LOAD(hop_band[i % 512]);
}

void player_start_radio(uint32_t station)
{
	STORE(paused, 0);
	STORE(want_track, -1);
	STORE(want_radio, (int32_t)station);
	__atomic_add_fetch(&track_gen, 1, __ATOMIC_RELEASE);
}

int32_t player_radio(void) { return LOAD(want_radio); }
uint32_t player_radio_state(void) { return LOAD(radio_state); }
