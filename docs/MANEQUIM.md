# Etapa 1 · Manequim paramétrico

O inspetor usa a malha C++ de `src/renderer/characters/mannequin.hpp`. O modelo nativo anterior continua disponível no laboratório e em partida durante a validação. A versão importada Cartoon R5.1 foi retirada. A integração deste novo perfil na partida pertence à etapa 5.

## Executar

Com Clang e wasm-ld instalados, execute `python3 tools/build_web.py`. Abra `dist/index.html` e escolha **Manequim · Etapa 1**. Para compilar só o inspetor, use `python3 tools/build_mannequin.py` e abra `dist/mannequin.html` em um navegador com WebGL 2. O HTML incorpora o WebAssembly e funciona offline.

Arraste o modelo para girar e use a roda para aproximar. Selecione uma animação e use a linha do tempo ou as setas para examinar o movimento. Malha, Rig e Pesos podem ser combinados. O mapa mostra a influência da articulação selecionada, do azul ao amarelo.

**Salvar perfil** baixa um arquivo JSON. **Abrir perfil** valida a versão e as nove medidas antes de aplicá-las. A versão 1 armazena altura em centímetros, seguida de percentuais de ombros, tórax, cintura, braços, coxas, panturrilhas, comprimento das pernas e alcance dos braços. O comprimento das pernas redistribui as proporções mantendo a altura total. Para alterar limites ou ordem, atualizar também o leitor de perfis.

## Estrutura

- O rig conserva 25 articulações. BindShape calcula posições de repouso e deslocamentos locais por perfil. A paleta aplica as matrizes inversas individuais.
- A pelve e as pernas usam uma costura central compartilhada. Os braços se ligam a aberturas no tronco. Os dedos são volumes fechados separados, movimentados pelas articulações disponíveis de palma, polegar e dedos.
- O editor gera a malha ao mudar as medidas e aplica a deformação em C++ a cada pose. O WebGL desenha os triângulos. A prévia compensa penetração vertical da sola. A flexão de teste usa alvos fixos e cinemática inversa. Os outros clipes são prévias das animações existentes, sem a futura integração com contatos em partida.
- A etapa 1 contém cabeça base sem rosto, pés simplificados e corpo neutro. O inspetor está no laboratório web. Não há painel novo em SDL.

## Verificação

Execute a suíte CTest, incluindo `mannequin`. Para o teste isolado, compile `tests/mannequin_tests.cpp` com a pasta `src` nos caminhos de inclusão e C++23. O teste verifica arestas compartilhadas com orientações opostas, triângulos não degenerados em repouso, pesos, altura, identidade do rig, âncoras da flexão e coordenadas finitas em 45 sequências. Essas verificações não excluem colisões entre superfícies em todas as poses.
