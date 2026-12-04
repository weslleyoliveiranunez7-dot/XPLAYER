# HANDOFF — XPlayer (player de música para Xbox 360 com xsdk)

Para continuar em uma conversa nova: envie este zip (HANDOFF.md + xplayer/ + docs/ + xsdk-ref.zip), e diga
"continue do HANDOFF.md". Responda em português.

## Quem e como
- O usuário tem um Xbox 360 com RGH, usa Windows e compila no Debian do WSL (xsdk em `~/xsdk`, toolchain em
  `~/xsdk-gcc`). Envia o `.xex` por FTP (Aurora) e devolve o log `<titulo>.log`.
- Objetivo: app de música (e depois vídeo) offline, estilo Spotify/iPod, como `.xex` homebrew.
- O Claude não consegue compilar nem rodar nada para o Xbox 360 (sem o toolchain, sem rede). Só se confere a sintaxe
  com gcc do PC e um minimp3.h de mentira. Todo teste real é do usuário: ele compila, roda e manda o log.

## LEIA PRIMEIRO (27/11/2026)
- Código atual: Etapa 7. O usuário testou até a Etapa 2 (v2) e ficou de mandar o log; da 3 em diante nada foi
  compilado nem testado. As seções das etapas mais abaixo valem sobre os textos antigos (controles, próximo passo).
- Etapa 8 (sem teste): temporizador para pausar, ajuste de atraso do jogo, recorde, barras no Modo Cinema.
- Nada usa o botão X (o controle do usuário não tem). No jogo: LT LB RB RT A, Y poder, Back sai.
- Próximo passo: compilar, testar, mandar erro ou `xplayer.log` e fotos; no jogo, dizer se as notas chegam cedo ou tarde.
- Prévias mostradas ao usuário eram simulações, anteriores ao jogo.

## Etapa 9 (27/11/2026, sem teste no console)
- Logo do SDK (vulkan4xenon) removida: `main.c` não chama mais `xsdk_splash_show`; abertura própria em `app.c` (`draw_intro`,
  Início/A pula). Se o título não abrir sem a splash, voltar a chamá-la e avisar.
- Visual VIP: paleta preto/grafite + dourado (`COLOR_BLUE` agora é dourado), menu discreto, listas com miniatura da capa e
  seleção sempre no meio da janela (`follow_center`).
- Rádios: `radio.c` (catálogo + `game:/radios.txt` com `Nome|Gênero|Cidade|http://host:porta/caminho`, busca do fluxo no
  radio-browser, HTTP/1.0 sem TLS) e `player.c` (decoder lê do socket). SÓ MP3 por http://: AAC e https não tocam. Os links
  não foram testados; `radio_close` usa `close()` (trocar por `closesocket` se o SDK exigir).
- Jogo: notas longas (segurar o traste), cauda, pontos por segurar, faíscas, braço pulsa na batida, wallpaper animado de fundo
  (Esquerda/Direita troca). `game_update(pressed, held, star)`.
- Próximo: compilar, mandar o log; dizer se a rádio conecta, se as notas longas pontuam e se o jogo sem splash abre.

## Estado atual
- **v1 FUNCIONOU no console** (lista simples). **v2 (Etapa 2) escrita, NÃO testada no console**: compila no PC com
  stubs (gcc -fsyntax-only, -Wall -Wextra -Werror); `tags.c` foi testado de verdade no PC (ID3 v2.3 com UTF-16,
  Latin-1, UTF-8, APIC e ID3v1). Nunca rodou no Xbox: o primeiro teste pode achar erros de shader/GPU.
- Estrutura (`xplayer/`): `main.c` (início) · `app.c` (telas, controle, fila, popup) · `ui.c` (lista de desenho: quads
  com textura/cor/degradê + texto, enviada de uma vez no fim do quadro, 3 regiões de vértices em rodízio) ·
  `covers.c` (96 texturas 128x128 de cache, thread decodifica, principal sobe 2 por quadro) · `library.c` (thread
  varre pastas e lê tags; agrupa álbuns/artistas por ordenação; decodifica capa com stb_image, 128x128 por média 4x4,
  cor de destaque) · `tags.c` · `player.c` (o áudio da v1, agora pulando a tag ID3) · `quad.vert/.frag`.
