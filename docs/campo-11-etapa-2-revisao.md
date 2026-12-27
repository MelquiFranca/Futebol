# Revisão da locomoção

Na prévia, teste **Treino individual**. Use WASD ou as setas para se mover e Shift para correr. Aproxime-se da bola para conduzir. Em **Escala e movimento**, compare **Caminhada**, **Arrancada e freada** e **Condução**.

A prévia dava ao atleta controlado e a jogadores estáticos o mesmo identificador de animação. Cada jogador estático sobrescrevia a passada do atleta controlado. O renderizador agora dá a cada um seu próprio identificador.

A perna em balanço avança em relação ao corpo. Isso evita que o quadril alcance a chuteira no sprint. O apoio no solo encurta conforme aumenta a velocidade, com uma breve fase aérea. A locomoção com bola seleciona as mesmas animações que a locomoção sem bola, conforme a velocidade e a direção. A recepção, o passe e o chute continuam com as próprias animações.

Nos ensaios de sprint, as duas chuteiras levantaram mais de 12 cm em cada uma das três alturas. Ainda há deslocamento da trava perto do gramado na transição de apoio. Para o atleta de 1,80 m, o maior valor do sprint foi de 153 mm por passo de simulação neste ensaio.
