# xplayer: player de música para o Xbox 360. Veja o README.md para compilar.
cmake_minimum_required(VERSION 3.25)
project(xplayer C)

add_executable(xplayer main.c app.c board.c ui.c covers.c library.c tags.c player.c vinyl.c wall.c store.c game.c lyrics.c radio.c tv.c room.c sfx.c games.c shop.c minimp3_impl.c stb_impl.c)
set_target_properties(xplayer PROPERTIES C_STANDARD 17 C_EXTENSIONS ON)
# minimp3 devolve floats, sem as rotinas SIMD de x86/ARM; todas as pontas precisam do mesmo.
# stb_image: só JPEG e PNG, sem stdio (as capas são lidas para a memória antes).
target_compile_definitions(xplayer PRIVATE MINIMP3_FLOAT_OUTPUT MINIMP3_NO_SIMD
	STBI_ONLY_JPEG STBI_ONLY_PNG STBI_NO_STDIO STBI_NO_LINEAR STBI_NO_HDR)
target_compile_options(xplayer PRIVATE -Wall -Wextra -Werror)
# O código do minimp3 e do stb não é nosso: sem os avisos deles.
set_source_files_properties(minimp3_impl.c stb_impl.c PROPERTIES COMPILE_OPTIONS "-w")
# Escreve xplayer_shaders.h, com quad_vert e quad_frag.
xsdk_add_shaders(xplayer quad.vert quad.frag)
xsdk_add_xex(xplayer NAME "XPlayer")