- Telas: abas Álbuns (grade 5 colunas, realce azul que cresce), Artistas (A filtra os álbuns do artista, B volta),
  Músicas, Fila; detalhe do álbum; Reproduzindo agora (fundo com a cor da capa); mini player em toda tela;
  popup X (tocar / a seguir / adicionar à fila / remover). Back: toque = Reproduzindo agora, segurar 1,5 s = sai
  (mudou: antes Back saía). Y troca de aba, Start liga aleatório, LT/RT volume, LB/RB faixa.
- Baixar para a pasta: `minimp3.h` e `stb_image.h` (links no README.md). Compilar como no README.
- Riscos a olhar no log/tela do primeiro teste: `shaders falharam` (layout com cor FLOAT4, `vec4 a_color`; se falhar,
  a causa mais provável é esse layout), texto não aparecendo depois dos retângulos (ordem/estado após `xsdk_text_draw`),
  capas pretas/embaralhadas (upload de textura A8R8G8B8 tiled), glifos ♪ ▶ ‖ ◀ que a fonte não tenha (aparece caixa).
- Limites: 2048 faixas, 512 álbuns, 256 artistas; só 720p; durações são estimadas pelo bitrate do 1º frame.

## Etapa 3 (Modo Vinil): escrita, NÃO testada no console
`vinyl.c/.h`: disco, etiqueta e braço feitos de triângulos (`ui_quad4`), sem shader novo; vértices por região
subiram para 640 KiB. Y em Reproduzindo agora liga/desliga. O áudio pausa/toca na hora; só a animação é gradual.
Falta do conceito: estado CARREGANDO, opções com X na faixa, vistas alternativas. A v2 também segue sem teste.
Próximo: testar (log + foto da tela); depois Cover Flow, Cinema, menu iPod, configurações, favoritas/playlists.

## Etapa 4: escrita, NÃO testada no console
Menu iPod (`S_HOME`), Cover Flow (`S_FLOW`), Modo Cinema e `wall.c` (arquivos `walls/wNN.xpw`, JPEG 512x288 em
sequência, convertidos dos GIFs do usuário). Faltam: configurações, favoritas, playlists, salvar o wallpaper escolhido.
Olhar no teste: fluidez do wallpaper, memória, cores. O usuário ficou de mandar o log da Etapa 2.

## Etapa 5: escrita, NÃO testada no console
`store.c`: favoritas, 4 playlists fixas e configurações em `game:/xplayer.dat`. O controle do usuário não tem X
funcionando: **nada usa X**; Start abre as opções; A pausa. Aleatório/repetir ficam em Configurações.

## Etapa 6: escrita, NÃO testada no console
Crossfade (0 a 4 s, mistura no anel, agora de 5,4 s), equalizador de 3 bandas no feeder, `game.c` (3 pistas A/B/Y,
batidas detectadas no decoder por salto de energia, contagem 5 a 1). Testar: cortes no áudio, sincronia das notas.

## Etapa 7: escrita, NÃO testada no console
Jogo refeito no estilo Guitar Hero III: 5 trastes (LT LB RB RT A), BPM por autocorrelação, notas na grade de meia
batida, acordes, multiplicador x1 a x4, poder (Y), medidor com derrota. Sem notas longas.

## O que o xsdk permite (da documentação do `xsdk-ref.zip`)
- GPU: `xsdk_gpu_*`, shaders GLSL/HLSL por `xsdk_add_shaders`, texturas (`texture.h`), samples `triangle` e `cube`
  mostram quads, matrizes em constantes de shader e textura. Quadro: `xsdk_present_begin` -> `xsdk_gpu_set_target` ->
  desenhar -> `xsdk_gpu_resolve` -> `xsdk_present_end`. Resolve apaga alvo/shaders/textura 0: setar de novo a cada quadro.
- Texto: só a fonte bitmap 10x20 (`xsdk_text_draw`, escala inteira 1 a 8, UTF-8 com Latin-1/Greek/Cyrillic/blocos).
  Fonte bonita exigiria desenhar a nossa em textura (ou imgui-xenon, ver docs/scope/57-text-and-ui.md).
