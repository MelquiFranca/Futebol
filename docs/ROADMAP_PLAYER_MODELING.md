# v0.1.7 — Modelagem dos jogadores

Planejamento, sem implementação funcional. Referências fornecidas pelo usuário: 192071.mp4 e 192072.mp4 (Golazo!). Observações: estética cartoon esportiva, silhueta atlética estilizada, contornos escuros, cores fortes, personalização e apresentação isolada em plataforma. Não inferir topologia ou shaders originais. Criar identidade própria e preservar cenário de várzea.

PC prioritário, celular auxiliar. Modelagem antes dos movimentos. Ambiente Vivo permanece reservado.

## Character Lab
Modo independente da partida, compartilhando malha real com o jogo. Câmera orbital 360°, zoom, pan, vistas ortográficas, inspeção de partes, wireframe, normais, contagem de triângulos, comparação com modelo anterior, iluminação neutra/diurna/noturna/estúdio, PBR/cel shading/outline, personalização e métricas. Mouse e teclado prioritários, toque auxiliar.

## Etapas
### Fundação
1. Character Lab independente
2. Malhas indexadas, normais e UVs
3. Proporções e escala
4. Silhueta anatômica

### Anatomia
5. Tronco e quadril
6. Ombros e braços
7. Mãos e dedos
8. Coxas, joelhos e panturrilhas
9. Pés e tornozelos

### Identidade
10. Crânio, mandíbula e orelhas
11. Olhos, nariz, boca e sobrancelhas
12. Cabelos modulares
13. Barbas, pele e variações faciais

### Vestuário
14. Camisa
15. Calção e meiões
16. Chuteiras
17. Numeração, escudos e acessórios
18. Goleiro e luvas

### Acabamento
19. Materiais específicos
20. Cel shading
21. Contornos

### Consolidação
22. Variações corporais e personalização
23. LOD e preparação para rigging
24. Integração estática e validação

## Direção técnica proposta
Proporção inicial 5,5–6 cabeças, A-pose, malhas indexadas, componentes modulares corpo/cabeça/cabelo/uniforme/chuteiras/acessórios, UVs e normais, topologia preparada para deformação. Geometria procedural C++ inicialmente; avaliar importação de modelos autorais se necessário. NPR para jogadores integrado ao cenário existente. Metas provisórias: LOD0 12–25 mil triângulos, LOD1 5–10 mil, LOD2 1,5–4 mil; texturas até 2048. Validar desempenho em PC. Não alterar colisões, física ou gameplay durante modelagem. Rigging, skinning, IK e animações reservados para ciclo posterior.

## Critérios de aceite
Inspeção isolada funcional, silhueta legível na câmera da partida, ausência de lacunas e interseções visíveis na pose estática, materiais e uniformes distinguíveis, compatibilidade desktop e navegador, CI aprovado e revisão visual do usuário. Metas e parâmetros são propostas, não dados medidos do Golazo!.

## Referências visuais adicionais — requisito de fidelidade
Quatro imagens adicionais fornecidas pelo usuário: armário de uniformes, seleção BRA/POR, close superior de dois jogadores e cena de partida. Priorizar máxima proximidade à linguagem visual de Golazo!, com personagens autorais. Anatomia adulta atlética caricatural, cabeça moderada (reavaliar meta anterior de 5,5–6 cabeças por comparação visual), ombros largos, cintura estreita, coxas robustas, volumes orgânicos contínuos, mãos com dedos identificáveis, cabelo em massas e mechas, rostos angulares, calções retrô curtos, meiões altos, chuteiras clássicas, costuras e dobras seletivas. Contornos escuros externos e linhas internas seletivas, cores sólidas e sombras em faixas. Evitar aparência infantil, blocos, cápsulas aparentes, facetas low-poly e acabamento fotorrealista. Avaliar silhueta, proporções, volumes e acabamento em vistas frontal, lateral, traseira e três quartos no Character Lab, comparando com as referências fornecidas, antes de avançar. Cenário existente preservado. Se geometria procedural não atingir a qualidade visual, avaliar pipeline de modelos autorais externos. Modelagem primeiro, movimentos depois. Nenhuma implementação funcional nesta atualização.

## Etapa 01 — implementação inicial
Character Lab isolado com modelo atual compartilhado, plataforma, câmera orbital, elevação, zoom e três vistas. Desktop F9, navegador menu Character Lab. Simulação não avança durante inspeção. Wireframe, ortográfica, materiais de estúdio dedicados e nova anatomia ficam para etapas seguintes. CI e revisão visual pendentes.

