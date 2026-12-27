# Rigging e animações — 36 etapas

01 Animation Lab (implementado); 02 expansão do rig (25 articulações, implementado); 03 transformações hierárquicas; 04 quaternions; 05 limites; 06 associação vértices; 07 pesos; 08 GPU skinning; 09 deformação; 10 clipes; 11 keyframes; 12 reprodução; 13 estados; 14 blending; 15 idle; 16 caminhada; 17 corrida; 18 sprint; 19 frenagem; 20 lateral e ré; 21 IK dois ossos; 22 foot IK; 23 foot locking; 24 pelve; 25 drible; 26 domínio; 27 passes; 28 chutes; 29 desarmes; 30 goleiro; 31 disputas; 32 orientação; 33 reações; 34 animation LOD; 35 otimização; 36 integração.

F10 desktop, S alterna esqueleto/modelo; menu web Animation Lab. Esqueleto em repouso, mãos e pés expandidos; sem skinning, sem overlay através da malha. CI pendente.

03 e 04 implementadas: matrizes locais/globais, FK, quaternions normalizados, composição e NLERP pelo arco curto. Pose diagnóstica interpolável no esqueleto (setas desktop, slider web). Modelo continua em repouso até skinning. CI pendente.

05 implementada: limites locais por componente do quaternion (tangente do semiângulo), flexão sagital de joelhos/cotovelos, restrições aproximadas para demais articulações, raiz livre. Aplicados antes da FK; testes de hiperextensão, normalização e equivalência de sinais. Não são limites clínicos nem solver swing-twist; calibração visual futura. CI pendente.

06–08 implementadas no Animation Lab: pesos espaciais de até duas influências, paleta global vezes inversa de bind, skinning linear no vertex shader OpenGL/WebGL2. 09 inicial: transições smoothstep compartilhadas por pele e roupa; sem corretivos de volume, colisão de tecido ou revisão visual. UV reaproveitado somente no modelo animado, sem alterar Vertex ou partidas. Modelo e esqueleto alternáveis, sem overlay. CI pendente.

Correção 09: pesos por região de origem da geometria, lado explícito dos membros, cintura fixa na pelve, transições contínuas dentro de cada cadeia. Validação visual pendente.

10–11: formato interno AnimationClip/AnimationKey, tempo em segundos, poses locais completas, deslocamento da raiz, validação da ordem temporal, busca binária do intervalo, NLERP e interpolação linear da raiz. Animation Lab usa clipe diagnóstico de 1 segundo com 3 chaves, slider/setas existentes. Reprodução automática e looping ficam na etapa 12. CI pendente.

12–13: AnimationPlayer compartilhado desktop/WASM, play/pause/stop, seek, passo 1/60 s, velocidade .25–2, loop, estados de reprodução. AnimationStateMachine inicial Idle/Walk/Run/Sprint/Action por velocidade e intenção, testada por unidade, ainda sem clipes de locomoção nem integração com partida. Blending etapa 14. CI pendente.

14: blending local NLERP e raiz linear, crossfade de 0,3 s a partir da pose exibida, inclusive interrupções. Animation Lab alterna diagnóstico/repouso estático (X desktop, seletor web). Sem integração com locomoção. CI anterior falhou por timeout de inicialização WebGL desktop; causa não confirmada. Novo CI pendente.

15: Idle de 4 segundos, 9 keyframes, respiração simulada por coluna/tórax, oscilação lateral superior, cabeça e braços discretos. Raiz e cadeia inferior fixas para preservar contato dos pés; transferência real de apoio e IK ficam para etapas posteriores. Clipe selecionável no Animation Lab (X desktop, seletor web com duração de 4 s), crossfade existente. CI da correção 9aa2da5 aprovado; novo CI pendente.

16: Walk in-place, ciclo de 1,2 s, 9 keyframes, alternância bilateral, flexão de joelhos/tornozelos, contrabalanço dos braços, rotação da pelve e oscilação vertical. Seleção no Animation Lab desktop/web e crossfade existente. Contato exato dos pés, sincronização com velocidade e integração em partida ficam para etapas posteriores. CI da etapa 15 aprovado; novo CI pendente.

