# Campo real e diagnóstico de movimento

O campo mede 105 × 68 m no plano XZ. O gol tem abertura de 7,32 × 2,44 m. A bola tem 22 cm de diâmetro e 430 g. A geometria e a simulação usam as medidas de `src/core/pitch.hpp`.

Gere a versão web com `python3 tools/build_web.py`. Abra `dist/scale.html` ou escolha **Escala e movimento** no menu de `dist/index.html`. Selecione **Gol** para comparar o atleta com as traves e a bola. As opções de altura são 1,55 m, 1,80 m e 2,10 m.

O laboratório registra dois segundos por movimento a 120 Hz. Os botões −1 e +1 avançam ou recuam um passo. **Ir ao impulso** posiciona o cursor no passo em que a simulação lança a bola.

## Referência para a próxima etapa

A tabela usa o atleta de 1,80 m. O deslocamento é o maior valor por passo do vértice da trava mais baixa do pé, entre amostras nas quais a trava terminou até 20 mm acima do gramado. A medida é um indicador de deslizamento para inspeção visual.

| Movimento | Deslocamento por passo |
| --- | ---: |
| Caminhada | 159 mm |
| Arrancada e freada | 277 mm |
| Giro de 180° | 240 mm |
| Condução | 99 mm |

Ao fim do passo do impulso, a folga entre o vértice mais próximo das chuteiras e a superfície da bola foi de 3,5 cm no chute (passo 115) e 41,9 cm no passe (passo 111). Essa amostra já inclui a integração da bola no passo e localiza o trecho a revisar na animação.

O laboratório executa as sequências em uma simulação independente da partida. Este marco usa as equipes existentes de cinco jogadores para exercitar o campo. A transição das equipes e o ajuste da locomoção têm etapas próprias no roteiro.
