# Futebol 2.0 — 0.0.1 Foundation

Primeiro incremento do jogo de futebol em C++23, sem engine e com simulação própria. O marcador de teste não é o controlador final e o campo 2D não é o renderizador final.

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
No Windows, use um terminal Developer PowerShell do Visual Studio com ferramentas C++. A configuração baixa SDL3 3.2.10 se não houver pacote SDL3 instalado. Requer internet na primeira configuração e SDKs de plataforma. O executável usa SDL_Renderer 2D provisório, não SDL_GPU. Execute a partir do diretório de build, para carregar `config/foundation.cfg`.

```sh
cmake --preset desktop
cmake --build --preset desktop
ctest --preset desktop
cd build/desktop
./futebol_desktop
```

No Windows use `./futebol_desktop.exe`. O aplicativo utiliza janela, logs SDL, teclado, gamepad e inicializa áudio (sem sons ainda). A janela, o áudio e o gamepad físico não foram testados neste ambiente, que não dispõe de SDL3.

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

## Organização
- `src/core/`: simulação independente de plataforma e configurações.
- `src/platform/`: adaptadores desktop, headless e ABI WebAssembly.
- `tests/`: testes do núcleo sem bibliotecas adicionais.
- `web/`: interface de validação, Canvas 2D, entrada e telemetria.
- `tools/`: build WebAssembly e teste navegador.
- `config/`: parâmetros padrão desktop.
- `docs/`: decisões e resultados da versão.

## Limites
Sem renderização 3D, bola, colisões físicas, IA, animações, carregador de assets ou áudio de jogo. O núcleo usa atualização a 120 Hz, interpolação, pausa, limite de 8 passos por frame, máximo de 250 ms por frame e descarte explícito de atraso. O input contínuo é amostrado por frame; ações discretas com buffering serão introduzidas junto ao gameplay. A simulação não promete determinismo bit a bit entre arquiteturas. O laboratório web testa a lógica e não o desempenho do renderer desktop.
