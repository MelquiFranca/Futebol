# Campo 01 — Várzea noturna / Environment Foundation 0.1.2

## Direção artística
Referência fornecida pelo usuário: campo comunitário à noite cercado de moradias em encosta, janelas quentes, fachadas de tijolo, concreto e turquesa, torcida próxima, iluminação dos refletores, gramado verde-oliva. A cena é uma comunidade fictícia, não uma reprodução geográfica. A imagem guia composição, densidade e paleta; não foi usada como textura nem incorporada ao pacote.

## Implementação
- C++23 freestanding, OpenGL 3.3 e WebGL 2. Módulo renderer/environment/varzea.hpp com módulos reutilizáveis de casas, espectadores e elementos urbanos.
- 75 casas distribuídas em cinco terraços de fundo e dois conjuntos laterais, com variações determinísticas de volume, fachadas, janelas, lajes, reservatórios e antenas. Silhueta distante facetada, bandeira pintada, postes, cabos, muros, caminhos e torcida de baixo custo.
- Quatro refletores com faces claras e gramado em malha de 40 x 24 células, cores interpoladas por vértice. Iluminação assada/estática por cor, não luzes dinâmicas. Fundo azul-noturno; nenhuma textura fotográfica.
- Ambiente separado em malha estática de até 120.000 vértices (24 bytes/vértice), enviado uma vez à GPU. Não há instancing nesta entrega: a geometria estática é agrupada em um draw call adicional. Buffer de jogadores continua com 16.000 vértices.
- Câmera panorâmica mode 4 / F6 / botão Ver cenário. Os quatro modos anteriores são mantidos. Alturas de elementos próximos ao campo são limitadas para favorecer leitura da câmera regular. Física, regras, controles e IA não foram alterados.
## Validação
O teste varzea_environment verifica orçamento, contagem de casas/torcida/luzes, determinismo, cores finitas, área de jogo livre, camadas opcionais, malha do campo e matriz da câmera. Smoke test WebGL valida a geometria estática, erros de GL e registra screenshots em desktop e celular emulado. Aprovação depende do CI. A captura automatizada serve para revisão, não prova equivalência artística à referência. FPS e experiência em hardware físico não medidos.
## Próximas etapas
1. Detalhamento urbano: fachadas, portas, telhas, escadas, comércios, murais e silhueta do morro; composição manual usando a referência.
2. Materiais e iluminação: texturas, iluminação física aproximada, luzes locais, sombras e atmosfera.
3. Torcida: modelos mais naturais, animação de multidão, instancing/LOD e ambiente sonoro.
4. Câmera e acabamento: exposição, antialiasing, pós-processamento e testes de desempenho.