## Etapa 02 — infraestrutura de malhas
IndexedMesh com posição, normal, UV, índices, normais ponderadas por área, validação de índices e capacidade, costura UV e arestas rígidas. Plataforma circular do Character Lab usa a infraestrutura. Ponte expande índices para o formato atual de nove floats e aplica iluminação suave por vértice; GPU ainda não usa EBO nem atributos de normal dedicados. Jogador antigo preservado. Testes de topologia, normais, UV, capacidade e integração. Próxima etapa: proporções corporais.

## Etapa 03 — proporções
Estudo estático no Character Lab, 1,80 m, cabeça 0,29 m (6,21 cabeças), ombros 0,51 m, cintura 0,29 m, quadril 0,38 m, marcos anatômicos e volumes elipsoidais simétricos. Pose A aproximada. Não é a silhueta final; volumes separados, sem rosto ou cabelo. Partida mantém modelo anterior. Testes de escala, simetria e capacidade. Valores autorais provisórios, não medidos do Golazo!.

## Etapa 04 — silhueta base
Tronco ombro-quadril reduzido de 0,52 para 0,46 m; quadril elevado 6 cm, joelhos 3 cm, altura total mantida. Superfícies por anéis elípticos indexados, com normais suaves e costura UV, tronco contínuo, braços e pernas contínuos individualmente, vestuário provisório. Componentes ainda separados e sobrepostos; não é malha corporal unificada nem anatomia final. Character Lab apenas. CI e revisão visual pendentes.

## Etapa 05 — tronco refinado
14 perfis no tronco e 6 no quadril; modulação angular bilateral de peitoral e dorsais, abdômen suave, curvatura sagital, cintura e glúteos. Mantidos 1,80 m e 46 cm ombro-quadril. Camisa provisória acompanha volumes; sem músculos desenhados ou malha unificada. Testes de simetria, volumes, ordenação e capacidade. Revisão visual e CI pendentes.

## Etapa 06 — ombros e braços
Perfis espelhados de ombros (6 anéis) e braços (9 anéis), deltoides arredondados, bíceps e tríceps com modulação frontal/posterior, cotovelos e antebraços afunilados até os pulsos. Mantidos marcos e pose A. Mãos provisórias, mangas ainda sobrepostas, sem rigging. Testes de perfil, simetria e capacidade. CI e revisão visual pendentes.

## Etapa 07 — mãos e dedos
Palmas com quatro perfis, cinco dedos com três perfis cada, polegares laterais, comprimentos distintos e curvatura para dentro. Espelhamento bilateral, comprimento aproximado de 16,8 cm. Dedos e palma ainda sobrepostos, sem rigging, unhas ou topologia unificada. Reduzidos segmentos de meias e shorts provisórios de 24 para 16 para manter orçamento de vértices. CI e revisão visual pendentes.

### Correção da etapa 06 — tríceps
A modulação dorsal anterior anulava-se no eixo posterior (z=0). Adicionado termo específico de tríceps com projeção posterior central, pico de 3,375 cm no eixo e transição até cotovelo e manga. Mantidos perfis, orçamento e volume frontal. Testes de projeção posterior e manga. Revisão visual e CI pendentes.

## Etapa 08 — coxas, joelhos e panturrilhas
Quadríceps, posteriores de coxa, patela, gastrocnêmios e afunilamento do tornozelo. Três seções de 7/7/5 anéis com 16 segmentos, limites coincidentes entre meia, pele e shorts; removida geometria de pele oculta. Mantidos altura e joelho a 0,52 m. Testes de volume anterior/posterior e junções. Malhas ainda independentes, sem rigging; CI e revisão visual pendentes.

## Etapa 09 — pés e tornozelos
Substituídos elipsoides por seis anéis de 16 segmentos, sola plana, calcanhar arredondado, antepé largo e peito do pé ascendente. Comprimento preservado de 31 cm; limite superior coincide com a meia a 9 cm. 576 vértices de renderização por pé contra 672 anteriores. Testes de simetria, dimensões, sola e junção. Envelope provisório calçado, sem dedos separados, travas, rigging ou animações. CI e revisão visual pendentes.

## Etapa 10 — crânio, mandíbula e orelhas
Crânio de oito anéis com 16 segmentos, queixo projetado, mandíbula larga, maçãs do rosto, têmporas e abóbada craniana. Orelhas bilaterais de quatro anéis e oito segmentos. Altura craniana 29 cm e altura total 1,80 m preservadas. 1152 vértices de renderização no conjunto; testes de proporções, orçamento e projeção das orelhas. Orelhas ainda sem cavidade interna; rosto sem feições, malhas independentes. CI e revisão visual pendentes.