17: Run in-place, ciclo de 0,8 s, 9 keyframes, recuperação com flexão acentuada dos joelhos, braços flexionados, inclinação anterior do tronco, rotação alternada e elevação da raiz para simular fase aérea. Seleção desktop/web e crossfade. Contato físico dos pés e integração na partida pendentes. CI novo pendente.

18: Sprint in-place, ciclo de 0,64 s, 9 keyframes, maior cadência, flexão de recuperação, extensão no impulso, inclinação anterior, contrabalanço dos braços e elevação da raiz. Seleção desktop/web e crossfade existente. Contato físico dos pés e integração em partida pendentes. CI anterior ainda em execução na consulta; novo CI pendente.

19: Brake finito de 1 s, 7 keyframes, alcance, absorção, recolhimento e recuperação até a pose inicial de Idle. Metadado cyclic impede repetição mesmo com loop habilitado; mantém pose final. Seleção desktop/web e crossfade existente. Sem desaceleração física ou retorno automático ao clipe Idle. CI da etapa 18 aprovado; novo CI pendente.

20: Strafe esquerdo/direito espelhados (1 s, 9 keys), recuo (1,2 s, 9 keys), postura defensiva baixa, orientação frontal preservada. Registro central de 10 clipes compartilhado desktop/WASM. Testes de fechamento, simetria e alternância. In-place; seleção por velocidade/direção e contato preciso dos pés pendentes. CI anterior em execução na consulta; novo CI pendente.

21: Solver geométrico de dois segmentos, alvo e polo em coordenadas comuns, alcance limitado, tratamento de alvo coincidente/polo colinear e comprimento inválido. Testes de comprimento e alcance. Ainda não converte solução em rotações locais nem aplica limites articulares; integração no Foot IK posterior. Corrigida colisão de nome back nos testes da etapa 20 que impedia compilação Linux/Windows. Novo CI pendente.

Refinamento 20: pé de apoio do Strafe recolhido sob o tronco, abertura lateral inicial do quadril reduzida de tangente de meio ângulo 0,12 para 0,015; recuperação final mais fechada. Espelhamento, perna condutora, duração e demais clipes preservados. Teste bilateral da posição inicial do tornozelo. Validação visual pendente.

22–23: Foot IK converte solução geométrica em rotações locais de quadril/joelho/tornozelo com limites e rejeição de correções que pioram o alvo. FootLock guarda âncora durante contato e libera na fase aérea. Animation Lab aplica âncoras determinísticas por fase em solo plano, sem estado persistente para permitir seek; crossfade não recebe IK. Contato aproximado por fase, sem terreno real, transformação mundial, compensação de deslocamento ou ajuste de pelve. Strafe original preservado nos keyframes. Testes adicionados; CI e validação visual pendentes.

Refinamento Strafe: abertura inicial simétrica (0,015 de tangente de meio ângulo em ambos quadris), deslocamento lateral da raiz até 19 cm, inclinação lateral do tronco proporcional, recolhimento da perna de apoio. Âncoras iniciais de ambos os pés no Foot IK. Ciclo in-place retorna à origem; deslocamento mundial contínuo e validação visual pendentes.

Correção 22–23: folga da sola estimada por amostras de calcanhar/ponta e articulação do dedo, correção vertical somente quando necessário, sem nivelar tornozelo na fase aérea. Ancoragem local reduzida a 25% com entrada/saída gradual e fase de apoio menor para corrida/caminhada. Não garante contato exato sob limites articulares; validação visual pendente.

24: Compensação vertical da pelve antes do Foot IK, elevação limitada a 4,5 cm para penetração estimada e descida até 3,5 cm ponderada pelo apoio, sem baixar na fase aérea nem sacrificar a folga do outro pé. Solo plano, ajuste determinístico, sem filtro temporal ou terreno real. 25: Dribble in-place de 1 s, 9 keyframes, passos curtos alternados, apresentação medial do pé, tronco inclinado e braços equilibrados. Catálogo desktop/WASM de 11 clipes; sem sincronização com bola física ou integração na partida. Testes adicionados. CI da correção anterior aprovado; novo CI pendente.