- Áudio: um cliente por título; quadro = 256 amostras x 6 canais, 48 kHz, floats big-endian.
- Arquivos: POSIX/stdio; `game:`, `hdd:`, `usb:`; caminhos relativos ao `.xex`. Arquivo aberto não pode ser
  removido/renomeado. Dá para salvar favoritas/playlists em arquivo ao lado do `.xex`.
- Regras que quebram no console e não no PC (docs/PITFALLS.md): CPU big-endian (dados de PC precisam de swap);
  memória da GPU só com stores de 32 bits (usar o memcpy do xsdk ou `volatile uint32_t*`); `xsdk_gpu_invalidate`
  depois de escrever vértices/texels; cada `xsdk_gpu_alloc` ocupa no mínimo 64 KiB (alocar blocos grandes e dividir);
  sleep demora até 1 ms a mais (compassar quadros pelo `xsdk_present_begin`); constantes de shader em grupos de 4;
  sem `sin/cos` fora de -pi..pi nos shaders; `-Wall -Wextra -Werror` no código.
- Cada mudança deve registrar `PASS:`/`FAIL:` no log e terminar com `checks: n passed, m failed` (AGENTS.md).
- Vídeo: o SDK não traz decodificador. Fica para depois (a avaliar, por exemplo MJPEG).

## Conversas sobre ideias futuras
- Plugin para tocar música durante jogos: em teoria possível (DLL do sistema, `plugin.h`), mas o plugin não pode
  usar libc, `float` nem `xsdk_audio`, e o jogo já usa o driver de áudio; a documentação do SDK diz que plugins ainda
  não foram verificados no console. Decisão: terminar o homebrew antes.
- Ligar o homebrew ao reprodutor de música do sistema: o SDK não tem nenhuma chamada para isso; não inventar nomes
  de funções, só com documentação confiável (libxenon/Xenia) e teste no console.

## Perfil de trabalho
O usuário se confunde com terminal: dar comandos completos, um bloco por passo, e lembrar que `~/pasta` leva a barra.
Respostas curtas (usa o app de celular).

## Etapa 10 (28/11/2026, sem teste no console)
- FEITO — bug da grade de Álbuns (a câmera descia e o álbum sumia): a janela de rolagem ia até y=580, mas o mini player
  escurece a partir de y=528, então a linha selecionada ficava por baixo dele. Agora `follow_grid()` (app.c) rola o
  mínimo para a linha INTEIRA (capa + nome + artista) caber entre `CONTENT_TOP` e `GRID_VIEW_BOTTOM` (528); com folga
  `GRID_PAD` para a capa crescer. Também: rolagem para de tremer (encaixa quando falta < 0,5 px), grade com 6 colunas
  (capas 150, passo 218), barra de rolagem fina à direita (`draw_scrollbar`), e a vista de álbuns zera ao sair do
  filtro de artista (Y ou B). A função antiga `follow()` foi removida (ficaria sem uso e o -Werror quebraria).
- FEITO (sem teste no console) — qualidade dos wallpapers: `wall.c` agora usa 640x360 (antes 512x288) e ainda abre
  arquivos .xpw antigos (estica o quadro). `walls/` foi convertida por `tools/xpw_melhorar.py` (Lanczos + realce leve +
  JPEG q88). LIMITE: sem os GIFs originais não nasce detalhe novo; o ganho é um upscale mais suave e sem blocos de
  JPEG. Para ganho real, reconverter dos GIFs originais em 640x360 (ou maior, trocando `W`/`H` em wall.c). Os arquivos
  novos têm ~41 MB no total (antes 18 MB). Risco a olhar: fluidez do wallpaper e memória (3 texturas de 900 KB).
  Se engasgar, voltar para a `walls/` antiga (funciona com o novo wall.c) ou baixar `QUALITY`/`W`/`H`.
- CONFERIDO no PC: todos os .c passam em `gcc -fsyntax-only -Wall -Wextra -Werror` com os headers reais do xsdk
  (xsdk-ref.zip) e stubs de minimp3/stb_image/shaders. Nada foi compilado nem rodado no Xbox.
