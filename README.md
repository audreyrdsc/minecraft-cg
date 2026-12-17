**Universidade Federal do Amapá (UNIFAP)**<br>
**Professor:** Dr. Júlio Cezar Costa Furtado<br>
**Aluno:** Audrey Regison dos Santos Cardoso<br>
**Matrícula:** 2024000888<br>
**Disciplina:** CC0127 - COMPUTAÇÃO GRÁFICA (2026.2)

# minecraft-cg

![Demonstração da branch main: cenário, terreno procedural, construção e combate](midia/demo-mundo-procedural.webp)

*A animação não demonstra todas as funcionalidades atuais do projeto. Ela não tem áudio.*

Um cenário no estilo Minecraft feito em C com OpenGL no pipeline fixo, como material da disciplina de Computação Gráfica.

O núcleo executável continua em [`mine.c`](mine.c), comentado para ser lido do começo ao fim, e os tipos compartilhados começaram a ser extraídos para [`include/game_types.h`](include/game_types.h). Essa migração incremental preserva o ponto de entrada enquanto prepara a separação dos sistemas em módulos.

## Atendimento aos requisitos do professor

A comparação toma a branch `main` como versão da aula. As miniaturas são texturas, ícones ou capturas do jogo em cenas de teste. Algumas foram recortadas ou aproximadas para melhorar a visualização; a imagem do ciclo do dia reúne capturas diurna e noturna.

| Requisito | Miniatura | Implementação e funções principais |
|---|---|---|
| Seis blocos, incluindo um transparente | <img src="midia/requisitos/atlas.png" width="120" alt="Atlas de texturas do jogo"> | Minérios de carvão e ferro, cristal, tronco e folhas de cerejeira e vidro azul possuem células próprias no atlas mostrado. Vidro azul usa mistura alfa. `carregaAtlas`, `celulaDaFace`, `passadaDoBloco`, `desenhaTransparentes`. |
| Luz pontual | <img src="midia/requisitos/luz-pontual.png" width="180" alt="Tocha e cristal iluminam o terreno em uma cena de teste"> | Tochas e cristais iluminam por distância. `reconstroiLuzes`, `adicionaLuz`, `corDaFace`. |
| Dois inimigos novos | <img src="midia/requisitos/inimigos.png" width="180" alt="Esqueleto arqueiro e slime em uma cena de teste"> <img src="midia/requisitos/zumbi.png" width="90" alt="Zumbi em uma cena de teste"> | Slime salta; esqueleto usa arco e dispara flechas. O zumbi, mostrado à direita, é o inimigo já existente. `tentaSpawnarZumbi`, `atualizaEntidades`, `disparaFlecha`, `atualizaFlechas`, `desenhaEntidades`. |
| Bioma procedural | <img src="midia/requisitos/bioma-cerejeiras.png" width="180" alt="Cerejeira e terreno gerado no teste visual"> | Bosque de cerejeiras com árvores e blocos próprios; flores decorativas também aparecem sobre grama. `biomaProcedural`, `construirMundo`, `cerejeiraEm`. |
| Três plantas cruzadas | <img src="midia/requisitos/plantas.png" width="180" alt="Flores vermelhas, lilases e amarelas na cena de teste"> | Flores vermelha, lilás e amarela em dois planos, distribuídas por seed em coordenadas globais, inclusive chunks externos. São decorativas: não ocupam blocos nem alteram saves; aparecem sobre a grama original quando o espaço acima está livre. `tipoPlantaProcedural`, `desenhaPlantasChunk`. |
| Vida e morte | <img src="assets/ui/coracao_cheio.png" width="40" alt="Coração cheio"> <img src="assets/ui/coracao_meio.png" width="40" alt="Meio coração"> <img src="assets/ui/coracao_vazio.png" width="40" alt="Coração vazio"> | Dano por contato, flecha e queda; tela de morte com botões Renascer e Sair, também acessíveis por Tab e Enter. `atualiza`, `desenhaCoracoesVida`, `desenhaInterface`, `reapareceJogador`. |
| Duas ferramentas | <img src="assets/ui/picareta.png" width="40" alt="Picareta"> <img src="assets/ui/espada.png" width="40" alt="Espada"> | Picareta extrai minérios; espada aumenta dano; ambas aparecem na mão. `interageComBloco`, `atacaInimigo`, `desenhaFerramentaNaMao`. |
| Objetivo e vitória | <img src="midia/requisitos/objetivos-hud.png" width="180" alt="Painel de objetivos com contadores de inimigos"> | Derrote três inimigos de cada tipo. A imagem mostra o painel de objetivos da HUD em uma cena de teste; Enter continua após a vitória. `atacaInimigo`, `objetivoConcluido`, `desenhaInterface`. |
| Novo shader | <img src="midia/requisitos/shader-ceu.png" width="180" alt="Céu procedural com nuvens produzido pelo shader"> | O céu procedural é novo em relação à aula; a água recebeu brilho e reflexão aproximada. `inicializaShaderCeu`, `inicializaShaderAgua`, `desenhaCeuShader`. |
| Partículas e sons | <img src="midia/requisitos/particulas.png" width="180" alt="Partículas de materiais e precipitação em teste gráfico"> | A imagem mostra partículas em teste gráfico; o som não é representado visualmente. Há partículas de quebra, chuva/neve e impacto de flecha; sons incluem passos, dano, vidro, água, zumbi, disparo e impacto. `emiteParticulasBloco`, `desenhaEfeitos`, funções `audio*`. |

## Funcionalidades adicionais