26: Recepção com face interna do pé esquerdo/direito, clipes não cíclicos de 1 s e 7 keys, marcador de contato em 0,32 s, recolhimento para amortecimento e retorno à pose Idle. Catálogo de 13 clipes. Sem IK de ação para preservar a trajetória autoral; sem sincronização física, escolha automática do pé ou retorno automático ao Idle. CI anterior aprovado, novo CI e validação visual pendentes.

27–28: Passe de face interna bilateral (1 s, contato previsto 0,40 s) e chute de peito do pé bilateral (1,2 s, contato previsto 0,48 s), 7 keys por clipe, preparação, transferência de peso, extensão e follow-through, retorno à pose Idle. Catálogo 17 clipes; sem IK de ação, sincronização física, potência real ou integração em partida. Testes de fases, finalização e catálogo. CI anterior aprovado; novo CI e validação visual pendentes.

Refinamento 27–28: passe bilateral com rotação externa progressiva de quadril, tornozelo e pelve, normal medial orientada para +X no contato. Power Shot bilateral separado, 1,4 s, 7 keys, contato previsto 0,54 s, maior flexão preparatória do joelho, rotação da pelve e extensão final. Catálogo 19 clipes. Chute comum preservado. Sem sincronização física ou validação visual; CI anterior aprovado, novo pendente.

29: Desarme em pé e carrinho bilaterais, clipes finitos de 0,9 e 1,6 s, 7 keys, contato previsto em 0,30 e 0,55 s, extensão da perna, abaixamento da pelve e recuperação. Catálogo 23 clipes. Sem colisão física, deslocamento mundial, IK de ação ou validação visual; contato com solo do carrinho requer refinamento. CI anterior ainda em execução no início da alteração; novo CI pendente.

30: Sete clipes de goleiro: preparação cíclica (2 s), deslocamento lateral bilateral (1 s), defesa baixa e alta (1,2 s), mergulho bilateral (1,6 s). Retorno à postura defensiva, catálogo 30 clipes. Animações in-place, sem contato físico da bola, IK de mãos, colisão com solo ou integração na partida. Testes de catálogo, reprodução e deslocamento da raiz. CI da etapa 29 aprovado; novo CI e validação visual pendentes.

31–32: Proteção de bola bilateral cíclica (1,2 s), disputa de ombro bilateral (1 s), absorção lateral bilateral (0,8 s). Orientação corporal por direção horizontal local, distribuída entre pelve, coluna, tórax, pescoço e cabeça com limites articulares e peso de aplicação; dois clipes demonstrativos (1 s). Catálogo 38 clipes. Sem seleção por adversário/bola real, colisão, sincronização entre atores ou compensação de pés durante rotação; não aplicar repetidamente sobre pose já orientada. CI anterior em execução na consulta; novo CI e validação visual pendentes.

Refinamento 30: sete clipes reescritos com 13 keys, trajetórias independentes por ação, alternância de apoio no shuffle, preparação e aterrissagem na defesa alta, flexão assimétrica na baixa, impulso, extensão lateral e recolhimento no mergulho. Mantidos IDs e durações. Corrigida declaração duplicada head nos testes 31–32. Sem IK de mãos/pés ou colisão de solo; validação visual e CI pendentes.

Animation Lab: bola demonstrativa de raio 11 cm em condução, recepção, passes, chutes, desarmes, defesas e proteção/disputa. Trajetória determinística pela timeline, contato estimado por FK, bola separada do skinning, desktop e web, também no esqueleto. Não altera física da partida; sem colisão/IK real. Testes de visibilidade, altura e trajetória adicionados; CI e visual pendentes.

Refinamento goleiro: alvo independente da bola compartilhado entre render e pose, alcance bilateral por CCD limitado em ombro/cotovelo/punho, aproximação progressiva e recolhimento. Defesa baixa, alta e mergulhos. Teste de redução de erro de contato; sem garantia de contato exato em alvos fora do alcance, sem física de preensão. CI e visual pendentes.

