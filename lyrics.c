#include "lyrics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINES = 400, TEXT = 128 };

static struct {
	float time;
	char text[TEXT];
} line[LINES];
static int count;
static char loaded[1024];

static int by_time(const void *x, const void *y)
{
	const float a = *(const float *)x, b = *(const float *)y;
	return (a > b) - (a < b);
}

void lyrics_load(const char *mp3_path)
{
	if (strcmp(loaded, mp3_path) == 0)
		return;
	snprintf(loaded, sizeof loaded, "%s", mp3_path);
	count = 0;
	char path[1024];
	snprintf(path, sizeof path - 4, "%s", mp3_path);
	char *const dot = strrchr(path, '.');
	if (!dot)
		return;
	memcpy(dot, ".lrc", 5);
	FILE *const f = fopen(path, "rb");
	if (!f)
		return;
	char row[512];
	while (fgets(row, sizeof row, f)) {
		const char *p = strncmp(row, "\xEF\xBB\xBF", 3) == 0 ? row + 3 : row;
		float times[8];
		int n = 0;
		while (*p == '[') {
			char *end;
			const long min = strtol(p + 1, &end, 10);
			if (end == p + 1 || *end != ':')
				break; // etiqueta como [ar:...]
			const float sec = strtof(end + 1, &end);
			if (*end != ']')
				break;
			if (n < 8)
				times[n++] = (float)min * 60.0f + sec;
			p = end + 1;
		}
		const size_t len = strcspn(p, "\r\n");
		for (int i = 0; i < n && count < LINES; i++, count++) {
			line[count].time = times[i];
			snprintf(line[count].text, TEXT, "%.*s", (int)len, p);
		}
	}
	fclose(f);
	qsort(line, (size_t)count, sizeof line[0], by_time);
}

int lyrics_count(void) { return count; }

int lyrics_at(double seconds)
{
	int i = -1;
	while (i + 1 < count && (double)line[i + 1].time <= seconds)
		i++;
	return i;
}

const char *lyrics_line(int i) { return i >= 0 && i < count ? line[i].text : ""; }
