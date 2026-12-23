# Ball Physics 0.0.3

## Modelo
Unidades SI; Y vertical. Massa 0,43 kg, raio 0,11 m; velocidade inicial máxima 40 m/s. Integração semi-implícita de Euler a 120 Hz. Impulso J altera v por J/m; arrasto a=-k|v|v, Magnus a=c(omega × v), amortecimento angular linear discretizado. Em contato com o solo, resistência ao rolamento por desaceleração horizontal constante. Quiques com restituição normal e perda tangencial simplificada. Dormência aproximada por limiar de velocidade. A bola não fica presa a um jogador.

## Colisões
CCD: interseção temporal com plano do chão; avanço conservativo esfera-cápsula para dois postes e travessão em cada gol, alinhados à geometria de 40×24 m. Até seis contatos por tick, tolerância e correção de penetração; contatos múltiplos complexos e tangências são aproximados. A rede é visual. O campo não possui paredes invisíveis: a bola sai das linhas e continua no plano matemático, com reset de segurança ao extrapolar 80 m nos eixos horizontais ou 50 m de altura. Regras de saída e gol serão implementadas depois.

## Validação
15 verificações nativas específicas da bola: repouso, impulso, queda livre, quique, rolamento, arrasto, sinais opostos de Magnus, amortecimento de spin, poste, travessão, boca do gol, trajetória, reset, independência de FPS, pausa. Doze testes adicionais no WASM; smoke test Chromium inclui lançamento real. Resultados da nova versão dependem da execução CI. Sem teste de dispositivo móvel físico nem teste de GPU desktop real.

## Limites e próximos passos
O laboratório permite lançamentos predefinidos ou configuráveis sem jogador. A massa é fixa; spin é um vetor físico sem orientação visual, o Magnus e o arrasto são empíricos, sem modelo aerodinâmico calibrado. Não há colisão com jogadores, domínio, passe contextual ou chute por animação. A próxima etapa implementará o controlador do jogador e aceleração, frenagem, orientação e colisões.