33: Seis clipes de reação bilaterais: desequilíbrio lateral (0,8 s), tropeço (1,2 s), queda lateral e recuperação (2 s). Nove keys por clipe, resposta assimétrica dos membros e retorno à pose Idle. Catálogo 44 clipes. Sem ragdoll, colisão com solo, seleção por impacto real ou integração na partida. CI anterior em execução; novo CI e visual pendentes.

34–35: política Animation LOD Full (<12 m ou prioridade), Medium (12–25 m, 30 Hz), Far (>=25 m, 15 Hz), amostragem reduzida sem IK para atores distantes, pose final preservada e blending em qualidade plena. API pose_for_distance preparada para integração 36; Animation Lab continua exato. Cache de pose por clipe/tempo/blending, cache de geometria WASM para bola e esqueleto, término antecipado do CCD a 5 mm. Testes de cache e LOD adicionados. CI anterior aprovado; novo CI pendente. Sem benchmark de FPS ou integração dos atores de partida.

36 (integração inicial): modelos de partida com pesos anatômicos e skinning CPU no fluxo de vértices compartilhado desktop/web. Pose por velocidade e fase de passada interpolada, chute visual pelo relógio existente, goleiro parado em preparação, LOD por profundidade e prioridade do ativo. Raiz horizontal removida para preservar simulação. Corrigida redeclaração lodValid do CI 34–35. Ainda pendentes eventos específicos de passe/desarme/defesa/reação, blending persistente por ator, IK em partida, cache por ator e benchmark. CI e visual pendentes.

36.1–36.2: estado visual por ID de jogador, blending de 180 ms pelo relógio de simulação, idle animado por tempo, âncoras de pés em coordenadas de mundo com conversão local, suporte por fase, compensação da pelve e correção final de altura. IK somente Full/prioritário, reset em salto de posição/tempo e troca de clipe. Sem alteração física. CI 36 aprovado; novos testes e validação visual pendentes. Sem garantia de contato exato ou benchmark; transições de direção específicas ainda pendentes.

36.3: eventos visuais por jogador no lançamento e aquisição, passe/chute/chute forte/recepção bilaterais, lob usa clipe forte provisório, condução por posse. Contato visual começa no evento físico e segue recuperação por 72 ticks, sem atrasar ou alterar a física. Sem preparação anterior ao contato ou IK de contato real. CI 36.1–36.2 aprovado; novo CI pendente.

36.4: eventos visuais de desarme humano e IA em duelo/equipe, incluindo tentativa expirada; seleção bilateral por posição da bola e carrinho visual a partir de 4,5 m/s. Recuperação de 72 ticks, prioridade sobre recepção no duelo, sem alterar alcance, cooldown, colisão ou deslocamento físico. Chute imediato pode substituir desarme. Corrigidos namespaces dos testes 36.3 que falharam no CI. Novo CI e visual pendentes; sem física específica de carrinho ou preparação pré-contato.

36.5: eventos de defesa em aquisição rápida pelo goleiro, baixa/alta/mergulho bilateral por altura e deslocamento lateral; shuffle por velocidade lateral, Hand IK Full com alvo da bola real em coordenadas locais e alcance limitado. Mantida física de aquisição existente, sem expansão do alcance, salto físico ou preensão. CI 36.4 aprovado; novo CI e visual pendentes.

36.6: proteção visual contínua enquanto comando e posse ativos; contatos reais de Duel::separate (duelo/equipe) classificam ombro, absorção, desequilíbrio, tropeço e queda por velocidade relativa normal, lado pelo adversário. Eventos existentes têm prioridade, sem reiniciar reação ativa. Recuperação visual comprimida em 72 ticks, sem alteração física ou ragdoll. CI 36.5 aprovado; novo CI e visual pendentes.

