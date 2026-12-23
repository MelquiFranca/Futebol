# MVP 0.1.0
## Escopo
Partida local 5 × 5 contra IA, dois tempos, reposições simplificadas, treino coletivo, duelo, treino individual e laboratório. Física própria a 120 Hz em C++23, OpenGL 3.3 e WebGL 2. Menu web com preferências locais validadas, seleção de modo, pausa ao abrir menu e continuidade. Desktop usa diálogo SDL3 nativo para menu, arquivo de preferências na pasta de usuário e atalhos de teclado. O menu web não armazena progresso da partida, apenas preferências. Não há conta, servidor ou multiplayer.
## Validação e distribuição
O CI mantém as nove suítes anteriores e inclui mvp_stability: leitura/gravação de preferências, tolerância a valores inválidos, três partidas completas com padrões determinísticos de comando nas três formações, limites físicos, integridade de índices, relógio e placar, posse e reinício. O tempo de execução headless é reportado no log de CTest em modo verboso; não representa FPS. Chromium emulado verifica menu, pausa, preferências após recarregar e os testes anteriores, incluindo multitoque.
O build Windows usa o preset Release, inclui executável, DLL SDL3, licença SDL3, configuração e instruções; o HTML offline incorpora WASM. O workflow publica a versão v0.1.0 somente após validação Linux, Windows e deploy Pages; gera SHA256 dos dois arquivos. Uma publicação já existente não é sobrescrita. A publicação não substitui validação em hardware real. O MVP é pré-lançamento, sem garantia de taxa de quadros, sem assinatura digital, sem instalador. Não há impedimento, faltas, cartões, animações capturadas, multiplayer ou assets realistas. A jogabilidade mantém parâmetros equilibrados existentes; ajuste fino requer playtest humano. Menu desktop nativo, sem menu desenhado dentro do campo.
## Checklist de aceitação manual
- Celular físico: mover, correr, passar e lançar com dois dedos; chutar carregado; girar, proteger e desarmar; trocar jogador.
- Teclado e gamepad: executar todas as ações em movimento; testar perda de foco e desconexão.
- Partida: marcar, sofrer gol, reiniciar, chegar ao intervalo e ao fim; conferir placar e estatísticas.
- Preferências: modificar, recarregar/reabrir, restaurar padrão.
- Windows: extrair pacote e abrir executável com driver OpenGL 3.3; verificar áudio, controles e FPS. Navegador: testar Chrome/Edge e Safari em aparelho real.
- Registrar problemas, incluindo dispositivo, navegador, modo, passos e comportamento esperado.
