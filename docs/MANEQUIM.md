# Etapa 1 · Manequim paramétrico

O inspetor usa a malha C++ de `src/renderer/characters/mannequin.hpp`. O modelo nativo anterior continua disponível no laboratório e em partida durante a validação. A versão importada Cartoon R5.1 foi retirada. A integração deste novo perfil na partida pertence à etapa 5.

## Executar

Com Clang e wasm-ld instalados, execute `python3 tools/build_web.py`. Abra `dist/index.html` e escolha **Manequim · Etapa 1**. Para compilar só o inspetor, use `python3 tools/build_mannequin.py` e abra `dist/mannequin.html` em um navegador com WebGL 2. O HTML incorpora o WebAssembly e funciona offline.

Arraste o modelo para girar e use a roda para aproximar. Selecione uma animação e use a linha do tempo ou as setas para examinar o movimento. Malha, Rig e Pesos podem ser combinados. O mapa mostra a influência da articulação selecionada, do azul ao amarelo.

**Salvar perfil** baixa um arquivo JSON. **Abrir perfil** valida a versão e as nove medidas antes de aplicá-las. A versão 1 armazena altura em centímetros, seguida de percentuais de ombros, tórax, cintura, braços, coxas, panturrilhas, comprimento das pernas e alcance dos braços. O comprimento das pernas redistribui as proporções mantendo a altura total. Para alterar limites ou ordem, atualizar também o leitor de perfis.

## Estrutura

- O rig conserva 25 articulações. BindShape calcula posições de repouso e deslocamentos locais por perfil. A paleta aplica as matrizes inversas individuais.
- A pelve e as pernas usam uma costura central compartilhada. Os braços se ligam a aberturas no tronco. Os dedos são volumes fechados separados, movimentados pelas articulações disponíveis de palma, polegar e dedos.
- O editor gera a malha ao mudar as medidas e aplica a deformação em C++ a cada pose. O WebGL desenha os triângulos. A prévia compensa penetração vertical da sola. A flexão de teste usa alvos fixos e cinemática inversa. Os outros clipes são prévias das animações existentes, sem a futura integração com contatos em partida.
- A etapa 1 contém cabeça base sem rosto, pés simplificados e corpo neutro. O inspetor está no laboratório web. Não há painel novo em SDL.

## Verificação

Execute a suíte CTest, incluindo `mannequin`. Para o teste isolado, compile `tests/mannequin_tests.cpp` com a pasta `src` nos caminhos de inclusão e C++23. O teste verifica arestas compartilhadas com orientações opostas, triângulos não degenerados em repouso, pesos, altura, identidade do rig, âncoras da flexão e coordenadas finitas em 45 sequências. Essas verificações não excluem colisões entre superfícies em todas as poses.

# Etapa 2 · Identidade facial

O botão **Identidade · Etapa 2** abre o mesmo laboratório com a câmera centrada na cabeça. Clique em **Rosto** para ver o corpo inteiro e em **Corpo** para retornar ao rosto. Selecione a pose **Rotação da cabeça** para inspecionar o pescoço e a nuca. A lista de articulações inicia em Cabeça.

Os três exemplos combinam oito ajustes de forma, três seletores e cinco cores independentes. Os percentuais variam de 90 a 110. A opção Raspado remove o volume de cabelo. A paleta controla pele, íris, cabelo, barba e sobrancelhas. O cabelo e a barba são volumes estilizados. Os traços acompanham a articulação da cabeça, sem animação facial independente.

O formato JSON v2 mantém os nove parâmetros de corpo da etapa anterior. O novo campo `identity` contém três listas em ordem fixa.

- Medidas em porcentagem de crânio, mandíbula, queixo, olhos, distância entre os olhos, nariz, boca e orelhas.
- Índices de 0 a 3 para cabelo, barba e sobrancelhas.
- Cores hexadecimais de pele, íris, cabelo, barba e sobrancelhas.

Ao abrir um arquivo v1, o editor aplica somente as medidas do corpo e conserva o rosto atual. Ao abrir um arquivo v2 inválido, conserva a configuração anterior.

A malha facial usa os seis primeiros anéis de 24 vértices da cabeça base. Os parâmetros são aplicados em coordenadas locais da cabeça antes da escala do atleta. A função de construção do corpo deve ser chamada antes de reconstruir o rosto. A suíte CTest `identity` cobre 64 combinações de seletores em três configurações de medidas e verifica índices, áreas, orientação de arestas, capacidade e distância das peças ao pivô da cabeça durante rotação.

## Revisão cervical da Etapa 2

A altura total e a posição de repouso do crânio foram preservadas. O manequim procedural eleva a cintura escapular em 4 cm no perfil de 1,80 m e aproxima o pivô da cabeça da base do crânio. O centro usado para gerar o rosto permanece separado do pivô de rotação. O modelo de referência mantém a configuração anterior de BindShape.