36.7: GPU skinning inicial em partida, lotes por ator com paleta em espaço de mundo, shaders de cor e sombra desktop/WebGL2, exportações WASM de intervalos e paletas. Caminho CPU preservado fora do modo GPU. Malhas ainda copiadas e enviadas a cada frame; buffers residentes e benchmark pendentes. CI 36.6 em execução no início; novo CI pendente.

36.8 (inicial): corrigida ausência das três exportações WASM de GPU skinning, causa provável dos timeouts desktop/mobile do CI 111. Cache de VBO estático por equipe, função e LOD (12 variantes), reutilizado em cor e sombras; diagnóstico web de lotes e malhas residentes. Fluxo dinâmico ainda envia geometria completa, portanto redução de transferências ainda pendente. Sem benchmark ou validação local; CI novo pendente.

36.9 (inicial): seleção compartilhada de locomoção por componentes de velocidade, strafe bilateral e backward em partida, blending na entrada de proteção e reações, correção de altura da sola também em LOD reduzido durante locomoção. Testes nativos de seleção e altura e smoke browser exigindo lotes GPU e cache residente. CI 112 aprovado antes da mudança; novo CI pendente. Validação visual humana, contatos precisos, redução de transferências e benchmarks ainda pendentes; não declarar ciclo concluído.

36.10–36.12 (incremento inicial): malhas GPU por equipe/função/LOD residentes também no CPU, fluxo dinâmico compacto sem vértices dos atores GPU; desktop e WASM usam ponteiros de malha separados. Alvo da bola interpolado para todos os atores, recuperação de ações de bola em tempo autoral e IK de contato limitado por alcance, fase e solo, preservando orientação autoral do tornozelo. Preparação pré-evento, duração dos eventos físicos, apoio durante ações, benchmarks e validação visual ainda pendentes. CI novo pendente.

36.13–36.15 (incremento inicial): goleiro usa alvo autoral do laboratório como fallback e mistura alvo real por alcance e fase, com IK bilateral; estado visual retém recuperação após expiração do evento físico; frenagem autoral selecionada por desaceleração, com cancelamento por aceleração ou ação e apoio lateral alinhado à fase do laboratório. Preparação anterior ao evento físico, calibração de frenagem, contato exato e validação visual permanecem pendentes. CI 114 aprovado antes da alteração; novo CI pendente.

36.16–36.18 (incremento inicial): reações de disputa usam segundos autorais a partir do relógio de colisão existente, sem compressão de duração; recuperação persistente já existente. Âncoras de apoio preservadas entre clipes de locomoção e influência reduzida perto do limite de alcance; crossfade usa amostragem plena. Cache por ator para amostras quantizadas Medium/Far, inclusive idle, com testes de reutilização e tempo autoral. Sem solver de contato entre dois corpos, garantia de ausência de deslizamento ou benchmark; validação visual e CI novo pendentes. CI 115 aprovado antes da alteração.

### 36.21–36.30 — Cartoon R5.1 (primeira integração)
- Extração offline da geometria base das 31 malhas do GLB incorporado ao HTML fornecido; somente dados geométricos, cores e pesos convertidos são compilados, sem clipes nem esqueleto externo em runtime.
- Conversão frente +Z para +X, lado +X para +Z com inversão de winding, ajuste por diferença de âncoras anatômicas e adaptação dos pesos de 30 para 25 articulações (twist/clavícula colapsados; dedos e polegares do rig próprio).
- LOD Full 30.150, Medium 14.106, Far 7.899 vértices expandidos. Redução por agrupamento espacial e remoção de detalhes distantes.
- Materiais aproximados com cores de vértice, iluminação bake e camisa recolorível. UV/texturas de imagem, morphs, contornos e personalização Cartoon não integrados; luvas são diferenciação cromática, não nova geometria.
- Seletor nos laboratórios Web e F8 no desktop; mesma seleção na partida e caches GPU separados por modelo, equipe, função e LOD. Procedural continua padrão.
- Testes de contagem, pesos, repouso, 44 clipes em três amostras e integração de lote GPU adicionados. CI 116 anterior aprovado; novo CI, inspeção visual, qualidade das deformações, contato exato e medição de desempenho pendentes.
