# Futebol de campo · roteiro de implementação

**Etapa anterior: 4 — integração do 11 × 11.** Implementada e validada tecnicamente, aguardando aprovação visual. A main contém o jogo aprovado até a Etapa 3. Para continuar a implementação ou reproduzir a prévia de 22 atletas, use a branch [futebol-11-etapa-4](https://github.com/MelquiFranca/Futebol/tree/futebol-11-etapa-4). O marco de código é [873b1de](https://github.com/MelquiFranca/Futebol/commit/873b1de).

**Etapa atual: 5 — tática coletiva (prévia de revisão).** Desenvolvida sobre a branch da Etapa 4, sem integrá-la à main e sem presumir aprovação visual. Branch `futebol-11-etapa-5`. Quatro estruturas (4-3-3, 4-4-2, 4-2-3-1 e 3-5-2), funções por posição e planos independentes por equipe com largura, profundidade, pressão, compactação e transição. O painel de tática permite aplicar ajustes em jogo, sem reset. A IA diferencia posse, recepção e defesa, com cobertura central, apoio e recomposição. Persistência dos novos planos e editor visual de escalação ficam na Etapa 6.

**Validação local:** passaram os 32 testes de equipe, 24 de partida e 12 de MVP. No Chrome, as suítes web de equipe e partida passaram. A troca do mandante para 3-5-2 alterou sua posição de referência e preservou a do visitante. A aprovação visual continua pendente.

**Próxima ação:** revisar 4-3-3 da Etapa 4 e comparar os quatro esquemas da Etapa 5, em câmeras abertas, com ambas as equipes em posse e sem posse. Registrar aprovação explícita antes da integração na main. Só depois avançar à Etapa 6.

## Retomar em outro chat

1. Leia este arquivo e o AGENTS.md da raiz. Execute `git fetch origin` e confira a branch indicada acima.
2. Para a revisão atual, use `git switch futebol-11-etapa-5`. Gere a prévia com `python3 tools/build_web.py` no ambiente de compilação WebAssembly descrito no README. Abra `dist/index.html` e escolha **Nova partida 11 × 11**.
3. Consulte as alterações posteriores ao marco com `git log --oneline 873b1de..HEAD`. Antes de encerrar a sessão, registre aqui o que foi implementado, testado e aprovado e para onde seguir.

## Marcos e evidências

| Etapa | Situação | Entrega |
|---|---|---|
| Ciclo anterior de personagens | Integrado | Manequim procedural em C++ compatível com o rig, identidade e físico configuráveis, uniforme coletivo com ajustes individuais, chuteiras e acessórios, integração à partida e otimização dos atletas distantes. Consulte [manequim](MANEQUIM.md) e [desempenho](DESEMPENHO_PARTIDAS.md). |
| 1 · Campo real | Aprovada e integrada | Campo de 105 × 68 m, gol de 7,32 × 2,44 m, bola de 22 cm e laboratório de diagnóstico de movimento. Marco 0854cf1. |
| 2 · Movimento e condução | Aprovada e integrada | Passada com e sem bola, toques de condução, cortes para ambos os lados, puxada de 180°, contato da chuteira, recuperação e liberação da bola. Marco f89ad0e. |
| 3 · Física e leitura da bola | Aprovada e integrada | Gravidade, arrasto do ar, atrito por piso, quique, repouso, giro dependente do chute e escala visual adaptativa nas câmeras distantes. 28/28 testes da bola no fechamento. Marco 0bf1505. |
| 4 · Partida 11 × 11 | Em revisão visual | Dois times com goleiro, quatro defensores, três meias e três atacantes. IA, seleção, passe, interceptação, colisões, reposições, perfis, uniformes, sombras e renderização abrangem os 22 atletas. |

Na Etapa 4 foram observados 22 perfis, 22 posições distintas e 22 lotes de renderização no Chrome durante a partida. Passaram 12/12 verificações de equipe e 12/12 de partida no navegador, além de 25/25 testes nativos de equipe e 24/24 de partida. O editor tático completo, as substituições profissionais e a arbitragem completa continuam pendentes.

## Etapas seguintes

A divisão abaixo organiza os requisitos já escolhidos. A ordem a partir da Etapa 5 é uma proposta de execução, sujeita a revisão por etapa.

| Etapa | Entrega planejada | Critério de aceite |
|---|---|---|
| 5 · Tática coletiva (em revisão técnica e visual) | Evoluir o 4-3-3 para formações configuráveis, funções por posição, largura, profundidade, pressão, cobertura e transições com e sem posse. | Os dois times recompõem suas linhas e oferecem opções de passe. Comparar planos distintos na mesma situação de jogo. |
| 6 · Editor e persistência | Editor tático visual dinâmico, planos de jogo alternáveis em tempo real, gestão e salvamento de elencos e táticas. Integrar à personalização 3D de atletas e uniformes. | Criar um plano, salvar, reabrir e trocar durante a partida preservando jogadores, posse, placar e relógio. |
| 7 · Ações de bola e duelos | Completar efeitos automáticos com modificadores manuais opcionais. Refinar aproximação adaptativa, contatos, cabeceios contextuais e disputas com físico e atributos. Preservar a resposta rápida e a condução por toques. | Validar passes, lançamentos, chutes e bolas aéreas com diferentes atletas, direções e efeitos. Conferir apoio, contato e retomada nos dois lados. |
| 8 · Arbitragem e tempo | Equipe de arbitragem visível, faltas, vantagem, cartões, impedimento, pênaltis e reposições conforme a infração. Apresentação contextual das decisões, relógio oficial com duração configurável e acréscimos. | Reproduzir decisões dos dois lados, conferir posicionamento e retomada, tempo de jogo e comunicação visual. |
| 9 · Substituições | Banco e trocas no modelo profissional, com limites e janelas configuráveis por competição. Integrar escalação, tática, atributos e identidade do atleta. | Validar trocas permitidas e bloqueadas, contagem das janelas e entrada e saída dos atletas na interrupção adequada. |
| 10 · Fluidez e validação integrada | Medir partidas completas com 22 atletas e arbitragem nas câmeras próximas e distantes. Ajustar custo de simulação e renderização com base nas medições. | Registrar tempos de quadro e ambiente de teste. Revalidar física, animações, regras, planos, substituições, salvamento e leitura da bola. |

Cada etapa termina com inspeção artística e técnica, prévia reproduzível e registro da decisão do usuário. Os roteiros históricos de personagem e ambiente continuam como referências específicas de seus ciclos.
