# Player Controller v0.0.4
## Modelo
Estado cinemático no plano X/Z: posição anterior/atual, velocidade, orientação anterior/atual. A velocidade-alvo é o input normalizado vezes a velocidade máxima. Limite de variação vetorial por tick; aceleração, desaceleração e mudanças de direção possuem taxas distintas. Rotação independente, limitada em graus/s, com menor capacidade durante sprint. Interpolação da posição e da direção no renderer. Curva analógica: mistura linear/quadrática, após deadzone radial nos adaptadores. Sem dependência de engine ou biblioteca matemática externa.
## Colisão
Círculos com raio 0,35 m; CCD por interseção segmento contra círculos expandidos, correção de penetração e remoção da componente normal da velocidade, até cinco contatos por tick. Personagens estáticos e postes; fronteiras limitam o centro pelo raio. Roster definido uma vez para física e render. Não há interação com a bola, empurrões entre personagens móveis ou animação de locomoção. Volumes são simplificados, sem contato vertical.
## Controles e validação
WASD/setas, Shift/RT para sprint; analógico físico com deadzone, analógico virtual e D-pad no navegador. Presets Ágil, Equilibrado, Com peso ajustam taxas e curva. Debug de círculos e vetor; F1 desktop. 19 verificações nativas específicas do jogador, 12 no navegador. Testes de fundação foram adaptados às novas distâncias de aceleração e limites, sem eliminar verificações. CI valida build e smoke tests; hardware real não verificado. A próxima etapa integra posse, passe, chute contextual e drible.

## Regressão de reversão
Com o preset Equilibrado, a inversão a partir de +5 m/s utiliza 19 ticks de agilidade (32 m/s²) até cruzar zero e 30 ticks de aceleração (20 m/s²) até -5 m/s. Os testes nativo e WASM verificam a fase inicial, a passagem por zero, a aproximação do limite e a velocidade final no tick 49 (0,408 s). O controlador e seus parâmetros não foram alterados.
