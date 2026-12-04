# Atualizar o XPlayer no Debian (v12)

Use `xplayer-debian-v12.zip` (código). Os wallpapers vão em 2 zips: extraia `xplayer-walls-v12-parte1.zip` e `parte2.zip` na MESMA pasta, formando `walls/` com 37 arquivos.

1. Extraia o zip do código. Abra `\\wsl$\Debian\home\SEU_USUARIO` no Explorador do Windows e copie a pasta `xplayer` de dentro do zip
   por cima da sua (substituir tudo). Seus arquivos `minimp3.h` e `stb_image.h` continuam lá, não apague.
2. Se não tiver esses dois arquivos na pasta, baixe:
```
curl -L -o ~/xplayer/minimp3.h https://raw.githubusercontent.com/lieff/minimp3/master/minimp3.h
```
```
curl -L -o ~/xplayer/stb_image.h https://raw.githubusercontent.com/nothings/stb/master/stb_image.h
```
3. Compile:
```
cd ~/xplayer
```
```
cmake --build build
```
Se disser que não achou `build`, rode antes:
```
cmake --fresh -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=$HOME/xsdk/cmake/xsdk.cmake -DXSDK_TOOLCHAIN=$HOME/xsdk-gcc -DCMAKE_BUILD_TYPE=RelWithDebInfo
```
4. Mande `build/xplayer.xex` por FTP por cima do antigo e a pasta `walls` (42 MB) ao lado do `.xex`, trocando a antiga.
5. Mande para a Claude: foto da TV (menu inicial, Álbuns, Cover Flow), o `xplayer.log`, e se o wallpaper engasga.
