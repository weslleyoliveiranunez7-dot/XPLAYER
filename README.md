# XPlayer — seu iPod no Xbox 360

Player de música homebrew para Xbox 360 com RGH, feito com o **XSDK**. Projeto independente, sem ligação com Microsoft ou Apple.

**Recursos:** álbuns, artistas, músicas e fila · Cover Flow · Modo Vinil · Modo Cinema · wallpapers animados · letras (`.lrc`) · rádios online · favoritas e playlists · equalizador, crossfade e temporizador · TV de tubo (vídeos) · Xplayer Games (jogo de ritmo).

---

## Sumário

1. [Instalação rápida](#1-instalação-rápida)
2. [Usando o `.xex` separado](#2-usando-o-xex-separado)
3. [Estrutura de pastas no console](#3-estrutura-de-pastas-no-console)
4. [Pasta `Music`](#4-pasta-music)
5. [Pasta `tv`](#5-pasta-tv)
6. [Outros arquivos opcionais](#6-outros-arquivos-opcionais)
7. [Controles](#7-controles)
8. [Compilar do zero](#8-compilar-do-zero)
9. [Estrutura do repositório](#9-estrutura-do-repositório)
10. [Problemas comuns](#10-problemas-comuns)

---

## 1. Instalação rápida

1. Crie uma pasta no console, por exemplo `Hdd1:\Homebrew\XPlayer\`.
2. Envie por FTP o `xplayer.xex` para essa pasta.
3. (Opcional) Envie ao lado dele as pastas `walls`, `tv` e `music`.
4. Coloque seus MP3 em `Hdd1:\Music` (ou em `Music` num pen drive).
5. Abra o `xplayer.xex` pelo Aurora (ou seu dashboard).

O log `xplayer.log` é criado ao lado do `.xex` a cada execução. Se algo falhar, ele é o primeiro lugar para olhar.

## 2. Usando o `.xex` separado

O `xplayer.xex` roda sozinho. Tudo o mais é opcional e o app simplesmente ignora o que não achar.

- **Só o `.xex`:** abre normalmente. Se existir música em `Hdd1:\Music` ou no pen drive, ela aparece. Sem `walls`, não há wallpaper animado. Sem `tv`, a TV não tem vídeos.
- **Recursos ao lado do `.xex`:** `walls/`, `tv/`, `music/`, `radios.txt`, `jogos.txt`, `prancha.png`, `relogio.txt` e `elyndra/` precisam estar **na mesma pasta do `.xex`**. O app os procura ali (`game:/`).
- **Se mover o `.xex`, mova as pastas junto.**
- **Saves e log** (`xplayer.dat`, `xplayer_*.dat`, `xplayer.log`) são criados sozinhos ao lado do `.xex`. Não envie esses arquivos de outro console.
- **Atualizar:** envie o `.xex` novo por cima do antigo. Os saves ficam.

> Use sempre o `build/xplayer.xex` gerado pelo CMake. Não renomeie o `.xex` de outra versão para `xplayer.xex`.

## 3. Estrutura de pastas no console

```
Hdd1:\Homebrew\XPlayer\          <- pasta própria (qualquer nome)
├── xplayer.xex                  <- o executável
├── xplayer.log                  <- gerado automaticamente
├── walls\                       <- wallpapers (w00.xpw, w01.xpw, ...)
├── tv\                          <- vídeos da TV (ver seção 5)
│   ├── abertura\
│   ├── chamadas\
│   └── videos\
├── music\                       <- opcional: músicas ao lado do .xex
├── radios.txt                   <- opcional: suas rádios
├── jogos.txt                    <- opcional: lista de jogos
├── prancha.png                  <- opcional: prancha própria do jogo
└── relogio.txt                  <- opcional: fuso horário

Hdd1:\Music\                     <- músicas (local principal)
Pen drive: \Music\               <- ou aqui
```

## 4. Pasta `Music`

### Onde colocar

O XPlayer procura MP3 nestes três lugares (nesta ordem) e junta tudo:

| Local | Caminho no console |
|---|---|
| Pen drive | `Music` na raiz do pen drive |
| Disco rígido | `Hdd1:\Music` |
| Ao lado do `.xex` | `music` na pasta do XPlayer |

### Como organizar

Subpastas valem, até **3 níveis**. O formato recomendado é:

```
Music\
└── Nome do Artista\
    └── Nome do Álbum\
        ├── cover.jpg
        ├── 01 - Primeira faixa.mp3
        ├── 01 - Primeira faixa.lrc      <- letra (opcional)
        └── 02 - Segunda faixa.mp3
```

### Formato dos arquivos

| Item | Regra |
|---|---|
| Áudio | Só **MP3** (`.mp3`, maiúscula ou minúscula). Outros formatos são ignorados |
| Tags | ID3 com artista, álbum, título e número da faixa. É por elas que o app agrupa em álbuns e artistas |
| Capa | Embutida na tag ID3 (JPEG ou PNG) **ou** um arquivo na pasta do álbum: `cover.jpg`, `folder.jpg`, `front.jpg`, `album.jpg`, `cover.png`, `folder.png`, `AlbumArt.jpg` |
| Tamanho da capa | Até 4096 px de lado e 16 megapixels. Só JPEG e PNG. Algo em torno de 600×600 já fica ótimo |
| Letra | `Musica.lrc` (UTF-8, com tempos) com o **mesmo nome** do `Musica.mp3`, na mesma pasta |
| Limites | 2048 músicas, 512 álbuns, 256 artistas |

Para testar bem, use MP3 com tags e capa, de pelo menos 2 álbuns e 2 artistas.

## 5. Pasta `tv`

A TV de tubo toca vídeos pequenos (256×144) no menu **TV** e também dentro do quarto. O console não decodifica MP4 aqui, então os vídeos precisam ser convertidos antes para o formato do XPlayer: um arquivo **`.xtv`** (vídeo) mais um **`.mp3`** (áudio) com o **mesmo nome**.

### Estrutura

```
tv\
├── abertura\            <- vinhetas de abertura
│   ├── Abertura.xtv
│   └── Abertura.mp3
├── chamadas\            <- chamadas curtas (entram antes e no meio do episódio)
│   ├── Chamada_1.xtv
│   └── Chamada_1.mp3
└── videos\              <- episódios e vídeos
    ├── Meu_Desenho_01.xtv
    └── Meu_Desenho_01.mp3
```

### Regras

| Item | Regra |
|---|---|
| Vídeo `.xtv` | MJPEG, **256×144**, de 1 a 60 fps, cada quadro com até 256 KB |
| Áudio `.mp3` | Mesmo nome do `.xtv`, MPEG-1 Layer 3, **48 kHz**, taxa fixa (CBR), **sem tag ID3 e sem cabeçalho Xing** |
| Nome | `_` vira espaço no título mostrado na lista |
| Limites | Até **64 vídeos** no total e caminho de até 160 caracteres |
| Ordem | A lista mostra primeiro abertura, depois chamadas, depois vídeos, cada grupo em ordem alfabética |

No **quarto**, a TV liga com 2 s de barras de cor, depois toca uma chamada, um episódio sorteado, outra chamada no meio e o resto do episódio, e segue para outro episódio. A abertura não toca no quarto. Ela precisa de pelo menos 1 vídeo em `tv/videos`. O corte no meio só funciona se o MP3 estiver no formato acima.

### Como converter um vídeo

Use o script `tools/xtv_convert.py` (precisa de Python 3 e [ffmpeg](https://ffmpeg.org/) instalados):

```bash
python3 tools/xtv_convert.py meu_video.mp4 saida/videos/Meu_Desenho_01
```

Isso cria `Meu_Desenho_01.xtv` e `Meu_Desenho_01.mp3` na pasta `saida/videos`. Copie os dois para `tv/videos` no console.

Opções:

| Opção | Padrão | Para que serve |
|---|---|---|
| `--fps N` | 24 | Quadros por segundo (1 a 60) |
| `--qualidade N` | 5 | Qualidade do JPEG: 2 é a melhor, 31 a pior. Aumente se der "quadro passa de 256 KB" |
| `--kbps N` | 128 | Bitrate do MP3 |

O vídeo é redimensionado para caber em 256×144 com barras pretas se a proporção for diferente.

**Formato do `.xtv`** (para quem quiser fazer o próprio conversor, números em big-endian): `"XTV1"`, largura, altura, fps, quadros; depois `quadros + 1` posições (contadas do início do arquivo) e os JPEGs em sequência. O quadro `i` vai de `pos[i]` até `pos[i+1]`.

## 6. Outros arquivos opcionais

| Arquivo | Onde | Formato |
|---|---|---|
| `walls/` | ao lado do `.xex` | `w00.xpw`, `w01.xpw`, ... (640×360; os antigos 512×288 ainda funcionam). A numeração precisa ser **sem buracos**: o app para no primeiro número que faltar |
| `radios.txt` | ao lado do `.xex` | Uma por linha: `Nome\|Gênero\|Cidade\|http://servidor:porta/caminho`. Só MP3 por `http://` |
| `jogos.txt` | ao lado do `.xex` | Uma por linha: `Nome\|Hdd1:\Games\Pasta\default.xex` |
| `prancha.png` | ao lado do `.xex` | Prancha própria do jogo de ritmo, até 1024×2048 |
| `relogio.txt` | ao lado do `.xex` | Um número de fuso de -12 a 14 (padrão `-3`, Brasília). Controla dia e noite do quarto |
| `elyndra/NN.png` | ao lado do `.xex` | Sprites dos chefes: 4 quadros de 192×192 lado a lado (768×192). Sem o arquivo, aparece um quadrado colorido |

Rádios: links `https://` são tentados como `http://` (o console não tem TLS). Rádio que não tiver http/MP3 é escondida até fechar o app.

## 7. Controles

| Botão | Ação |
|---|---|
| Direcional | Navegar |
| A | Abrir / tocar / pausar |
| B | Voltar |
| Start | Opções (favoritar, playlists, fila) |
| Y | Trocar de aba ou de modo (normal, vinil, cinema) |
| LB / RB | Faixa anterior / próxima |
| LT / RT | Volume − / + |
| Back | Toque: abre/fecha "Reproduzindo agora". **Segurar 1,5 s: sai** |

Abas da biblioteca: Álbuns (grade de capas), Artistas, Músicas, Fila. Aleatório e repetir ficam em Configurações.

**Rádios:** Esq/Dir muda o gênero, Start pesquisa, Y liga o Modo Rádio (dial de FM: Esq/Dir sintoniza, LB/RB troca a banda, Y ou B voltam).
**Jogos:** jogo de ritmo com 4 dificuldades, 1 ou 2 jogadores (o 2 usa o controle 2), pausa com Start. Zumbi Beat: LB/RB socos, A chute, Y super, Start pausa.

## 8. Compilar do zero

Compilar exige o **XSDK** e o cross-compiler; o GCC comum do Debian não gera um XEX válido. Este repositório não inclui o XSDK.

**Pré-requisitos (Debian/WSL):**

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build git curl python3
```

Confira se existem `~/xsdk/cmake/xsdk.cmake` e `~/xsdk-gcc/`.

**Baixe os dois headers externos** para dentro da pasta `xplayer/` (a que tem o `CMakeLists.txt`):

```bash
curl -fL --retry 3 -o minimp3.h https://raw.githubusercontent.com/lieff/minimp3/master/minimp3.h
curl -fL --retry 3 -o stb_image.h https://raw.githubusercontent.com/nothings/stb/master/stb_image.h
```

**Compile:**

```bash
rm -rf build
cmake -S . -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$HOME/xsdk/cmake/xsdk.cmake" \
  -DXSDK_TOOLCHAIN="$HOME/xsdk-gcc" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
```

O resultado é `build/xplayer.xex`. Para conferir que é o arquivo novo: `ls -lh build/xplayer.xex` e `sha256sum build/xplayer.xex`.

**Gerar o pacote de release** (`XPlayer-1.0-Xbox360.zip` na home, com `.xex`, `LEIA-ME.txt` e `walls/`): `sh publicar/publicar.sh`.

## 9. Estrutura do repositório

| Arquivo | Função |
|---|---|
| `main.c` | Inicia tudo |
| `app.c` | Telas e controle |
| `ui.c` | Desenho (retângulos, imagens, texto) |
| `covers.c` | Capas na GPU |
| `library.c` | Varredura de pastas, agrupamento e capas |
| `tags.c` | Leitor ID3 |
| `player.c` | Decoder e áudio |
| `lyrics.c` | Letras `.lrc` |
| `radio.c` | Rádios online |
| `tv.c` | TV de tubo (`.xtv`) |
| `wall.c` | Wallpapers |
| `vinyl.c` | Modo Vinil |
| `room.c` | Quarto 3D |
| `game.c`, `games.c`, `board.c` | Jogos e pranchas |
| `store.c` | Saves |
| `quad.vert` / `quad.frag` | Shaders |
| `tools/` | Scripts auxiliares (`xtv_convert.py`, `pranchas.py`, `xpw_melhorar.py`) |
| `docs/` | Notas do projeto, conceito da interface e guia de instalação no Debian |
| `extras/` | Referência do XSDK (`xsdk-ref.zip`) |
| `tv/`, `music/` | Pastas de exemplo, prontas para receber os arquivos |
| `walls/` | Wallpapers (`.xpw`) |

**Sugestão de `.gitignore`:**

```
build/
*.log
*.dat
```

## 10. Problemas comuns

| Sintoma | O que verificar |
|---|---|
| Biblioteca vazia | Os arquivos são `.mp3`? Estão em `Hdd1:\Music`, `Music` no pen drive ou `music` ao lado do `.xex`? Passam de 3 níveis de subpasta? |
| Música sem capa | Falta capa na tag ID3 e `cover.jpg` na pasta do álbum |
| Sem wallpaper | A pasta `walls` está ao lado do `.xex`? Há buraco na numeração? |
| TV vazia | Os arquivos estão em `tv/abertura`, `tv/chamadas` ou `tv/videos`? Cada `.xtv` tem o `.mp3` de mesmo nome? |
| TV não abre o vídeo | O `.xtv` é 256×144? Veja `xplayer.log` (procure "TV não abriu") |
| TV do quarto não liga | Falta pelo menos um vídeo em `tv/videos` |
| Rádio não toca | A emissora precisa de link `http://` com MP3 (sem AAC, OGG ou playlist) |
| Falha ao compilar | `xsdk.cmake` ou `~/xsdk-gcc` ausentes; `minimp3.h` ou `stb_image.h` faltando na pasta `xplayer/` |