No inspetor, selecione **Rotação da cabeça** e avance até 1 s ou 3 s. O ciclo de quatro segundos combina uma pequena rotação do tórax com giros de pescoço e cabeça. Os nove anéis entre mandíbula e ombros distribuem a influência entre pares de ossos vizinhos. O teste de regressão mede doze diâmetros por anel e verifica as transições em cinco perfis ao longo de todo o ciclo.

## Revisão dos ombros

No inspetor, use **Ombros** e **Reproduzir** a partir de Repouso para ver a defesa alta. Compare Frente e Costas com a linha do tempo no meio do movimento. O controle de largura continua disponível, com a distância padrão entre os pivôs reduzida em 16%.

A correção específica do manequim roda após a deformação pelos ossos. A função shoulders aplica a rotação progressivamente nas seções do braço e suaviza a linha central na elevação. A orientação muda sem contrair cada seção. O mapa de pesos exibe as influências originais, antes dessa correção. Ao integrar o manequim à partida, aplicar também essa correção ao caminho de renderização escolhido.

## Etapa 4 — Chuteiras e braçadeira

Abra **Equipamento · Etapa 4** no menu web ou use dist/mannequin.html. Em repouso, selecione **Chuteiras** e reproduza **Elevação dos calcanhares**. Na vista lateral confira a curvatura da sola, o contato das travas e a transição entre cano e meião. Compare a vista inferior com 10 travas longas e 14 curtas. A largura varia de 94% a 110%. Cano, cadarços e quatro cores são independentes.

A malha da chuteira substitui a superfície visível do pé e usa os pesos do tornozelo e dos dedos. O laboratório eleva a pose quando uma trava atravessa o plano do chão. A correção é visual e preserva as poses aéreas. A braçadeira acompanha os anéis do braço após a correção dos ombros e o ajuste da manga. Com manga curta, a posição fica limitada pela barra.

Em **Faixa**, selecione o braço, a posição, a largura, as cores e a estampa. Para conferir a transferência, altere o número do capitão de 7 para 10. A faixa desaparece do atleta 7 e aparece quando o número do atleta é 10. A regra compara os números no perfil aberto e pressupõe numeração única na equipe. A integração com a escalação da partida fica para a próxima etapa.

O perfil de atleta v4 inclui o bloco gear. O editor aceita perfis v1 a v3. O arquivo separado de desenho do uniforme continua independente do equipamento individual. O teste CTest player_equipment cobre 405 configurações, cada uma em seis poses, incluindo elevação do calcanhar, fechamento da faixa e limites dos buffers.

## Etapa 5 — Integração com partidas

No menu web, abra **Elencos · Etapa 5**, selecione uma das dez vagas e, se quiser, carregue o JSON do atleta. **Aplicar à partida** copia a aparência, o corte do uniforme e os equipamentos para a vaga. O desenho coletivo e o número do capitão valem para o time. Ao atribuir um número ocupado, os dois atletas trocam a numeração. O goleiro conserva uma paleta própria. Força e equilíbrio pertencem à escalação da sessão. Recarregar a página restaura o elenco inicial. Os arquivos individuais v4 continuam disponíveis no editor.

Feche o editor e inicie **Partida 5 × 5**. Use **Ver atleta** para alternar entre os dois ângulos próximos e a TV dinâmica. A câmera acompanha a posição do jogador com orientação fixa no campo. No SDL, F11 alterna os mesmos ângulos. O SDL usa o elenco inicial em C++. As estampas com texto e a edição das dez vagas estão na versão WebGL.

### Contato e movimento

O comando fixa a direção no início da preparação. O passe usa dez passos de preparação, o chute e o lançamento usam quatorze. O cabeceio usa vinte e depende da altura prevista da bola. O impulso exige contato da região aproximada do pé ou da cabeça com a trajetória relativa da bola. Não há teletransporte da bola ao pé. Uma perda de posse invalida a tentativa. O primeiro contato vence e empates exatos usam a ordem das vagas. As reposições automáticas mantêm a regra específica da partida. O goleiro usa uma zona alcançável de defesa, sem simulação dos dedos.

As proporções alteram a altura de contato, a largura das cápsulas e o alcance das pernas. A massa estimada altera a velocidade após colisão. Força e equilíbrio ponderam a distribuição da correção de sobreposição. A animação e a câmera não decidem o resultado. O relógio da física continua em 120 Hz.

### Verificação

O teste profile_contacts cobre preparação, impacto único, interceptação, bola perdida, disputa aérea, limite do goleiro, retorno do salto e força e equilíbrio isolados. Repete uma jogada a 30, 60 e 120 quadros por segundo. A malha tem espaço para 49.152 índices por vaga. A 12 m os cadarços deixam de ser desenhados e a 25 m as travas usam quatro lados. O jogador controlado e poses com o cotovelo elevado usam deformação detalhada na CPU. Os demais usam paletas de ossos na GPU.

Os desenhos de camisa, faixa e detalhes de calçado são simplificados em campo. A revisão visual deve conferir a passagem entre distâncias, a transferência da faixa, o apoio do pé e a mudança de jogador durante a corrida.
