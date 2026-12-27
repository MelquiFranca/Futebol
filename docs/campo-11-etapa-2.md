# Apoio das chuteiras e sincronismo das ações

A passada usa a distância percorrida e a mudança de direção do jogador. A chuteira conserva um ponto de apoio no gramado enquanto o quadril avança. Na fase de balanço, ela vai do ponto de saída ao próximo apoio. A transição de giro limita o cruzamento dos pés e a mudança de rotação das articulações. O mesmo cálculo serve à partida e ao laboratório.

O jogo registra a posição da bola quando aplica o impulso do passe, chute ou lançamento. A animação usa esse registro para ajustar a chuteira no contato. A física da bola e a duração dos comandos seguem as regras existentes. No laboratório, o contorno laranja indica a posição da bola no impulso. A bola renderizada mostra a posição após o passo de integração.

## Comparação no laboratório

Use **Escala e movimento** no menu ou abra `dist/scale.html`. Para reproduzir as medições, selecione a altura de 1,80 m. Os valores abaixo são os maiores deslocamentos horizontais da trava mais baixa em 1/120 s, entre amostras nas quais a trava termina até 20 mm acima do gramado.

| Movimento | Etapa 1 | Etapa 2 |
| --- | ---: | ---: |
| Caminhada | 159 mm | 26 mm |
| Arrancada e freada | 277 mm | 68 mm |
| Giro de 180° | 240 mm | 83 mm |
| Condução | 99 mm | 69 mm |

As três alturas também passaram pela mesma sequência. No giro, o maior valor residual foi de 141 mm no atleta de 2,10 m. Esse indicador inclui a transição entre balanço e apoio. Inspecione o giro com a câmera **Pés** para observar o instante de troca.

A folga do passe e do chute no impulso ficou dentro de 1 cm em valor absoluto nas três alturas avaliadas. Essa folga usa a posição anterior à integração, portanto tem uma referência temporal diferente da medição original da Etapa 1. As medidas cobrem as sequências reproduzíveis do laboratório e a qualidade do apoio pode variar com colisões e mudanças de direção em partida.