| Recurso | Miniatura | Síntese e funções principais |
|---|---|---|
| Mapa do mundo | <img src="midia/requisitos/mapa-teste.png" width="160" alt="Mapa regional em um teste visual"> | Mostra a superfície de uma região de 128 × 128 ao redor do jogador e marcadores; zoom e deslocamento com mouse. A miniatura vem de um teste visual. `abreMapa`, `geraSuperficieMapa`, `desenhaMapa`. |
| Rosa dos ventos (bússola) | <img src="midia/requisitos/rosa-ventos.png" width="90" alt="Rosa dos ventos da HUD com seta de direção"> | Indica a direção do deslocamento; quando Steve está parado, indica a direção do olhar. Norte corresponde a −Z e leste a +X, como no mapa. `direcaoRosa`, `desenhaRosaDosVentos`. |
| Animais e montaria | <img src="midia/requisitos/porco.png" width="90" alt="Porco em teste visual"> <img src="midia/requisitos/cachorro.png" width="90" alt="Cachorro em teste visual"> <img src="midia/requisitos/montaria.png" width="90" alt="Steve montado no cavalo em teste visual"> | Porco, cachorro e cavalo montável. `atualizaAnimais`, `desenhaAnimais`, `alternaMontaria`. |
| Inventário e crafting | <img src="midia/requisitos/crafting.png" width="180" alt="Tela de crafting com inventário"> | Pilhas, durabilidade e receitas. `adicionaAoInventario`, `atualizaReceita`, `desenhaCrafting`. |
| Fome e alimentação | <img src="assets/ui/fome_cheia.png" width="40" alt="Fome"> | Fome, saturação, maçãs e regeneração. `consomeAlimento`, `atualiza`, `desenhaIconesFome`. |
| Saves e geração | <img src="midia/requisitos/salvamento.png" width="180" alt="Aviso de jogo salvo com K em uma cena de teste"> | Salvamento, carregamento e seed configurável. `salvaJogo`, `carregaJogo`, `defineSementeMundo`, `alturaProcedural`. |
| Clima e ciclo dia e noite | <img src="midia/requisitos/clima-dia-noite.png" width="180" alt="Céu do jogo de dia e à noite, em capturas de teste"><br><img src="midia/requisitos/chuva-teste.png" width="90" alt="Chuva em cena de teste"><img src="midia/requisitos/neve-teste.png" width="90" alt="Neve em cena de teste"> | Chuva/neve e céu animado. As imagens de precipitação mostram cenas de teste. `alternaChuva`, `desenhaEfeitos`, `desenhaCeuShader`. |
| Estrela cadente | <img src="midia/requisitos/estrela-cadente.png" width="180" alt="Estrela cadente com rastro claro no céu noturno"> | O shader do céu anima um meteoro com rastro claro, em ciclos de 19 segundos de animação; sua visibilidade depende da noite e da direção do olhar. `inicializaShaderCeu`, `desenhaCeuShader`. |
| Cometa | <img src="midia/requisitos/cometa.png" width="180" alt="Cometa dourado no céu noturno"> | O shader anima um cometa dourado com cauda, em ciclos de 30 segundos de animação; sua visibilidade depende da noite e da direção do olhar. `inicializaShaderCeu`, `desenhaCeuShader`. |

O jogo inicia com oito unidades de vidro azul; selecione-o pela roda da hotbar.

A iluminação e o céu atuais substituem as demonstrações antigas; os atalhos `I`, `O` e `X` da `main` não estão disponíveis nesta versão.

A versão de save com chunks é 12: inclui a região original, os chunks externos alterados, a seed, a versão do gerador e um checksum não criptográfico de integridade de todo o arquivo. Ele detecta muitas corrupções acidentais, mas não autentica o conteúdo. Saves v5 a v11 continuam aceitos; ao carregar versões anteriores para uma sessão com chunks, o jogo preserva um backup antes de migrar. F6 ou K grava um retrato do mundo e F7 ou L o restaura, mesmo após alterações posteriores.

O relevo procedural de novos mundos usa quatro oitavas de ruído de valor, com suavização e interpolação bilinear. O rio, lagos e planícies especiais continuam seguindo regras próprias, que podem criar transições abruptas. A região histórica tem 128 × 128 colunas; fora dela, chunks são gerados sob demanda dentro dos limites descritos abaixo.

## Estado atual do projeto

O código-fonte abaixo deve ser recompilado em `mine.exe` após alterações. O jogo inicia às 6h, no
nascer do sol (`tempoMundo = 0.25`), chega ao meio-dia às 12h, tem pôr do sol
às 18h e meia-noite às 0h. O spawn de inimigos e a música noturna ocorrem no
intervalo das 18h às 6h.

- O céu usa shader GLSL 1.20 em um domo 3D centrado na câmera, com transição
  suave de cores, brilho de horizonte, sol e lua com halo, estrelas com
  cintilação, nuvens procedurais em múltiplas formações pseudoaleatórias e uma
  passagem eventual de cometa à noite. As nuvens têm escalas e velocidades
  diferentes, e os astros desaparecem suavemente antes de cruzar o horizonte.
  Os elementos acompanham a orientação vertical do olhar e não ficam presos à
  tela. Nuvens e estrelas usam tempo contínuo, e estrelas cadentes e cometas
  têm trajetórias e intervalos distintos durante a noite.
- As nuvens estáticas de blocos foram desativadas para não duplicar a camada
  procedural do céu.
- A água usa shader GLSL 1.20 com ondulação leve, transparência, reflexos e
  brilho animado.
- A região histórica tem 128 × 128 colunas, com
  árvores de maçã, cerejeiras, planícies, lagos, rio sinuoso e vegetação baixa.
  As maçãs decorativas das copas usam o desenho pixelado do ícone com
  espessura 3D; a coleta continua acontecendo ao quebrar folhas.
  No mundo novo, procure o bosque próximo de (26, 7), o rio ao redor de
  z=28–32 e a planície aproximadamente em x=20–55, z=37–55 (coordenadas x, z).
