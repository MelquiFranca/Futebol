# Futebol de campo · roteiro de implementação

**Etapas 4 e 5 aprovadas pelo usuário e integradas à main.** A partida usa 22 jogadores e planos independentes em quatro esquemas. Marcos de código: 873b1de e 23e7437.

**Etapa atual: 7 — efeitos, cabeceios contextuais e disputas físicas.** Branch de trabalho `futebol-11-etapa-7`. Validar curvas opostas, contato único no salto e equilíbrio em disputas.

**Etapa 6 aprovada e integrada à main** (5f25553). No painel tático da partida, abra **Editor tático e elencos**. Arraste uma camisa ou use as setas. Salve planos nomeados com esquema, parâmetros e posições. Salve separadamente os onze perfis da equipe, incluindo nomes, números, atributos, visual e uniforme. Cada equipe tem sua própria biblioteca no armazenamento local do navegador. Para recuperar um item após reabrir o jogo, selecione-o e clique em aplicar.

**Verificação:** no Chrome, a alteração de uma posição chegou à simulação. A aplicação do plano preservou, no instante da troca, posição do jogador, posse, gols e relógio. Depois de recarregar, o plano e o nome editado do atleta foram recuperados. A biblioteca do adversário permaneceu independente.

**Etapa 7 em revisão visual.** No 11 × 11, o giro automático considera o ângulo entre corpo e mira. Segure Z ou X ao passar, lançar ou soltar o chute para curvar à esquerda ou à direita. Também é possível selecionar o efeito no painel. A IA procura finalizar de cabeça a menos de 16 m do gol, afastar na zona defensiva ou passar. O atleta controlado usa os comandos de passe e chute na bola alta. O alcance do desarme considera porte, força, equilíbrio, pernas e velocidade de aproximação.

**Verificação da Etapa 7:** passaram as suítes nativas de contato, equipe, partida, bola, MVP e duelo. O módulo WebAssembly produziu giros opostos nas três ações. Falta revisar visualmente o apoio, o cabeceio e a retomada da passada em jogo. Após aprovação, integrar a branch e iniciar a Etapa 8, arbitragem e tempo.

## Retomar em outro chat

1. Leia este arquivo e o AGENTS.md da raiz. Execute `git fetch origin` e confira a branch indicada acima.
2. Para a revisão atual, use `git switch futebol-11-etapa-7`. Gere a prévia com `python3 tools/build_web.py` no ambiente de compilação WebAssembly descrito no README. Abra `dist/index.html` e escolha **Nova partida 11 × 11**.
3. Consulte as alterações posteriores ao marco com `git log --oneline 873b1de..HEAD`. Antes de encerrar a sessão, registre aqui o que foi implementado, testado e aprovado e para onde seguir.

## Marcos e evidências

| Etapa | Situação | Entrega |
|---|---|---|
| Ciclo anterior de personagens | Integrado | Manequim procedural em C++ compatível com o rig, identidade e físico configuráveis, uniforme coletivo com ajustes individuais, chuteiras e acessórios, integração à partida e otimização dos atletas distantes. Consulte [manequim](MANEQUIM.md) e [desempenho](DESEMPENHO_PARTIDAS.md). |
| 1 · Campo real | Aprovada e integrada | Campo de 105 × 68 m, gol de 7,32 × 2,44 m, bola de 22 cm e laboratório de diagnóstico de movimento. Marco 0854cf1. |
| 2 · Movimento e condução | Aprovada e integrada | Passada com e sem bola, toques de condução, cortes para ambos os lados, puxada de 180°, contato da chuteira, recuperação e liberação da bola. Marco f89ad0e. |
| 3 · Física e leitura da bola | Aprovada e integrada | Gravidade, arrasto do ar, atrito por piso, quique, repouso, giro dependente do chute e escala visual adaptativa nas câmeras distantes. 28/28 testes da bola no fechamento. Marco 0bf1505. |
| 4 · Partida 11 × 11 | Aprovada e integrada | Dois times com goleiro, quatro defensores, três meias e três atacantes. IA, seleção, passe, interceptação, colisões, reposições, perfis, uniformes, sombras e renderização abrangem os 22 atletas. |

Na Etapa 4 foram observados 22 perfis, 22 posições distintas e 22 lotes de renderização no Chrome durante a partida. Passaram 12/12 verificações de equipe e 12/12 de partida no navegador, além de 25/25 testes nativos de equipe e 24/24 de partida. Substituições profissionais e arbitragem completa seguem nas etapas posteriores.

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
