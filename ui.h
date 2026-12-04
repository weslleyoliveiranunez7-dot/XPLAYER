// O desenho da interface: uma lista de comandos (retângulos, imagens, texto) montada a cada quadro e enviada à GPU
// de uma vez, na ordem em que foi pedida. Cores 0xAARRGGBB; posições em pixels a partir do canto superior esquerdo.
#ifndef XPLAYER_UI_H
#define XPLAYER_UI_H

#include <stdbool.h>
#include <stdint.h>

#include "xsdk/texture.h"

bool ui_open(uint32_t width, uint32_t height);
void ui_close(void);
void ui_begin(void);
void ui_rect(float x, float y, float w, float h, uint32_t color);
// Degradê vertical: top em cima, bottom embaixo.
void ui_gradient(float x, float y, float w, float h, uint32_t top, uint32_t bottom);
void ui_image(const XsdkTexture *texture, float x, float y, float w, float h, uint32_t tint);
// Quadrilátero livre: 4 cantos em volta (xy), uv opcional, uma cor por canto. texture NULL: liso.
void ui_quad4(const XsdkTexture *texture, const float xy[8], const float uv[8], const uint32_t colors[4]);
// Polígono convexo liso em leque; xy: 2 floats e rgba: 4 floats (0 a 1) por canto.
void ui_fan(const float *xy, const float *rgba, int n);
// true se algum desenho foi descartado por falta de espaço.
bool ui_overflowed(void);
void ui_text(float x, float y, uint32_t scale, uint32_t color, const char *utf8);
// Texto centrado em x.
float ui_text_width(uint32_t scale, const char *utf8);
void ui_text_center(float cx, float y, uint32_t scale, uint32_t color, const char *utf8);
void ui_end(uint32_t frame_address, uint32_t clear_argb);

// Mistura duas cores 0xAARRGGBB: t de 0 (a) a 1 (b).
uint32_t ui_mix(uint32_t a, uint32_t b, float t);
// A mesma cor com o alfa trocado.
uint32_t ui_alpha(uint32_t color, uint32_t alpha);

#endif