- Porco e cavalo caminham pelo cenário; o cachorro segue Steve. Perto do
  cavalo, `M` monta ou desmonta, e os controles de movimento e salto conduzem
  a montaria; `Espaço` permite saltar sobre blocos de um bloco de altura.
  Ao desmontar, Steve procura um apoio livre ao lado; se não houver espaço,
  ele sai sobre a montaria e fica sujeito à gravidade.
  A entrada na água a cavalo também reproduz o som de respingo. Em mundos
  novos o cavalo surge em (91.76, 4.01, 6.70), se o
  ponto estiver livre e apoiado; em outras seeds busca um local seguro próximo.
  O nome Steve aparece acima do personagem em terceira pessoa.
- A HUD possui corações, fome e saturação em ícones pixelados, barra de itens,
  vida sobre inimigos e feedback de combate.
- Um mapa regional de 128 × 128 colunas aparece sobre um pergaminho, com terreno e
  construções atuais, posições de Steve e dos animais, legenda e rosa dos
  ventos. A superfície é projetada a partir das faces superiores e texturas
  reais dos blocos, incluindo transparências; a resolução normal é de
  2048 × 2048 pixels (16 pixels por bloco), com alternativa em resolução
  menor caso não haja suporte ou memória. Com chunks externos ativos, a região é centrada
  no jogador ao abrir o mapa; ao reabri-lo, a imagem é refeita se a origem ou o mundo mudou.
  Cavernas e interiores cobertos não são exibidos nessa vista da superfície.
  Pressione `Tab` para liberar o cursor e clique no ícone junto à
  hotbar; `Tab`, `Esc` ou o botão `X` fecha o mapa. Use a roda do mouse sobre
  o mapa para zoom e arraste com o botão esquerdo para percorrê-lo. A
  simulação fica pausada enquanto ele está aberto. O norte corresponde a `-Z`
  e o leste a `+X`.
- Os sons ficam em `assets/audio/` no formato WAV: dano do jogador, comer,
  passos, quebra/coleta de blocos, vidro, água, ataque e morte de zumbi,
  spawn de zumbi, disparo e música noturna em repetição. O cachorro late duas
  vezes quando cada inimigo entra a até cinco blocos de Steve; novos alertas
  aguardam o anterior terminar. Ao se aproximar a dois blocos do porco, Steve
  ouve o som dele uma vez por aproximação. Ao se aproximar a um bloco do
  cavalo sem estar montado, Steve ouve outro som uma vez por aproximação.
  Montar/desmontar toca outro som; montado e em movimento, o galope reproduz
  os quatro sons em sequência. O
  som de fogo se repete enquanto houver pelo menos um zumbi queimando.
- Em `assets/audio/main/`, passos, quebra e colocação usam três variantes para
  grama/terra, pedra/minérios, madeira, areia, neve e vidro; salto e coleta
  também têm três variantes. A aterrissagem usa o material sob o jogador.
  A água ambiente é posicional: procura-se a água próxima a cada 250 ms e o
  som para durante a pausa. O respingo ao entrar na água continua separado.
- A música diurna e a música noturna original são transmitidas em canais
  independentes, com transição gradual ao anoitecer e nos 60 segundos reais
  anteriores às 6h. A miniaudio mistura até quatro vozes por variante; se
  todas estiverem ocupadas, a próxima voz é reiniciada. A falta de dispositivo
  ou arquivo é informada no console e não impede o jogo de continuar.

A câmera em terceira pessoa se aproxima automaticamente do personagem ao
encontrar blocos e retorna suavemente à distância normal quando o caminho
fica livre. Em espaços muito apertados, a visão usa a direção do olhar para
evitar que a câmera fique dentro do personagem.

### Compilação atual no Windows

No PowerShell, a partir da pasta do projeto, o executável principal é sempre
gerado em `./mine.exe`:

```powershell
$files=@('mine.c','src/inventory.c','src/crafting.c','src/entities.c','src/world.c','src/world_chunks.c','src/chunks.c','src/chunk_cache.c','src/chunk_file.c','src/worldgen.c','src/save.c','src/effects.c','src/audio.c','src/player.c')
& 'C:\msys64\mingw64\bin\gcc.exe' $files -o mine.exe -lglew32 -lfreeglut -lopengl32 -lglu32 -lwinmm
```

O `-lwinmm` é usado pelo backend de áudio no Windows. O jogo deve ser executado a partir da pasta do projeto para encontrar o atlas; no Windows, o áudio é procurado junto ao executável e, alternativamente, no diretório atual. Em Linux e macOS, os recursos são procurados no diretório atual.

### Organização atual

- `mine.c`: ponto de entrada e implementação legada dos sistemas do protótipo.
- `include/game_types.h`: contratos de dados para inventário, drops, raycast e iluminação.
- `include/config.h`: dimensões compartilhadas do mundo e dos chunks.
- `include/inventory.h` e `src/inventory.c`: API e operações de pilhas, hotbar e inventário.
- `include/crafting.h` e `src/crafting.c`: receitas, grade de crafting e consumo de ingredientes.
- `include/entities.h` e `src/entities.c`: drops físicos, coleta, zumbis e slimes com comportamento e desenho distintos.
- `src/entities.c` também contém o primeiro zumbi e a API de combate básico.
- `include/world.h` e `src/world.c`: matriz 3D do mundo e operações seguras de leitura/escrita.
- `include/chunks.h` e `src/chunks.c`: divisão lógica em chunks de 16 × 16, marcação de regiões alteradas, carregamento por distância do jogador, cache invalidável de faces visíveis e listas de exibição reconstruídas sob demanda.
- `include/worldgen.h` e `src/worldgen.c`: seed e geração procedural determinística da extensão do terreno.
- `include/save.h` e `src/save.c`: salvamento/carregamento binário do mundo, jogador, clima e entidades.
- `include/effects.h` e `src/effects.c`: chuva/neve alternável por bioma e partículas de quebra de blocos.
- `include/audio.h` e `src/audio.c`: feedback sonoro portátil para quebra, coleta, dano e alimentação.
- `include/blocks.h`: catálogo centralizado de blocos, itens, ferramentas e passadas de renderização.
- `include/player.h`: contrato público de estado, colisão, movimentação e reaparecimento do jogador.
- `src/player.c`: estado, colisão AABB, movimento e reaparecimento do jogador.
- `CMakeLists.txt` e `Makefile`: construção reproduzível nas plataformas suportadas.

