# Campo 01 — Várzea carioca / Environment Detail 0.1.3

## Direção artística
Referência fornecida pelo usuário: campo comunitário à noite cercado de moradias em encosta, janelas quentes, fachadas de tijolo, concreto e turquesa, torcida próxima, iluminação dos refletores, gramado verde-oliva. A cena é uma comunidade fictícia, não uma reprodução geográfica. A imagem guia composição, densidade e paleta; não foi usada como textura nem incorporada ao pacote.

## Implementação
- C++23 freestanding, OpenGL 3.3 e WebGL 2. Módulo renderer/environment/varzea.hpp com módulos reutilizáveis de casas, espectadores e elementos urbanos.
- 105 construções distribuídas em cinco terraços de fundo, duas fileiras no lado da câmera e ruas nas duas extremidades, com variações determinísticas de volume, fachadas, janelas, lajes, reservatórios e antenas. Silhueta distante facetada, bandeira pintada, postes, cabos, muros, caminhos e torcida de baixo custo.
- Quatro refletores com faces claras e gramado em malha de 40 x 24 células, cores interpoladas por vértice. Iluminação assada/estática por cor, não luzes dinâmicas. Fundo azul-noturno; nenhuma textura fotográfica.
- Ambiente separado em malha estática de até 240.000 vértices (24 bytes/vértice), enviado uma vez à GPU. Não há instancing nesta entrega: a geometria estática é agrupada em um draw call adicional. Buffer de jogadores continua com 16.000 vértices.
- Câmera panorâmica mode 4 / F6 / botão Ver cenário. Os quatro modos anteriores são mantidos. Alturas de elementos próximos ao campo são limitadas para favorecer leitura da câmera regular. Física, regras, controles e IA não foram alterados.
## Validação
O teste varzea_environment verifica orçamento, contagem de casas/torcida/luzes, determinismo, cores finitas, área de jogo livre, camadas opcionais, malha do campo e matriz da câmera. Smoke test WebGL valida a geometria estática, erros de GL e registra screenshots em desktop e celular emulado. Aprovação depende do CI. A captura automatizada serve para revisão, não prova equivalência artística à referência. FPS e experiência em hardware físico não medidos.
## Próximas etapas
1. Detalhamento urbano inicial entregue: fachadas, escadas, comércios, mural e marcos. Refinamentos de materiais e telhados permanecem pendentes.
2. Materiais e iluminação: texturas, iluminação física aproximada, luzes locais, sombras e atmosfera.
3. Torcida: modelos mais naturais, animação de multidão, instancing/LOD e ambiente sonoro.
4. Câmera e acabamento: exposição, antialiasing, pós-processamento e testes de desempenho.

## Ajustes solicitados — 0.1.3
- Comunidade circunda todo o campo: 65 edifícios no fundo, 20 no lado da câmera, 12 a oeste e 8 a leste. As fachadas giram para dentro. Casas do lado da câmera são baixas e recuadas para preservar visibilidade. Pequenos detalhes procedurais de alvenaria, marquises, escadas externas, esquadrias e platibandas.
- Estacionamento no lado leste, fora do campo e atrás da torcida, com seis vagas pintadas, quatro carros estacionados, acesso livre e luminária. Sem colisões de veículos porque é apenas cenário.
- Corcovado fictício de escala artística, modelado com anéis de terreno triangulados e vegetação simples. Cristo Redentor modelado com pedestal, túnica afunilada, braços abertos e cabeça. Não é uma reprodução topográfica ou fotogramétrica.
- Prédio turquesa de 13,6 m de altura na segunda fileira do fundo, com mural de futebol original em polígonos coloridos (camisa amarela, shorts azuis, número 10 e bola), baseado na imagem fornecida. Não é uma cópia exata da pintura original. O prédio em frente é baixo para preservar o mural.
- Câmera de apresentação reenquadrada para incluir campo, estacionamento e marcos, com campo de visão mais amplo. Testes verificam distribuição, contagens, camadas opcionais e pontos do mural e Cristo dentro do frustum em proporções desktop e estreita. Capturas panorâmica e de jogo no CI; enquadramento não garante ausência de oclusões. Limite estático de 240.000 vértices (5,76 MB), sem instancing ou texturas nesta entrega. Nenhuma alteração na física. Ainda exige revisão visual real e medição de FPS em hardware físico.

## 0.1.4 — materiais
A composição da 0.1.3 foi preservada. Texturas procedurais, UVs e nova etapa de amostragem GPU descritas em docs/MATERIALS.md. O layout de vértice passou de 24 a 36 bytes; o teto de 240.000 vértices corresponde a 8,64 MB de malha ambiental, não à alocação efetiva. Mipmaps reduzem cintilação à distância.
