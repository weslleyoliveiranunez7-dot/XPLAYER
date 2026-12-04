// xplayer: player de música para o Xbox 360, feito com xsdk. Biblioteca por álbuns e artistas (tags ID3 e capas),
// mini player, fila e Reproduzindo agora. Roda até segurar Back, ou até o título ser deixado pelo Xbox Home do Guide.
//
// Threads: a principal desenha e lê o controle (app.c); a do decoder e a do alimentador tocam (player.c); uma lê a
// biblioteca no começo (library.c) e outra decodifica as capas (covers.c).

#include <stdbool.h>
#include <stdint.h>

#include "app.h"
#include "library.h"
#include "player.h"
#include "ui.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/text.h"

enum {
	BUFFERS = 2,
	SWAP_INTERVAL = 1,
};

static uint32_t passed_count;
static uint32_t failed_count;

static void check(const char *name, bool passed)
{
	xsdk_log_write("%s: %s", passed ? "PASS" : "FAIL", name);
	passed_count += passed;
	failed_count += !passed;
}

int main(void)
{
	xsdk_log_write("xplayer: Y troca de aba, A abre/toca, Start opções, Back player (segurar sai), LB/RB faixa, LT/RT volume");
	// Sem a logo do SDK: a abertura do XPlayer é desenhada em app.c.
	NTSTATUS status = xsdk_gpu_open();
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("xplayer: xsdk_gpu_open falhou: 0x%08X", (unsigned)status);
		return 1;
	}
	uint32_t width = 0;
	uint32_t height = 0;
	status = xsdk_present_open(XSDK_DISPLAY_720P, BUFFERS, SWAP_INTERVAL, &width, &height);
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("xplayer: xsdk_present_open falhou: 0x%08X", (unsigned)status);
		return 1;
	}
	xsdk_log_write("xplayer: a tela é %ux%u", (unsigned)width, (unsigned)height);
	status = xsdk_text_open();
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("xplayer: xsdk_text_open falhou: 0x%08X", (unsigned)status);
		return 1;
	}
	const bool ui_ok = ui_open(width, height);
	check("xplayer: a interface abriu (shaders, textura, memória)", ui_ok);
	if (!ui_ok)
		return 1;
	check("xplayer: o áudio abriu", player_open());

	app_run(width, height);

	check("xplayer: todo o desenho coube na memória de vértices", !ui_overflowed());

	check("xplayer: achou MP3 nas pastas", track_count > 0);
	check("xplayer: agrupou álbuns e artistas", album_count > 0 && artist_count > 0);
	player_close();
	(void)xsdk_gpu_wait(xsdk_gpu_fence(), 1000);
	ui_close();
	xsdk_text_close();
	xsdk_present_close();
	status = xsdk_gpu_close();
	if (!NT_SUCCESS(status))
		xsdk_log_write("xplayer: xsdk_gpu_close falhou: 0x%08X", (unsigned)status);
	xsdk_log_write("xplayer: checks: %u passed, %u failed", (unsigned)passed_count, (unsigned)failed_count);
	return 0;
}