O arquivo principal é organizado em seções, nesta ordem:

| Seção | Conteúdo |
|---|---|
| Constantes | Tipos de bloco, tamanho do mundo, medidas do personagem e da câmera |
| Declarações antecipadas | Funções e variáveis usadas antes de serem definidas; servem de índice |
| TEXTURAS E TRANSPARÊNCIA | Tudo o que a aula de texturas trouxe, num bloco só: atlas, célula de cada face, faces ocultas, casinha de vidro e três passadas |
| MUNDO | Mapa, matriz do mundo, construção e desenho dos blocos |
| COLISÃO | Posição do personagem e colisão com o mundo |
| CÂMERA | Projeção, direção do olhar, primeira e terceira pessoa, desenho do personagem |
| ENTRADA | Teclado, mouse, roda e atualização do movimento |
| INTERFACE | Menu principal, pausa, instruções, mira, barra de itens e informações em tela |
| QUADRO E PROGRAMA PRINCIPAL | Desenho do quadro, FPS e `main` |

As funções centrais têm um comentário antes delas explicando o que fazem e por quê.

## O que tem no cenário

- Uma região histórica de 128 × 128 colunas e terreno procedural externo em chunks; a área original de 16 × 16 foi preservada.
- Uma montanha irregular com neve no topo.
- Um gramado com um laguinho.
- Uma praia e o mar.
- Uma árvore no formato do Minecraft, com as folhas vazadas.
- Árvores com maçãs, bosques de cerejeiras rosas e vegetação em planos cruzados.
- Um porco, um cachorro que segue o jogador e um cavalo montável com `M`.
- Uma casinha de vidro ao lado de onde o personagem começa.
- Nuvens procedurais animadas pelo shader do céu, com posições pseudoaleatórias,
  ruído em múltiplas escalas e deslocamento lento.
- Um personagem no estilo do Minecraft, com braços e pernas que balançam ao andar.
- Gravidade, salto e colisão vertical com o terreno e o teto.
- Quebra de blocos com o botão esquerdo e colocação do item selecionado com o botão direito.
- Com um bloco sólido selecionado, olhe para baixo e clique com o botão direito
  para colocá-lo sob os pés e subir, desde que haja apoio e espaço acima.
- Drops físicos simples que caem no mundo e são coletados pelo jogador.
- Inventário interno de 36 slots, com abertura pela tecla `E`.
- Movimentação de pilhas no inventário por clique esquerdo e unitária por clique direito.
- Tela de crafting 2 × 2 com receitas de vidro, tochas e picareta (2 areias = 1 vidro; 1 tronco + 1 folha = 4 tochas; 2 pedras + 1 tronco = 1 picareta).
- Para fabricar a picareta: abra `E`, entre em `C`, clique duas vezes em uma pilha de pedra e uma vez em um tronco; clique no resultado da picareta e selecione-a pela roda do mouse.
- Barra de vida e dano de queda acima de três blocos, com tela de morte e botões de renascimento e saída.
- Sistema de fome e saturação: o consumo aumenta ao andar/correr, a saturação é consumida primeiro, a fome causa dano quando chega a zero, pode ser recuperada com maçãs e permite regeneração gradual com fome alta.
- A corrida é bloqueada quando a fome está em nível crítico.
- Maçãs na hotbar: selecione o item e pressione `F` para comer.
- Folhas quebradas podem soltar maçãs, criando uma fonte renovável de alimento.
- Inimigos hostis: zumbi, slime saltador e esqueleto arqueiro, com spawn noturno, desaparecimento
  ao amanhecer, animação simples, dano por proximidade, invulnerabilidade curta,
  barra de vida e drops. Os braços dos zumbis ficam à frente do corpo e balançam
  alternadamente durante a caminhada. Zumbis naturais comuns pegam fogo durante
  cerca de dez segundos antes de desaparecer ao amanhecer, enquanto continuam perseguindo
  e atacando o jogador; o fogo usa shader com chamas animadas e ampliadas e não
  é aplicado aos slimes.
- Extensão procedural com biomas de planície, deserto, tundra, floresta e cerejeiras, cavernas simples e minérios de carvão e ferro.
- Picareta e espada no inventário: minérios exigem picareta para serem extraídos; carvão e ferro viram drops coletáveis.
- Ferramentas possuem durabilidade de 100 usos, não se empilham e desaparecem quando quebram.
- Salvamento manual com `F6` ou `K` e carregamento com `F7` ou `L`, incluindo mundo, seed,
  posição, inventário, vida, fome, horário, chuva, zumbis, drops, animais e
  montaria. Saves v5 são expandidos e têm backup `.v5.bak`. Nos saves v6,
  todos os blocos existentes são preservados e o original fica em `.v6.bak`.
  A posição já salva do cavalo não é substituída. Salve com F6 ou K após carregar.
- A seed pode ser definida ao iniciar com `mine.exe --seed 12345` ou `mine.exe --seed=12345`, permitindo reproduzir o mesmo mundo.
- Chuva alternável com `T` e partículas visuais ao quebrar blocos.
- Cristais luminosos coletáveis em campos de tundra, uma mecânica visual original do projeto; depois de minerados, podem ser recolocados como iluminação.
- Ciclo contínuo de dia e noite com shader de céu, sol, lua, estrelas cintilantes,
  nuvens móveis, cometa eventual e horário no HUD.