- Esta pasta é a v9 + v10 + Etapa 10 juntas: backup completo.
- FALTA — melhorar interface/estrutura: app.c tem ~1900 linhas; dividir em telas (home, biblioteca, agora, jogo, rádio)
  só vale com os outros arquivos (ui.c, covers.c, library.c, tags.c, vinyl.c, wall.c, store.c, headers) para conferir a
  sintaxe. Ideias: títulos em fonte maior, cartões do menu inicial, transições entre telas, indicador de aba.
- Arquivos desta etapa: `xplayer/app.c`, `xplayer/wall.c`, `walls/*.xpw`, `tools/xpw_melhorar.py`, `HANDOFF.md`, `INSTALAR_NO_DEBIAN.md`.

## Etapa 11 (28/11/2026, sem teste no console) — visual anos 2000
- FEITO: tema "Aqua/Y2K" só em `app.c` (nenhum shader novo, nada em ui.c): fundo azul degradê com luzes que flutuam,
  duas faixas de brilho em diagonal e bolhas ocas subindo; cabeçalho e mini player de vidro com brilho; abas e opção
  selecionada em cápsulas de vidro aqua; barras de progresso em cápsula; sombra nos títulos; reflexo da capa (Início
  e Reproduzindo agora); menu inicial num painel de vidro; abertura nova com pílula de vidro; popup e avisos de vidro.
- Helpers novos (app.c): `round_rect`, `gloss`, `glass`, `orb`, `shadow_text`, `draw_decor`, `draw_reflection`.
  Paleta nova nas constantes `COLOR_*` (COLOR_BLUE = azul aqua, COLOR_LBLUE = azul claro). Para mudar o tema, mexa
  nelas e nos números dos helpers.
- Conferido no PC: `gcc -fsyntax-only -Wall -Wextra -Werror` com os headers reais do xsdk (stubs de minimp3/stb).
  As PNG `previa_*.png` são SIMULAÇÕES em Python do que o código desenha (a fonte real é a bitmap do SDK).
- Riscos a olhar no teste: fluidez (cada quadro agora tem mais retângulos: ~400 a mais; o limite do `ui.c` é ~3600
  quadriláteros e 1024 comandos), brilho/cores na TV, legibilidade do texto sobre o azul. Se engasgar, apague as
  bolhas/faixas em `draw_decor()`.
- Não mexi nas telas Vinil, Cinema, Jogo e Cover Flow (usam o fundo novo, mas o desenho próprio ficou igual).
- FALTA: ajustar o que a foto da TV mostrar; estilo anos 2000 no Cover Flow/Vinil/Jogo; dividir app.c em arquivos.
- Arquivos desta etapa: `xplayer/app.c`, `xplayer/README.md`, `HANDOFF.md`, `previa_*.png`, `ATUALIZAR_NO_DEBIAN.md`.

## Etapa 12 (28/11/2026, sem teste no console) — backup v12
- Esta pasta = v9 + v10 + Etapa 10 + Etapa 11 + Etapa 12 (backup completo). `xplayer/app.c` da Etapa 11 é a base (já traz a correção
  da grade de Álbuns: `follow_grid`). O zip v10 que veio sem `wall.c` novo: o `wall.c` 640x360 da Etapa 10 não estava em nenhum
  zip, então foi REFEITO aqui; `tools/xpw_melhorar.py` também foi refeito (os originais se perderam).
- FEITO — wallpapers: `wall.c` com W=640 H=360, MAX_FILE 8 MB, aceita quadros menores (esticados por vizinho mais próximo, então
  `walls/` antiga de 512x288 ainda funciona). `walls/` reconvertida (Lanczos + desfoque 0,5 antes para apagar blocos do JPEG + realce
  leve + JPEG q88 4:4:4): 42 MB, maior arquivo 3,5 MB. LIMITE: sem os GIFs originais não nasce detalhe novo; para ganho real, reconverter
  dos GIFs em 640x360 ou maior. Risco: fluidez e memória (3 texturas 640x360). Se engasgar, voltar à `walls/` de 512x288 (funciona).
