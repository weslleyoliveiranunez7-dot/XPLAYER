#include "store.h"

#include <stdio.h>
#include <string.h>

#include "xsdk/log.h"

static const char *const FILE_PATH = "game:/xplayer.dat";
uint8_t store_mask[MAX_TRACKS];
// Linhas de músicas que não foram achadas agora (pen drive fora): voltam para o arquivo.
static char orphans[64 * 1024];
static size_t orphan_used;

void store_load(int32_t settings[SET_COUNT])
{
	FILE *const f = fopen(FILE_PATH, "r");
	if (!f)
		return;
	char line[PATH_BYTES + 16];
	while (fgets(line, sizeof line, f)) {
		int key = 0, value = 0, at = 0;
		if (sscanf(line, "S %d %d", &key, &value) == 2) {
			if (key >= 0 && key < SET_COUNT)
				settings[key] = value;
		} else if (sscanf(line, "L %d %n", &key, &at) == 1 && at > 0 && key >= 0 && key < LIST_COUNT) {
			char *const path = line + at;
			path[strcspn(path, "\r\n")] = '\0';
			uint32_t i = 0;
			while (i < track_count && strcmp(tracks[i].path, path) != 0)
				i++;
			if (i < track_count)
				store_mask[i] |= (uint8_t)(1u << key);
			else if (orphan_used + strlen(path) + 8 < sizeof orphans)
				orphan_used += (size_t)snprintf(orphans + orphan_used, sizeof orphans - orphan_used, "L %d %s\n",
					key, path);
		}
	}
	fclose(f);
}

bool store_save(const int32_t settings[SET_COUNT])
{
	FILE *const f = fopen(FILE_PATH, "w");
	bool ok = f != NULL;
	if (f) {
		for (int i = 0; i < SET_COUNT; i++)
			ok = fprintf(f, "S %d %d\n", i, (int)settings[i]) > 0 && ok;
		for (uint32_t t = 0; t < track_count; t++)
			for (int n = 0; n < LIST_COUNT; n++)
				if (store_mask[t] >> n & 1)
					ok = fprintf(f, "L %d %s\n", n, tracks[t].path) > 0 && ok;
		ok = fwrite(orphans, 1, orphan_used, f) == orphan_used && ok;
		ok = fclose(f) == 0 && ok;
	}
	xsdk_log_write("%s: xplayer: salvar configurações e listas", ok ? "PASS" : "FAIL");
	return ok;
}
