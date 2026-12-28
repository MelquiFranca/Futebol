# Futebol 2.0 — 0.1.4 Campo de Várzea

[Estado atual, próxima etapa e instruções de retomada](docs/ROADMAP_FUTEBOL_11.md)

Campo 3D, geometria e câmera compartilhadas em C++23; renderização própria via OpenGL 3.3 no desktop e WebGL 2 no navegador. Sem engine. Partida 11 × 11 contra IA, física independente da bola, domínio, condução, passe, lançamento, chute, desarme e troca de jogador. Também inclui treino e laboratório.

## Validação imediata
Abra `dist/index.html` em um navegador com JavaScript e WebAssembly habilitados após o build web. O HTML contém o binário WASM integralmente, não requer internet nem servidor. Alguns visualizadores de arquivos móveis não executam JS; nesses casos utilize um site HTTPS (veja abaixo). Direcionais por toque, WASD/setas, Shift/sprint, P/pausa, R/reset. Gamepad padrão: analógico esquerdo e RT, sujeito ao suporte do navegador. O botão **Executar testes C++** cria uma segunda instância do mesmo módulo WASM, sem afetar o marcador atual. `Simular travamento` demonstra o limite de recuperação do loop.

## Compilação nativa sem dependências externas
Requisitos: compilador com suporte C++23, CMake >= 3.24, Ninja.

```sh
cmake --preset core
cmake --build --preset core
ctest --preset core
```

Executável headless: `build/core/futebol_headless` (Windows: `.exe`).

## Desktop SDL3
No Windows, use um terminal Developer PowerShell do Visual Studio com ferramentas C++. A configuração baixa SDL3 3.2.10 se não houver pacote SDL3 instalado. Requer internet na primeira configuração e SDKs de plataforma. O executável usa OpenGL 3.3 Core, com funções carregadas por SDL3; SDL_GPU permanece como evolução opcional. Teclas 1/2/3 mudam a câmera. O aplicativo carrega `config/foundation.cfg` junto ao executável. F10/Esc abre o menu.

```sh
cmake --preset desktop
cmake --build --preset desktop
ctest --preset desktop
cd build/desktop
./futebol_desktop
```

No Windows use `./futebol_desktop.exe`. O aplicativo utiliza janela, logs SDL, teclado, gamepad e reproduz efeitos sonoros sintetizados. A janela, o áudio e o gamepad físico não foram testados neste ambiente, que não dispõe de SDL3.

## Recompilar WebAssembly
Requisitos: Python 3, Clang com backend wasm32 e wasm-ld. Não é necessário Emscripten para este núcleo freestanding. Em versões futuras, se necessário, adotar SDK Emscripten para biblioteca padrão e integração SDL.

```sh
python tools/build_web.py
# opcional para testar navegador:
python -m pip install playwright
python -m playwright install chromium
python tools/test_browser.py
# servidor local opcional:
python -m http.server 8000 --directory dist
```

O build recria `dist/index.html` e `dist/core.wasm`. Não edite o HTML gerado; edite `web/index.template.html`. Para testar via HTTP, abra http://localhost:8000/ no computador; o celular precisa estar na mesma rede e acessar o IP LAN do computador, com firewall liberado. Gamepad API pode exigir contexto seguro; prefira HTTPS.

## Site permanente para testes pelo celular
1. No repositório, em Settings > Pages > Build and deployment > Source, selecione GitHub Actions.
2. Em Actions, execute `Validate and publish lab` ou envie um commit para `main`.
3. Após aprovação dos builds, acesse a URL fornecida pelo GitHub Pages. O site pode ser público, mesmo se a origem for privada, conforme configuração/plano.

O workflow executa testes nativos, build WASM, testes Chromium e build Windows antes de publicar. Os futuros incrementos devem atualizar o laboratório e os testes junto com o núcleo C++.

## Playground 3D

No navegador, selecione câmera panorâmica, de acompanhamento ou superior, e ajuste o zoom. O campo de teste tem 40 × 24 m. O jogador azul selecionado é indicado por um anel amarelo. Geometria, iluminação direcional por face e matrizes de câmera são calculadas pelo C++ compartilhado; buffers e shaders são responsabilidade de cada adaptador. O campo é enviado à GPU uma vez, os atores são atualizados por frame. 

