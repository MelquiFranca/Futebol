# Etapa 6 — fluidez das partidas

A referência é o commit 81e1799. As alterações são de apresentação. A simulação conserva o passo de 1/120 s, os contatos com a bola e as dimensões de cada atleta.

## Como revisar

Abra Futebol.html e inicie uma partida 5 × 5 na qualidade automática. Use **Ver atleta** três vezes para alternar costas, frente e TV. Confira ombros, estampas, meias e apoio dos pés. Compare a TV dinâmica com a vista superior. O salto de um nível de detalhe para outro deve permanecer discreto durante deslocamentos curtos.

## O que mudou

- A malha completa permanece disponível perto da câmera. A média e a distante agrupam vértices em células de 2,1 e 4,5 cm, ajustadas à escala do atleta. Calçados e faixa usam células menores. Vértices agrupados compartilham posição e pesos. O renderizador descarta triângulos que perderam uma aresta inteira.
- A troca para menos detalhes ao se afastar tem uma margem de 65 cm e 1 m nos limites de 12 e 25 m. Ao se aproximar, o detalhe volta nos limites originais. A margem reduz reconstruções consecutivas.
- Na TV, a GPU também anima o atleta controlado. A correção de ombros na CPU permanece para o atleta controlado em primeiro plano e para cotovelos elevados.
- A câmera envia a posição do observador ao shader uma vez por desenho. No SDL, os quatro mapas de sombra passaram de 2048 para 1024 pixels de lado, com possível perda de nitidez.
- A qualidade automática também reage a quadros entre 150 ms e 1 s e pode baixar a resolução interna para 80% por eixo. A interface atualiza as estatísticas a cada 80 ms. Comandos, áudio e simulação continuam acompanhando os quadros.

## Medições locais

| Ensaio | Etapa 5 | Etapa 6 |
| --- | ---: | ---: |
| WebGL, mediana por quadro | 140,85 ms | 107,90 ms |
| WebGL, quadro mais lento | 195,50 ms | 160,50 ms |
| Vértices móveis enviados por quadro | 260.679–260.871 | 79.821–80.013 |
| SDL, média de duas execuções | 10,55 ms | 8,85 ms |

O teste WebGL usou Chrome headless com SwiftShader a 640 × 384, qualidade automática e leitura síncrona de um pixel por quadro. Foram 24 quadros de uma partida após a saída, com quatro passos de simulação por quadro. O intervalo informado à resolução automática foi fixado em 1/60 s para comparar a mesma resolução. Para reproduzir com Playwright e Chrome instalados, execute `python3 tools/benchmark_match.py caminho/etapa5.html dist/index.html` após compilar a versão web. A leitura síncrona e a renderização por software tornam os tempos diferentes da experiência em GPU.

O teste SDL usou uma janela oculta, 960 × 576, sem sincronização vertical, com glFinish e 30 quadros após aquecimento por execução. Cena parada de saída de bola. Ordem das versões 5, 6, 6, 5. Resultados individuais de 10,83, 8,87, 8,83 e 10,27 ms. O driver avisou sobre uma textura na unidade 2 nas duas versões, com glGetError igual a zero. Não houve comparação visual do pós-processamento SDL. Os ensaios SDL e WebGL têm cargas diferentes e devem ser comparados apenas dentro de cada linha.

A captura de vídeo usa passos fixos para inspeção visual. Sua taxa de reprodução não mede o desempenho da partida.