## Etapa 11 — feições faciais
Nariz de cinco anéis, olhos claros com íris, pálpebras superiores, sobrancelhas e boca fechada. Volumes independentes de oito segmentos, 1536 vértices adicionais. CharacterMesh dedicado de 32768 vértices, sem aumentar Mesh de partida; cache WASM compartilhado para ponteiro e contagem. Sem animação facial, cavidades ou texturas. CI e revisão visual pendentes.

## Etapa 12 — cabelos modulares
Seis estilos (curto clássico, cacheado, médio penteado, raspado, rabo de cavalo, moicano), volumes fechados sobre o crânio. Seletor no Character Lab web e tecla H no desktop. Cache invalidado ao trocar estilo; testes de orçamento para todos os estilos. Cor castanha fixa provisória, sem fios, física ou rigging. CI e revisão visual pendentes.

## Etapa 13 — identidade facial
Cinco tons de pele, cinco cores de cabelo e barba, quatro cores de olhos, três larguras mandibulares e cinco opções de barba. Seletor web e teclas B/T/C/I/V no desktop; cache invalidado na troca. Testes de limites e orçamento. Variações procedurais, sem texturas, rigging ou persistência. CI e revisão visual pendentes.

### Correção da etapa 12 — cobertura occipital e nuca
Todos os seis penteados recebem seis anéis posteriores de 16 segmentos, entre 1,555 e 1,750 m, com espessura reduzida para raspado e moicano. A extensão permanece atrás da face e se sobrepõe à base superior. Teste de cobertura posterior em três alturas e ausência de invasão facial. Revisão visual e CI pendentes.

## Etapa 14 — camisa, gola e mangas
Casca da camisa com folga de 8–9 mm, dobras rasas na cintura, gola redonda aberta em faixa de três anéis, mangas com folga e punhos contrastantes. 864 vértices adicionais (288 gola e 288 por punho). Sem duplicar torso de pele. Testes de orçamento e abertura da gola. Costuras finas, texturas e outros tipos de gola ficam para acabamento; CI e revisão visual pendentes.

### Revisão anatômica antes da etapa 15
Referências Golazo fornecidas pelo usuário: atleta esguio, ombros moderados e definição muscular discreta. Redução das profundidades do torso em 14%, largura superior em 12%, raios dos braços em 21% (punhos preservados), ombros em 17%, panturrilhas e coxas expostas em 14% (tornozelos preservados). Modulações musculares reduzidas em 55–62%. Eixos dos braços aproximados do torso, mantendo mãos, altura, cabeça e junções das pernas. Testes ajustados para definição discreta e novos limites. CI e revisão visual pendentes.

Correção CI da revisão anatômica: o teste do tríceps passa a verificar a projeção muscular local de 10–16 mm, além da diferença posterior mínima de 8 mm em relação ao cotovelo. Geometria preservada; execução 51362351023 falhou exclusivamente no limite anterior.

## Etapa 15 — shorts e meiões
Shorts retrô com folga de 6 mm, dobras discretas, bainhas contrastantes e cós. Meiões de 34 cm com punho e faixa na cor da camisa; junção do tornozelo preservada. 1824 vértices adicionais (288 cós, 288 por bainha, 480 por meião). Testes de contagem, comprimento e orçamento. Sem simulação de tecido; CI e inspeção visual pendentes.

## Etapa 16 — chuteiras clássicas
Cabedal preto elevado, solado independente, seis travas arredondadas por pé, lingueta, quatro cadarços transversais e três detalhes contrastantes em cada lateral. 3264 vértices por chuteira, 5376 adicionais no personagem. Travas no plano do chão e tornozelo a 9 cm preservados. Testes de simetria, contagem, contato e orçamento. Sem alteração de colisão ou tração; CI e revisão visual pendentes.

## Etapa 17 — números, escudos e acessórios
Numeração geométrica de dois dígitos projetada sobre a camisa (10 padrão), escudo fictício no peito, braçadeira amarela e munhequeira clara. 1257 vértices adicionais. Testes de distribuição e orçamento. Corrigidos loops com initializer_list das chuteiras para arrays constexpr compatíveis com WASM freestanding. Sem interface de seleção de número/acessórios nesta etapa; CI e revisão visual pendentes.

## Etapa 18 — goleiros
Identidade com posição linha/goleiro, camisa verde de mangas compridas, shorts escuros, número 1, luvas acolchoadas espelhadas com punhos e proteção dorsal. Substitui braços e mãos expostos; sem acessórios de linha. Seletor web Posição e tecla G no desktop, cache atualizado. Testes de simetria, opção e orçamento em seis penteados. Sem mudança de jogabilidade, física ou integração em partida. CI e revisão visual pendentes.

