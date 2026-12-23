# Fundação — decisões e validação

## Decisões provisórias
- C++23, CMake, Ninja; SDL3 opcional para desktop. Núcleo C++ puro, sem dependências externas.
- Simulação fixa de 120 Hz; renderização independente; snapshots anterior e atual para interpolação.
- Controles contínuos comuns (X/Z e sprint); normalização diagonal; deadzone radial nos adaptadores de gamepad.
- Campo de diagnóstico 40×24 m e marcador sem física final. Configuração de velocidade e multiplicador.
- WebAssembly compilado por Clang a partir dos mesmos arquivos C++; interface Canvas 2D, sem engine.
- Testes simples próprios neste incremento; Catch2, Dear ImGui, SDL_GPU e carregador de recursos serão avaliados na etapa apropriada. Evita dependências antes da necessidade.

## Evidência local
GNU C++ 14.2 / CMake 3.31: build headless e 18/18 verificações aprovadas. Clang 17 wasm32: build aprovado. Chromium/Playwright: 12/12 verificações do mesmo módulo WASM em desktop e perfil móvel, movimento por teclado/toque, pausa e layout sem overflow. Teste móvel é emulação Chromium, não Safari ou hardware físico. O navegador de teste bloqueia file:// por política; o smoke test injeta o conteúdo integral do HTML. Não testamos abertura do arquivo no dispositivo real. SDL3 não está instalada no ambiente; build desktop, áudio e gamepad real não validados. GitHub workflow preparado, não executado. Sem benchmark de desempenho real do futuro jogo 3D.

## Próximo incremento
0.0.2 Playground: SDL_GPU no desktop, geometria do campo, câmera 3D e renderização de primitivas. Definir camada de apresentação portátil para laboratório web (WebGL2 ou WebGPU conforme compatibilidade), mantendo o núcleo compartilhado. Adicionar testes de transformação e câmera, e publicar o laboratório em URL HTTPS.