## Ball Physics — laboratório
- Web: escolha passe, chute alto, efeito, impacto na trave ou travessão, ou configure velocidade, elevação, direção e spin. Os parâmetros físicos são ajustáveis e a trajetória real é exibida por pontos.
- Desktop: J passe, K ou Espaço chute alto, L efeito, 4 trave, 5 travessão, B repor, T trajetória. Gamepad: botão leste. São lançamentos de diagnóstico, não chutes associados aos pés.
- Simulação de bola a 120 Hz no mesmo núcleo C++: gravidade, impulso, restituição, resistência ao rolamento, arrasto quadrático, Magnus, amortecimento angular e CCD com chão e cápsulas das traves.
- CTest inclui testes de física da bola; testes WebAssembly independentes acessíveis no laboratório. Veja docs/BALL_PHYSICS.md.
- O raio físico é 0,11 m; representação visual de 0,15 m para leitura em telas pequenas. O modelo ainda não simula orientação visual do giro, deformação ou rede.

## Player Controller — movimentação
- Controlador cinemático C++ a 120 Hz: aceleração, frenagem, agilidade, orientação limitada, sprint e resposta analógica.
- Colisões contínuas de círculos no plano X/Z com nove personagens estáticos e postes; deslizamento tangencial e limites do campo considerando o raio do jogador.
- Web: analógico virtual e direcionais por toque; parâmetros de movimento, três presets de agilidade, telemetria e volumes de colisão. F1 no desktop alterna a visualização de debug. Configuração desktop em config/foundation.cfg.
- Os controles permanecem orientados aos eixos do campo, independentemente da câmera.
- Ainda não há animação de passos, fadiga nem controle dos outros jogadores. O modo de treino integra o jogador à bola. Ver docs/PLAYER_CONTROLLER.md.

## Football Sandbox — treino jogável
- Abra o treino para dominar e conduzir a bola; anel verde indica posse. J/A (botão inferior) passe, K ou Espaço/B (botão leste) segure e solte para chutar, L/X (botão oeste) lançamento, B no teclado reinicia lance preservando contadores. F2 desktop alterna treino/laboratório; no navegador use os botões de modo. R reinicia a sessão.
- Controle por proximidade, altura, velocidade relativa e direção; condução com alvo à frente e correção de velocidade limitada. Sprint com bola usa menor velocidade e maior distância de condução. Assistência de passe seleciona companheiro estático dentro do cone de visão; não há troca de jogador nem recepção automática pelo companheiro.
- Chute carrega até 0,9 s em ticks C++; ação buffered por 0,2 s, recaptura bloqueada temporariamente. Bola continua física após o chute, com colisões em personagens estáticos, traves e chão.
- Gols e saídas são detectados quando a bola inteira cruza a linha; gols nos dois lados contam para o treino, sem times/placar oficial. Novo lance mantém contadores.
- Laboratório isolado preserva os cenários antigos, sem posse nem regras. Os controles físicos continuam ajustáveis. Veja docs/FOOTBALL_SANDBOX.md.

## Duel — confronto 1 × 1
- O aplicativo inicia no duelo azul contra vermelho. Ataque o gol direito; o adversário tenta marcar à esquerda. F2 percorre duelo, treino solo e laboratório no desktop; botões no navegador.
- Q/LT protege a bola; E/Y desarma. Desarme tem alcance, janela e recuperação; proteção depende de manter o corpo entre rival e bola. A IA usa a mesma movimentação cinemática e prevê posição da bola. Dificuldade ajusta frequência de decisão e alcance, não velocidade máxima.
- Placar separado no navegador; reinício de lance preserva estatísticas. Não há goleiros, companheiros ou recepção de passe no duelo.
- Testes nativos e WASM para perseguição, proteção, desarmes, interceptação, pausa, gols e compatibilidade com treino anterior. Consulte docs/DUEL.md.