- Iluminação direcional dinâmica calculada pela posição do sol.
- Tochas emissoras no cenário e colocáveis pelo jogador, com iluminação artificial por distância reconstruída após cada alteração.
- Um menu principal com os botões Jogar e Sair.
- Um menu de pausa (ESC) com os botões Continuar, Instruções e Sair.
- Uma mira fixa no centro, barra de 18 itens com miniaturas tridimensionais dos blocos, quantidades e item selecionado; o HUD exibe FPS, seed, bioma, horário e posição.
- A mira usa travessia DDA 3D, visitando apenas as células realmente atravessadas pelo raio.
- Um painel no canto superior esquerdo mostra FPS, seed, bioma, horário em horas e minutos, posição e saturação; os objetivos ficam em um painel separado à direita. Uma rosa dos ventos ao lado indica o deslocamento real; parado, indica a direção do olhar.
- Uma tela de instruções acessível pelo menu de pausa, com retorno por ESC, Enter ou Espaço.

Os blocos e membros dos personagens são construídos a partir de cubos. O terreno usa um atlas pixelado; a água e o vidro são semitransparentes, as folhas e a vegetação usam recorte de alfa e o céu usa shader. As texturas de cerejeira estão em células próprias do atlas.

## Conteúdos por aula

| Semana | Conteúdo | Onde aparece no código |
|---|---|---|
| 1 | Janela, laço principal, tempo de quadro, FPS em tela, ESC | `main`, `desenha`, `atualiza` |
| 2 | Primitivas (`GL_QUADS`) e cor por face | `desenhaBloco`, `corDaFace` |
| 3 | Cubo 3D, buffer de profundidade, descarte de faces, instâncias com `glPushMatrix`/`glPopMatrix` | `desenhaBloco`, `blocoEm` |
| 4 | Perspectiva, correção de proporção, câmera com `gluLookAt`, navegação pelo teclado | `aplicaProjecao`, `redimensiona`, `posicionaCamera` |
| 5 | Teclado por estado e tempo de quadro; mouse com yaw e pitch e captura do cursor; matriz do mundo e colisão por caixa alinhada aos eixos; primeira e terceira pessoa; zoom pela roda | `teclado`, `tecladoSolto`, `atualiza`, `mundo`, `posicaoLivre`, `moveJogador`, `direcaoDoOlhar`, `movimentoMouse`, `posicionaCamera`, `desenhaJogador`, `rodaMouse` |
| Texturas e transparência | Atlas lido de um PPM e enviado com `glTexImage2D`; células por face e `glTexCoord2f`; filtro `GL_NEAREST` (visual pixelado) e `GL_MODULATE`; alfa por cor-chave; recorte com `GL_ALPHA_TEST` nas folhas; mistura com `GL_BLEND` e `glDepthMask` no vidro e na água, em três passadas, com os semitransparentes ordenados; faces ocultas por vizinho opaco | `lerPPM`, `converteRGBA`, `carregaAtlas`, `celulaDaFace`, `coordenadasDaCelula`, `desenhaBloco`, `faceVisivel`, `facesVisiveis`, `desenhaOpacos`, `listaTransparentes`, `desenhaTransparentes`, `casinhaEm` |
| Interface e estados | Passada 2D com as duas matrizes salvas; projeção em pixels; menu principal, jogo, pausa e instruções; cursor visível nos menus e capturado no jogo; botões com hover e clique; mira, barra de 18 itens com miniaturas 3D, quantidades, seleção numérica/roda, FPS e posição | `iniciaInterface`, `terminaInterface`, `desenhaInterface`, `desenhaInstrucoes`, `movimentoInterface`, `cliqueMouse`, `estadoJogo`, `botaoSelecionado` |

## Dependências

- Compilador C (`gcc`)
- OpenGL, GLU, GLUT (freeglut) e GLEW

É preciso usar a **freeglut**, não outra GLUT: a roda do mouse usa `glutMouseWheelFunc`, que é extensão da freeglut.

**Ubuntu / Debian**
```bash
sudo apt install build-essential freeglut3-dev libglew-dev
```

**Arch / Manjaro**
```bash
sudo pacman -S gcc freeglut glew glu
```

**Windows**: use o MinGW com as bibliotecas freeglut e GLEW instaladas.

**macOS**: não precisa instalar nada; o código usa a GLUT e o OpenGL que já vêm no sistema (blocos `#ifdef __APPLE__`). Essa GLUT não tem a roda do mouse, então no Mac o zoom é só por `+`/`-`. O olhar pelo mouse também é tratado à parte: a GLUT da Apple trava o mouse por 0,25 s a cada reposicionamento do cursor, então no Mac o cursor é desacoplado do mouse e o deslocamento é lido direto do sistema (por isso o `-framework ApplicationServices`).

## Como compilar e rodar

O projeto também possui `CMakeLists.txt` e `Makefile` para reproduzir a
compilação da versão principal e das quatro demonstrações. A compilação
manual abaixo continua válida e é útil para conferir as bibliotecas da
plataforma.

Com CMake, a partir da pasta do projeto:

```bash
cmake -S . -B build
cmake --build build
```

Os executáveis das demonstrações ficam em `build/demonstracao/`.

**Linux**
```bash
gcc mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -o mine -lGLEW -lGL -lGLU -lglut -lm -lpthread -ldl
./mine
```

**Windows (MinGW)**
```bash
windres mine.rc -O coff -o mine.res.o
gcc mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c mine.res.o -o mine.exe -lglew32 -lfreeglut -lopengl32 -lglu32 -lwinmm
mine.exe
```

Teste independente de geração procedural e chunks:

```bash
make test-worldgen
```

Teste de pilhas, ferramentas, durabilidade e cristal:

```bash
make test-inventory
```

Para executar os alvos reunidos no Makefile (necessita das bibliotecas OpenGL de desenvolvimento; os testes de áudio usam motor sem dispositivo):

```bash
make test
```

Alternativamente, com CMake, CTest e as dependências gráficas instaladas:

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

O CTest reúne os testes automatizados; os testes de janela OpenGL e dispositivo de áudio são opcionais, e `animals-world` é específico do Windows. Os testes sem janela não substituem uma verificação visual e sonora no dispositivo.

**macOS**
```bash
clang mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -o mine -framework OpenGL -framework GLUT -framework ApplicationServices -lpthread -lm
./mine
```