- FEITO — interface (só `app.c`): helper `bead()` (esfera de vidro), `header_bar()` (barra de título sem abas), ícones coloridos no menu
  inicial, moldura de vidro + "TOCANDO AGORA" + título em escala 2 no Início, `gloss` nas capas (`draw_cover`), brilho/halo na capa
  selecionada da grade, placa de vidro sob o nome no Cover Flow, barras de título em Cover Flow/Playlists/Listas/Configurações.
- Conferido no PC: `gcc -fsyntax-only -Wall -Wextra -Werror` com headers reais do xsdk + stubs. Nada compilado/rodado no Xbox, e
  NÃO houve prévia visual desta etapa.
- FALTA: ajustar pelo que a foto da TV mostrar; Vinil/Cinema/Jogo ainda no estilo antigo; dividir app.c (2100+ linhas) em telas.

## Etapa 12b (28/11/2026, sem teste no console) — Cinema e Vinil novos
- MODO CINEMA (`draw_cinema`, `cine_*` em app.c): 3 níveis, Baixo esconde e Cima mostra. 0 completo (painel de vidro com capa, texto,
  progresso e barras), 1 só uma pílula pequena (título/artista/progresso), 2 limpo (só o wallpaper). Painéis deslizam suavemente.
  No limpo, a pílula aparece por ~4 s ao apertar algo ou trocar de faixa; aviso "Wallpaper n/N" ao trocar o fundo (Esq/Dir).
- MODO VINIL (`vinyl.c/.h` reescritos): caixa de discos de acrílico azul (Esq/Dir escolhe, A pega o disco) -> a capa sobe, abre como
  porta, o disco sai do envelope, voa em arco ao prato e assenta (4,5 s, `TOTAL=270` quadros); ao assentar `vinyl_take_placed()`
  dispara `play_album(a.vsel)` e o braço desce. Cima (no prato) pausa e devolve o disco à caixa (animação ao contrário).
  B no prato = modo normal; B na caixa = normal; Y = próximo modo. Linha do tempo única `v.t` (0 caixa .. TOTAL prato), `vinyl_draw`
  é função pura de `v.t`: para mexer na animação, ajuste os `ss(u, a, b)`.
- Conferido: sintaxe com headers do xsdk + stubs, e um rasterizador de teste em PC (sem texturas) mostrou a sequência certa.
  Riscos no console: ~1100 quadriláteros por quadro durante a animação (limite do ui.c ~3600), `covers_get` chamado 17x por quadro
  na caixa, e ui_quad4 com ordem de vértices (a porta aberta usa só quads sem inverter).
- FALTA: testar tudo na TV; Jogo ainda no estilo antigo; dividir app.c.

## Etapa 13 (28/11/2026, sem teste no console) — Jogo de ritmo: dificuldades, 2 jogadores, interface
- `game.c/.h` reescritos. Tela de escolha `S_GAMESETUP` (app.c: `draw_game_setup`/`update_game_setup`): dificuldade (Fácil 3 trastes LB RB RT;
  Médio 4; Difícil 5; Expert 5 com mais notas, acordes e tolerância 80 ms; tabela `diffs[]` em game.c) e 1 ou 2 jogadores.
- 2 JOGADORES: o jogador 2 usa o CONTROLE 2 (`XamInputGetState(1, ...)`, lido todo quadro no laço principal -> `game_in2`, `pad2_ok`).
  Duas pistas (escala 0,62), mesma tabela de notas, cada um com placar/sequência/medidor/poder (`Player p[2]`, `Note.taken` é máscara de bits).
  Se o medidor de um zera, ele "sai da banda" e o outro continua; no fim mostra vencedor/empate. Sem controle 2 o app avisa e não começa.
- Novo: pausa (Start), resultado com estrelas por precisão, painéis de vidro azul (HUD acima da pista), pista azul translúcida,
  trastes sem uso escurecidos, "PREPARE-SE" na contagem. Fim de música: A jogar de novo, Y volta à escolha, Back sai.
- Conferido: sintaxe (-Werror) + rasterizador de teste no PC (sem texto/fonte) mostrando 1 e 2 jogadores. NÃO testado no console:
  não sei se o controle 2 com xsdk responde em `XamInputGetState(1,...)` (se não responder, 2 jogadores não começa: ver o log
  `XamInputGetState` e a mensagem "Ligue o controle 2"). Dificuldade e modo não são salvos entre execuções.