## Etapa 19 — materiais de personagem
Seis classes (pele, cabelo, tecido, couro, borracha, impressão), identificadas por vértice e tratadas em ramo de shader próprio em OpenGL e WebGL2 antes de acessar texturas do cenário. Luz de estúdio, brilho e tonalidade de sombra por material. Sem novos vértices, texturas ou passes. Corrigida tolerância do envelope global assimétrico (15 mm); testes de simetria de componentes preservados. CI e inspeção visual pendentes.

## Etapa 20 — cel shading
Ramo de materiais de personagem com três níveis difusos (0, 0.48, 1), limiares 0.32/0.72, transições estreitas antialias via fwidth, normal orientada à câmera e brilho especular estilizado. Mesma implementação OpenGL/WebGL2; cenário e geometria inalterados. Sem passes ou texturas adicionais. Validação CI e visual pendentes; normais derivadas por triângulo podem evidenciar facetas.

## Etapa 21 — contornos e detalhes internos
Escurecimento de bordas por ângulo normal/visão (limiares 0.10–0.23), com intensidade distinta para pele e demais materiais, preservando impressões. Quatro vincos afilados projetados na frente da camisa, 12 vértices adicionais. Mesmo shader em desktop e web, sem passes adicionais. Trata-se de contorno interno por incidência, não de outline externo de espessura constante; normais por face podem gerar facetas. CI e inspeção visual pendentes.

### Refinamento de caimento após etapa 21
Short com folga radial de 18–36 mm, sem modulação muscular, barra aberta com retorno interno e cós ampliado. Camisa com folga variável de até 60 mm lateral, mangas mais soltas e projeção de estampas compartilhando o perfil da camisa. Mantidos comprimento e anatomia. 96 vértices a menos por perna do short. Teste de folga e contagem atualizado; CI e inspeção visual pendentes.

### Iluminação dedicada do Character Lab
Luz principal superior frontal, preenchimento lateral frio, rebote traseiro quente e recorte suave. Cel shading preservado; pedestal recebe material 20 com iluminação difusa própria, sem contorno. Ramo exclusivo dos materiais de laboratório, sem novos passes ou texturas. Teste de identificação do pedestal; CI e revisão visual pendentes. Sem sombras projetadas adicionais.

### Ajuste da inserção do short no quadril
Dois anéis superiores das pernas afunilados em profundidade e largura, com centros deslocados para dentro; anel terminal embutido no envelope elíptico do quadril. Barras e comprimento inalterados. Teste de contenção superior e transição lateral; sem aumento de vértices. CI e revisão visual pendentes.

### Refinamento de cintura e comprimento
Folga lateral da camisa na cintura reduzida de 60 para 24 mm por lado; profundidade adicional de 42 para 20 mm. Folga do quadril reduzida de 26 para 12 mm e cós mais discreto. Inserções superiores reajustadas. Barra do short 45 mm mais baixa, com transição gradual nos anéis seguintes; abertura e anatomia preservadas. Testes de comprimento, folga e inserção atualizados. CI e inspeção visual pendentes.

### Reconstrução anatômica da junção pélvica
Substituição do quadril fechado e sobreposto por superfície aberta com perímetro compartilhado com os dois ramos do short. Raízes das pernas convergem para costura central e arco externo do quadril; removidos tampões e cós volumoso separado. Comprimento e abertura inferior mantidos. Teste de coincidência da junção e simetria; CI e inspeção visual pendentes.

## Etapa 22 — biotipos e altura
Três biotipos (atlético esguio padrão, longilíneo, robusto) e alturas nominais 1,70/1,80/1,90 m. Transformação conjunta da malha do jogador e uniforme, suavizada na transição do pescoço; pedestal intacto. Desktop N/M e seletores web, slots WASM 6/7. Teste de nove combinações e limites. Sem alteração da jogabilidade, sem persistência ou rigging. CI e inspeção visual pendentes.

## Etapa 23 — LOD e preparação para rigging
Modelo independente do pedestal, três níveis de detalhe por remoção seletiva de acessórios e substituição de chuteiras; LOD distante simplifica face e cabelo. Seletor de distância 12/25 m disponível para futura integração. Character Lab mantém Full. Esqueleto de repouso de 17 articulações com hierarquia; sem pesos, skinning ou animação. Testes de contagem decrescente, limiares e hierarquia. CI e inspeção visual pendentes; LOD ainda não ligado às partidas.

## Etapa 24 — integração estática
Desktop e WASM usam modelos de personagem em cache por função e LOD, sem pedestal, com transformação por posição/direção e cores de equipe. LOD usa profundidade da câmera (clip W), não distância euclidiana. Buffer dedicado de 340000 vértices; indicadores, bola e física preservados. Pose estática substitui animação provisória de caixas; rigging futuro. Teste de orçamento e materiais; CI, FPS e revisão visual pendentes.