## Team Play — equipes 5 × 5
- Modo padrão: goleiro, defensor, dois alas e atacante por lado. IA posicional, perseguição do jogador mais próximo, apoio, cobertura, passe e chute contextual.
- Tab/LB: troca de jogador. Recepção azul seleciona automaticamente o recebedor por padrão (opção web). Q/LT protege, E/Y desarma. F3 alterna tática no desktop; seletor no web. F2 alterna equipe, duelo, treino e laboratório.
- Passe assistido considera direção, distância e espaço; companheiro tenta receber a bola em movimento. Goleiro acompanha lateralmente e pode dominar bolas baixas. Placar por equipe e estatísticas.
- Ainda é treino por lances: B reinicia mantendo placar. Não há relógio, faltas, impedimento, laterais/córner ou reinício automático. Consulte docs/TEAM_PLAY.md.

## Match — partida 5 × 5
- Modo padrão: dois tempos de 3 minutos (ajustável no navegador). Enter/B inicia ou continua após intervalo; R reinicia a sessão. F2 percorre partida, equipe, duelo, treino e laboratório.
- Relógio em ticks C++ a 120 Hz; pausa, reposições e intervalo não consomem tempo. Gol, lateral, escanteio e tiro de meta têm reposição automática. Último toque registrado em domínio, chute e colisão com personagem.
- Placar e estatísticas por equipe: posse controlada, chutes, passes completos e defesas. Resultado final no navegador. Sem prorrogação, faltas, impedimento ou troca de lado no intervalo. Lateral por chute (regra reduzida), sem animação.
- Consulte docs/MATCH.md.

## Polish — apresentação e ergonomia
- Corrida procedural por distância percorrida, movimento de braços e pernas, gesto de chute de 24 ticks, goleiros com cores próprias, sombras de contato e cabeça de baixa complexidade. Sem alterar volumes físicos.
- Câmera TV dinâmica com suavização de alvo jogador/bola; F4 no desktop. Web: qualidade econômica, automática ou alta, com adaptação da resolução em modo automático.
- HUD esportivo, modo jogo sem painéis de laboratório, tela cheia quando suportada, áudio sintetizado de chute, contato, apito e gol. No navegador o som precisa ser habilitado por interação; F5 alterna som no desktop.
- Corrigida a reposição lateral da versão 0.0.8: cobrador deslocado para posição livre e excluído das cápsulas por 18 ticks após reposição.
- Ver docs/POLISH.md. Métricas e testes devem ser verificados no CI; sem garantia de FPS em hardware real.

## Organização
- `src/core/`: simulação independente de plataforma e configurações.
- `src/platform/`: adaptadores desktop, headless e ABI WebAssembly.
- `tests/`: testes do núcleo sem bibliotecas adicionais.
- `web/`: interface de validação, WebGL 2, entrada e telemetria.
- `tools/`: build WebAssembly e teste navegador.
- `config/`: parâmetros padrão desktop.
- `docs/`: decisões e resultados da versão.

## Limites
Sem contato jogador-bola, colisão com rede ou outros jogadores, regras, IA, animações, carregador de assets ou áudio de jogo. O núcleo usa atualização a 120 Hz, interpolação, pausa, limite de 8 passos por frame, máximo de 250 ms por frame e descarte explícito de atraso. O input contínuo é amostrado por frame; ações discretas com buffering serão introduzidas junto ao gameplay. A simulação não promete determinismo bit a bit entre arquiteturas. O laboratório web testa a lógica e não o desempenho do renderer desktop.

### Correção de comandos simultâneos
Passe e lançamento funcionam por eventos de ponteiro independentes do analógico, com botões agrupados na área de controle. Novos testes de regressão exercitam movimento + passe/lançamento, inclusive com dois toques simultâneos no Chromium emulado.

