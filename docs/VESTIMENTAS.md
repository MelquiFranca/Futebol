# Etapa 3 · Vestimentas

Execute `python3 tools/build_web.py` com Clang e wasm-ld disponíveis. Abra `dist/index.html` e selecione **Uniformes · Etapa 3**. Para o editor isolado, abra `dist/mannequin.html`. Ambos funcionam offline em navegador com WebGL 2.

## Revisão no laboratório

1. Use as vistas de frente, perfil, costas e perspectiva. Troque as peças em **Atleta** e alterne entre as três opções de uniforme. O nome, número, medidas, mangas, comprimentos e caimento devem continuar os mesmos.
2. Use as seis cores da equipe para camisa, contraste, numeração, calção, meião e segunda pele. Em **Desenho e escudo**, alterne entre as estampas lisa, listrada e diagonal. Os dois escudos são exemplos geométricos e há uma opção sem escudo.
3. Salve um uniforme. Abra outro atleta, importe o uniforme e confira se as preferências do atleta permanecem. **Salvar perfil** exporta o conjunto em JSON v3. Um perfil v1 substitui as medidas, um v2 substitui também a identidade facial. Esses dois formatos conservam o uniforme atual.
4. Na defesa alta, use **Ombros** para conferir as mangas. Experimente a corrida, o chute e a flexão profunda com **Inspecionar pele sob o tecido** para expor possíveis interseções. O diagnóstico mostra a pele coberta e não acrescenta uma segunda peça oculta sob a camisa.
5. Examine a malha e as influências de quadril, joelho e ombro. Os pesos exibidos são os do corpo que guia a peça. A correção adicional do ombro e a folga do tecido são aplicadas depois da deformação por ossos.

## Construção

O gerador em `src/renderer/characters/kit.hpp` usa as faixas de triângulos identificadas em `mannequin.hpp`. Cada peça possui vértices próprios ligados à superfície corporal. Uma borda liga regiões adjacentes com materiais diferentes. A camada externa tem prioridade nos trechos cobertos. Ao mudar uma peça, a montagem reavalia quais superfícies ficam visíveis. A folga é aplicada na direção das normais da pose corrigida.

Os grafismos usam coordenadas de repouso separadas dos índices e pesos dos ossos. O laboratório gera o nome, os números e o escudo numa textura local. A mudança de cores não recria a geometria. Comprimentos e caimentos usam níveis discretos. Não há simulação de tecido solto.

O teste CTest `kit` verifica índices, bordas, alternância de peças, limites e folga em relação ao vértice correspondente. Isso não garante ausência de colisão com outros triângulos em todas as combinações. As chuteiras e a braçadeira pertencem à etapa 4. A aplicação dos perfis na partida permanece na etapa 5.