Rode o jogo **de dentro da pasta do projeto**: ele lê o `atlas.ppm` da pasta atual e, se não achar o arquivo, avisa no terminal e fecha.

### Linux/macOS

Use as mesmas macros e substitua o comando de compilação pelas bibliotecas da
plataforma:

```sh
gcc mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -DDEMO_UI_MATRIX_ONLY=1 -o demonstracao/mine-matriz -lGLEW -lGL -lGLU -lglut -lm -lpthread -ldl
gcc mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -DDEMO_UI_FIXED_BAR=1 -o demonstracao/mine-barra -lGLEW -lGL -lGLU -lglut -lm -lpthread -ldl
gcc mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -DDEMO_UI_RAW_MOUSE_Y=1 -o demonstracao/mine-mouse -lGLEW -lGL -lGLU -lglut -lm -lpthread -ldl
gcc mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -DDEMO_UI_PAUSE_CLOCK=1 -o demonstracao/mine-pausa -lGLEW -lGL -lGLU -lglut -lm -lpthread -ldl
```

Depois, execute o binário correspondente em `demonstracao/`. Para mostrar a
versão correta, compile sem nenhuma das quatro macros.

## Atlas de texturas

As faces usam `atlas.ppm` de 128 × 128 pixels, com células de 16 × 16 em oito colunas. Blocos novos e flores usam células próprias; o recorte de alfa usa magenta como cor-chave.

Para mudar uma textura, edite a imagem num editor qualquer (por exemplo, salvando como PNG) e converta de volta para PPM binário com o ImageMagick:

```bash
magick atlas.png atlas.ppm
```

O leitor do jogo não aceita linhas de comentário (`#`) no cabeçalho do PPM. Alguns editores, como o GIMP, gravam uma; por isso a conversão final pelo ImageMagick.

| Célula | Aparência | Célula | Aparência |
|---|---|---|---|
| 0–3 | grama, terra e pedra | 8–11 | madeira, folhas e vidro |
| 16–18 | água, areia e neve | 32–33 | folhas e casca de cerejeira |
| 34–35 | minérios de carvão e ferro | 36–38 | cristal, vidro azul e tocha |
| 40–42 | flores vermelha, roxa e amarela | | |

O formato PPM (`P6`) não tem canal alfa. Na leitura, o jogo transforma o magenta (255, 0, 255) em transparente e dá opacidade parcial às células de vidro e vidro azul (0,4) e de água (0,6).

## Memória e desempenho

A matriz histórica e seu cache de faces usam cerca de 768 KiB combinados; chunks, listas de renderização e sessões externas acrescentam memória e armazenamento. O atlas RGBA atual ocupa cerca de 64 KiB sem mipmaps; o mapa detalhado usa 12 MiB RGB, além do buffer temporário durante a geração. A imagem do mapa é reutilizada enquanto o terreno e a origem da região não mudam. As músicas diurna e noturna são reproduzidas por streaming.

A renderização descarta chunks inteiramente fora do campo de visão e mantém listas de água e vidro por chunk, ainda filtradas por distância e ordenadas para a câmera. Alterações invalidam os chunks afetados e os vizinhos de borda; a atualização gradual da iluminação ambiente prioriza regiões próximas. O acesso aos chunks externos e a busca de água para o som ambiente reutilizam resultados. A busca de luzes é refeita ao alterar fontes luminosas, e o contador de FPS usa o tempo realmente decorrido.

Em uma partida instrumentada a 1366 × 697, após essas mudanças, foram registrados 39,54 FPS em média. No mesmo conjunto de testes, o tempo médio da interação caiu de 15,48 para 0,58 ms ao quebrar e de 12,95 para 0,32 ms ao colocar blocos. As cenas e a carga do computador não foram totalmente controladas; são resultados indicativos, não garantia de desempenho ou de 60 FPS. O código de medição usado nos testes é separado do executável normal.

Em uma verificação inicial de cinco segundos no menu, na mesma máquina com Intel UHD Graphics 620, o conjunto de trabalho foi aproximadamente 132,2 MiB antes e 89,5 MiB depois. É uma amostra pontual do processo, não uma medição de FPS, de VRAM ou de uso durante uma partida.

## Controles

| Entrada | Ação | Leitura |
|---|---|---|
| W / S | Andar para frente / para trás | estado |
| A / D | Andar para a esquerda / para a direita | estado |
| R (segurando) | Correr (dobra a velocidade) | estado |
| ← / → | Girar o olhar | estado |
| Espaço ou ↑ | Saltar | estado |
| F | Comer a maçã selecionada e recuperar fome | evento |
| G | Atacar o inimigo à frente | evento |
| M | Montar ou desmontar perto do cavalo | evento |
| F6 ou K | Salvar o mundo em `savegame.dat` no diretório de execução | evento |
| F7 ou L | Carregar `savegame.dat` do diretório de execução | evento |
| T | Alternar chuva | evento |
| N | Alternar entre dia e noite | evento |
| Mouse | Direção do olhar (já começa capturado) | evento de movimento |
| Clique esquerdo | Quebrar o bloco observado | evento |
| Clique direito | Colocar o bloco; olhando para baixo, construir sob os pés e subir | evento |
| E | Abrir ou fechar o inventário | evento |
| C (inventário) | Abrir a tela de crafting | evento |
| Roda | Selecionar o próximo/anterior item | evento |
| + / - | Aproximar / afastar (campo de visão) | evento |
| Tab | Liberar / capturar o cursor (clicar na janela também captura) | evento |
| Tab + clique no ícone de mapa | Abrir o mapa pausado; Tab, Esc ou X fecha | evento |
| Roda e arraste no mapa | Ampliar / reduzir e percorrer o mapa | evento |
| F5 ou V | Alternar primeira / terceira pessoa | evento |
| P | Alternar perspectiva / ortográfica | evento |
| ESC | Abrir / fechar a pausa ou voltar das instruções | evento |
| 1 a 9 | Selecionar espaço da barra de itens | evento |
| 0 | Selecionar a décima posição da barra (maçã) | evento |
| Q (em um menu) | Sair | evento |