## MVP 0.1.0
- [Jogar no navegador](https://melquifranca.github.io/Futebol/). Menu principal, configurações locais e modo de jogo limpo; Esc retorna ao menu sem encerrar a partida.
- [Distribuições](https://github.com/MelquiFranca/Futebol/releases): a publicação da versão depende dos testes e do deploy. Pacote Windows portátil (extraia antes de abrir `futebol_desktop.exe`) e HTML offline. Preferências desktop em SDL_GetPrefPath. Não há instalador, assinatura de código nem suporte garantido a todos os dispositivos.
- Build otimizado: `cmake --preset release`, `cmake --build --preset release`, `ctest --preset release`. OpenGL 3.3 e driver compatível necessários. Ver `docs/MVP.md`.

## Gameplay Evolution 0.1.1
- Direção de ação capturada no primeiro tick após o comando, independente do giro corporal. Com controle neutro, usa orientação. Buffer de 24 ticks retém a intenção; pausa cancela.
- Passe coletivo considera corredor livre, distância, espaço e velocidade do recebedor. Assistência zero mantém direção manual. Alvo de recepção expira em até 3 s; passe não fica associado indefinidamente.
- Primeiro toque amortece velocidade relativa; condução limita aceleração horizontal e mantém alvo dentro do campo. Não teleporta a bola. Comandos já enfileirados têm prioridade sobre desarme da IA no mesmo tick quando o jogador ainda é dono da bola.
- Veja `docs/GAMEPLAY_EVOLUTION.md`. Valores iniciais, precisam de playtest humano.

## Campo 01 — Várzea noturna (0.1.3)
- Ambiente 3D procedural: comunidade fictícia de inspiração brasileira, encosta em cinco níveis, construções nos quatro lados, 105 construções, torcida estática, muros, grades, postes, fiação, bandeira e quatro torres de refletores.
- Gramado com variação de cor contínua por vértice e iluminação noturna aproximada; dimensões e colisões do campo preservadas.
- Câmera panorâmica do cenário (botão Ver cenário no navegador ou F6 no desktop). Câmera de jogo original preservada.
- Uma malha ambiental estática, enviada à GPU uma vez, separada da malha dinâmica. Não há engine nem dependência de assets externos.
- CI gera capturas desktop/mobile no artefato campo-01-visual. Consulte docs/FAVELA_PITCH.md.

### Campo 01 — detalhamento 0.1.3
105 construções (65 ao fundo, 20 no lado da câmera, 12 atrás do gol oeste e 8 no lado leste), fachadas orientadas para o campo, estacionamento leste com seis vagas e quatro carros, morro inspirado no Corcovado com Cristo Redentor e prédio turquesa com mural geométrico de um jogador brasileiro. Cenário fictício, sem reconstrução geográfica. A câmera panorâmica foi reenquadrada para incluir os marcos; o CI registra a visão panorâmica e a de jogo. A malha ambiental continua estática, agora com teto de 240.000 vértices. Física e controles preservados.

## Campo 01 — materiais e texturas (0.1.4)
Mapas procedurais de grama, reboco, tijolos, concreto, telhado, asfalto, tinta, rocha, metal e vidro, com camada neutra. UVs métricas, texture array RGBA8, repetição e mipmaps trilineares em OpenGL 3.3 e WebGL 2. Nenhum asset externo. Desgaste na pequena área e no meio-campo; mural com desgaste de pigmento. Botão Texturas ligadas/desligadas (F7 no desktop) para comparar com as cores de vértice. CI gera capturas nas duas condições. Consulte docs/MATERIALS.md.

## Campo 01 — terra batida e partículas (0.1.5)
Piso padrão de terra batida; perfis de grama natural, sintética, areia e piso rígido. Partículas de contato em C++ a 120 Hz, renderizadas em billboards transparentes; F8 ou seletor Piso alterna superfície. Névoa de distância e tonalidade fria noturna no shader. Veja docs/SURFACES.md.

Refinamento: poeira compacta, gramado misto e cortes variados; areia e quadra rígida retiradas do seletor.

## 0.1.6 — iluminação noturna
Quatro refletores com iluminação por fragmento e sombras analíticas suaves de jogadores e bola, atualizadas a cada quadro. Veja docs/LIGHTING.md.

PC é a plataforma principal. Navegador é laboratório auxiliar. Desktop usa shadow maps 2048² por refletor; navegador em qualidade alta usa 1024².

HDR/Bloom: renderização intermediária RGBA16F, blur separável e tone mapping ACES aproximado no desktop e no modo alto WebGL compatível.

SSAO: oclusão de contato por profundidade com 16 amostras hemisféricas, integrada à composição HDR no desktop e navegador alto compatível.

PBR: BRDF Cook–Torrance/GGX no HDR, com rugosidade e metalicidade por material e fallback LDR.

Color grading: perfil Várzea noturna com split toning por luminância, saturação adaptativa, contraste suave e saída sRGB no pipeline HDR.