- FALTA: salvar dificuldade/recorde por dificuldade; calibrar limiares de `diffs[]` ouvindo músicas reais; mais de 2 jogadores.

## Etapa 14 (28/11/2026, sem teste no console) — Rádios: gênero, pesquisa, Modo Rádio
- Pedido do usuário: colocar as 15 rádios Hunter FM (`text.txt`) + a Rádio Cajá 87.5 FM (`https://server21.srvsh.com.br:8590/stream`, do .m3u dele),
  melhorar a interface das rádios com gênero e pesquisa, criar um "modo rádio" (aparelho de FM com botão de volume e de sintonia) sem tirar o
  modo normal, e tirar da lista as rádios sem http.
- `radio.c/.h`: catálogo só com links diretos (as ~40 antigas, que buscavam no radio-browser, foram removidas: `lookup()` segue no código
  para entradas sem link). `https://` é tentado como `http://`; se o servidor redireciona de volta para https, erro 4xx, ou Content-Type
  AAC/OGG/OPUS/playlist/HTML, a rádio vira `dead` (`Station.dead`, `radio_dead_count()`) e some das listas. Só marca `dead` em falha
  definitiva (`last_fatal`), nunca por DNS/timeout. `radio_contains()` = busca sem acento/maiúscula. Redirecionamento com caminho relativo agora funciona.
- `app.c`: gêneros calculados das próprias rádios (`radio_collect_genres`), chips de gênero (`draw_radio_chips`), pesquisa com teclado na
  tela (`draw_radio_kb`/`update_radio_kb`; Start abre, A insere, Y apaga, B/Start fecham), `radio_step` anda só pelas rádios filtradas na tela
  de rádios. MODO RÁDIO (`draw_radio_receiver`, `a.radio_mode`): Y liga/desliga só dentro de S_RADIO; Esq/Dir sintonizar com atraso de
  24 quadros antes de conectar (`radio_tune`), Cima/Baixo volume, LB/RB gênero, A ouvir/pausar, B/Y voltam ao normal. O LB/RB global
  não troca de rádio enquanto o modo rádio ou o teclado estão abertos. Helpers novos: `disc`, `line`, `knob`.
- Removida a constante sem uso `COLOR_PANEL` (com -O2 -Werror o gcc reclamava).
- Conferido no PC: `radio.c` e `app.c` compilam com `-O2 -g -Wall -Wextra -Werror` e headers reais do xsdk; teste de `radio_contains` e do
  catálogo; prévias `previa_radio_*.png` são SIMULAÇÕES em Python (fonte real é a bitmap do SDK). Telas usam 470 a 740 comandos de desenho
  (limite do ui.c: 1024). NADA foi compilado nem rodado no Xbox.
- Riscos para o teste: (1) não sei se `live.hunter.fm` e `server21.srvsh.com.br:8590` respondem em http:// puro; se não, as 16 somem
  uma a uma ao tentar tocar (ver `xplayer.log`: "rádio '...' escondida (...)"). Se sumirem todas, o motivo é o https; aí precisa de TLS
  (não existe no SDK) ou de links http de outro provedor em `radios.txt`. (2) as rádios precisam mandar MP3 (o `?ag=mp3` da Hunter indica que sim).
  (3) o botão de sintonia/volume é só visual: gira junto com a agulha e com o volume.
- FALTA: salvar gênero/pesquisa/modo; favoritar rádios; testar tudo na TV.

## Etapa 15 (28/11/2026, sem teste no console) — Xplayer Games + Zumbi Beat
- Menu "Xplayer Games" (S_GAMES): jogo de ritmo e Zumbi Beat (`fight.c/.h`, S_FIGHT). Sprites: `tools/sprites.py` gera `sprites.h`.
- Controles: LB/RB soco esquerda/direita, A chute, Y super (barra cheia) e QTE, Start pausa, Back sai.
- `game_tempo()` (game.c) dá batida e fase. Conferido só com gcc -fsyntax-only (fight.c, game.c, app.c).
- Testar: log "PASS: sprites do Zumbi Beat", sincronia, dificul