Durante uma partida, F6 ou K grava `savegame.dat` no diretório de execução e F7 ou L
carrega esse arquivo do mesmo diretório; não há seletor de arquivos. Por
exemplo, execute `./mine.exe` no terminal aberto na pasta do projeto para usar
os saves dessa pasta. Se o teclado não enviar F6 ao jogo, tente Fn+F6 ou use K.
Os avisos permanecem por cinco segundos. Fora da partida,
o jogo orienta a retornar ao jogo. Se um arquivo `savegame.dat.tmp` ou
`savegame.dat.bak` anterior impedir a gravação, ele é preservado e o aviso
identifica o conflito; verifique-o antes de qualquer intervenção.

A coluna "Leitura" diz como cada entrada é tratada: ações contínuas, que duram enquanto a tecla está pressionada, são lidas **por estado** a cada quadro; ações discretas, que acontecem uma vez por toque, são tratadas **por evento**.

O jogo começa no menu principal, com o cursor livre. Ao clicar em Jogar, o personagem aparece no gramado, olhando para a montanha, com a câmera em terceira pessoa e o cursor capturado. Há gravidade e o personagem salta com Espaço ou ↑. Durante o jogo, o mouse controla o olhar; Tab libera o cursor, e Tab ou um clique na janela o capturam de novo. ESC abre a pausa, que congela a atualização do jogo; nela, **INSTRUÇÕES** mostra todos os comandos e **CONTINUAR** retoma a partida.

## Como o cenário é montado

Os eixos do mundo são:

- **x**: cresce para a direita; a região histórica vai de 0 a 127
- **y**: altura, a partir de 0, crescendo para cima
- **z**: cresce para a frente; a região histórica vai de 0 a 127

### O mapa

Os primeiros 16 × 16 blocos horizontais usam a matriz didática `mapa`, vista de cima; o restante do terreno é gerado proceduralmente. Nessa matriz, cada linha é um valor de `z`, cada número na linha é um valor de `x`, e o número em si é a **altura** daquela coluna de blocos:

| Valor | Significado |
|---|---|
| 0 | Mar (areia no fundo, água por cima) |
| 1 | Praia |
| 2 ou mais | Terra firme com grama no topo |
| 6 ou mais | Topo coberto de neve (`NIVEL_NEVE`) |

O acesso é `mapa[z][x]`, com a linha antes da coluna. Assim a tabela aparece no código do mesmo jeito que o mundo visto de cima.

### Do mapa aos blocos

1. `construirMundo` percorre as 128 × 128 colunas da região histórica e chama `colunaEm(x, z)` para cada uma; fora dos primeiros 16 × 16, a altura é procedural.
2. `colunaEm` lê a altura `h` no mapa e empilha blocos de `y = 0` até o topo. Para cada andar, uma sequência de `if` escolhe o tipo comparando `y` com `h`:
   - acima do chão e até o nível da água: **água**
   - coluna baixa: **areia**
   - topo de coluna alta: **neve**
   - topo: **grama**
   - dois andares abaixo do topo: **terra**
   - o resto: **pedra**
3. Na região histórica, cada bloco é gravado com `colocaBloco(tipo, x, y, z)` na matriz `mundo`; fora dela, o backend usa chunks.
4. As árvores, cerejeiras e casas são montadas com `colocaBloco`; as nuvens são geradas pelo shader do céu.
5. A renderização usa listas de exibição para chunks visíveis da região histórica e da extensão; as faces ocultas são eliminadas.

### Desenho em três passadas

A mistura do vidro e da água usa a cor que já está na tela, então a ordem de desenho importa:

1. **Opacos** (terra, pedra, grama, tronco, areia e neve), em `desenhaOpacos`.
2. **Recorte**: folhas e vegetação, com o teste de alfa ligado; os vazados são descartados. Depois vêm os personagens e animais.
3. **Semitransparentes**: vidro e água, em `desenhaTransparentes`, ordenados do mais distante ao mais próximo da câmera, com a mistura ligada e a escrita de profundidade desligada.

### A matriz do mundo

`mundo[x][y][z]` guarda o tipo de cada bloco (ou `VAZIO`) numa grade de 128 × 16 × 128. Os primeiros 16 × 16 quadrados usam a matriz didática original; a extensão usa a seed `sementeMundo` e uma função procedural determinística. **Atenção à ordem**: o `mapa` é `[z][x]`, para parecer o mundo visto de cima, mas o `mundo` segue a ordem dos eixos, `[x][y][z]`. Todo acesso passa por `colocaBloco` e `blocoNoMundo`, que também testam os limites.

A matriz é o que permite a colisão: a célula que contém um ponto `(px, py, pz)` é `(floor(px), floor(py), floor(pz))`, então saber se o personagem bate num bloco é consultar as poucas células que a caixa dele ocupa (`posicaoLivre`). A extensão usa o backend de chunks; falhas de leitura são tratadas como barreira sólida. A água não é sólida.

## Experimente

- **Mudar o terreno**: edite os números da matriz `mapa`. Um `0` no meio do gramado vira um lago; um `9` vira uma torre.
- **Mais ou menos neve**: altere `NIVEL_NEVE`.
- **Outra árvore**: acrescente `arvoreEm(x, z);` em `construirMundo`, num quadrado de grama.
- **Nuvens**: ajuste os parâmetros procedurais no shader do céu em `inicializaShaderCeu`.
- **Um tipo de bloco novo**: escolha um identificador ainda livre em `include/blocks.h`, desenhe a célula no `atlas.ppm` e atualize os tratamentos de textura, renderização, mundo e persistência pertinentes. Valores existentes não devem ser reutilizados; por exemplo, 20 já identifica minério de carvão.
- **Quebrar um bloco**: `colocaBloco(VAZIO, x, y, z)` depois de `construirMundo`; o desenho e a colisão passam a ver o buraco.


