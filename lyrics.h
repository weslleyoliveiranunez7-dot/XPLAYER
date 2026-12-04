// Letras sincronizadas: arquivo .lrc (UTF-8) com o mesmo nome do MP3, na mesma pasta.
#ifndef XPLAYER_LYRICS_H
#define XPLAYER_LYRICS_H
void lyrics_load(const char *mp3_path); // só relê quando o caminho muda
int lyrics_count(void);
int lyrics_at(double seconds); // linha atual, ou -1 antes da primeira
const char *lyrics_line(int i); // "" fora da letra
#endif