## Demonstrações dos erros da Semana 10

As quatro demonstrações são modos temporários de compilação. Sem nenhuma macro, o código permanece na versão correta. Execute os comandos a partir da pasta do projeto, onde está o `atlas.ppm`.

### Windows MinGW

```powershell
# 1. Guardar somente GL_PROJECTION: a mira acompanha a câmera
gcc mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -DDEMO_UI_MATRIX_ONLY=1 -o demonstracao\mine-matriz.exe -lglew32 -lfreeglut -lopengl32 -lglu32 -lwinmm
.\demonstracao\mine-matriz.exe

# 2. Barra em posição fixa: ela sai do centro ao redimensionar
gcc mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -DDEMO_UI_FIXED_BAR=1 -o demonstracao\mine-barra.exe -lglew32 -lfreeglut -lopengl32 -lglu32 -lwinmm
.\demonstracao\mine-barra.exe

# 3. Mouse sem converter a altura: clique e hover ficam espelhados
gcc mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -DDEMO_UI_RAW_MOUSE_Y=1 -o demonstracao\mine-mouse.exe -lglew32 -lfreeglut -lopengl32 -lglu32 -lwinmm
.\demonstracao\mine-mouse.exe

# 4. Pausa sem reiniciar o tempo: o personagem avança de uma vez ao voltar
gcc mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -DDEMO_UI_PAUSE_CLOCK=1 -o demonstracao\mine-pausa.exe -lglew32 -lfreeglut -lopengl32 -lglu32 -lwinmm
.\demonstracao\mine-pausa.exe
```

**Para a primeira demonstração**, clique em **JOGAR**, alterne para primeira pessoa com `V` ou `F5` e gire a câmera. A mira deverá sair do centro.

**Para a segunda**, clique em **JOGAR** e redimensione a janela para uma largura maior e depois menor. A barra permanecerá na posição inicial.

**Para a terceira**, permaneça no menu, mova o cursor sobre **JOGAR** e tente clicar. O destaque e o clique serão avaliados na posição verticalmente espelhada; clique nessa posição para revelar o erro.

**Para a quarta**, durante o jogo mantenha `W` pressionado, pressione `ESC`,
aguarde alguns segundos e pressione `ESC` novamente sem soltar `W`. O personagem avançará de uma só vez porque o tempo da pausa foi usado como um único quadro. O relógio é reiniciado normalmente ao sair do menu principal; o defeito é demonstrado somente no retorno da pausa.


### Chunks e persistência

A área original de 128 × 128 continua no save; fora dela, o terreno é gerado por chunks de 16 × 16, com cache de 128 chunks e persistência das alterações no F6 ou K. F7 ou L cria uma sessão isolada a partir do retrato salvo. Os diretórios ocultos `.mcg-session-*` são arquivos de trabalho e podem acumular no diretório de execução; mantenha-os enquanto a sessão estiver aberta ou puderem conter dados recuperáveis. Na saída, o jogo tenta gravar a sessão e só remove diretórios de sessão vazios; não remove arquivos desconhecidos. O save é independente deles. A extensão é limitada a coordenadas horizontais de aproximadamente ±10 milhões de blocos, à altura de 16 blocos e a 16.384 chunks externos alterados por save; portanto, não é matematicamente infinita. Como posições e ruído usam ponto flutuante, a precisão espacial diminui com a distância e movimentos pequenos podem deixar de ser representáveis antes desse limite.


### Limitações conhecidas e recuperação

O cache externo usa acesso recente e descarrega chunks fora de um raio quadrado de seis chunks ao atravessar uma fronteira; alterações são gravadas antes da liberação. Entidades continuam em estruturas globais e não são persistidas individualmente por chunk. Na migração de saves v5 a v10, os geradores 3, 4 e 5 conservam a referência à versão anterior e geram as áreas novas com relevo suave. Uma faixa de 32 blocos interpola a altura com uma amostra imutável das bordas preservadas, armazenada no save v12. Construções e escavações antigas não são alteradas. Saves v11 mantêm sua versão anterior do gerador externo, pois o formato não registra quais chunks gerados sem alterações já foram visitados; para eles não há transição dedicada. A compatibilidade entre versões v5 a v12 deve ser avaliada no mesmo ambiente binário: o save principal e seu snapshot usam tipos e estruturas nativos de C, portanto não há garantia de portabilidade entre arquiteturas, compiladores ou endianidades. Os arquivos individuais de chunk usam cabeçalho explícito little-endian.

Diretórios `.mcg-session-*` podem conter alterações ainda não salvas ou dados recuperáveis após uma falha. O jogo não os apaga automaticamente; não os remova sem verificar se o save necessário foi gravado. Arquivos `.tmp` e `.bak` existentes também são preservados para recuperação, podendo impedir novas gravações. Mantenha cópias antes de tentar recuperação manual. F6 e F7 exibem o resultado na tela; falhas de acesso aos chunks permanecem visíveis até um carregamento bem-sucedido.

O mixer oferece até quatro vozes por efeito. Quando todas estão ocupadas, a próxima voz em rodízio é interrompida e reiniciada; efeitos diferentes têm conjuntos independentes.

Os testes opcionais com dispositivo de áudio e contexto OpenGL podem ser habilitados no CMake com `-DMCG_TEST_AUDIO_DEVICE=ON -DMCG_TEST_OPENGL=ON`. O teste de áudio verifica abertura do dispositivo e início das fontes, mas não substitui a escuta humana. Os testes de migração v5–v11 usam fixtures sintéticas no layout nativo e não substituem arquivos reais de cada versão.

No Windows, algumas versões do MinGW Make não resolvem caminhos de origem com caracteres acentuados. Se a geração do CMake funcionar mas a compilação relatar que não encontra arquivos existentes, use um gerador compatível com o caminho ou uma cópia de teste em um diretório sem acentos. Evite sobrescrever arquivos pessoais ao criar a cópia.
