 # Iluminação 0.1.6
Quatro refletores com atenuação por distância, cone e normal geométrica derivada por fragmento. Luz ambiente fria e luz quente, névoa existente. Sombras analíticas suaves no plano do campo para até dez jogadores e bola, projetadas a partir do refletor mais próximo; sem shadow maps, sem oclusão de edifícios, sem sombras múltiplas por refletor. Cores claras preservadas por heurística, não emissividade física. Mesma implementação GLSL em OpenGL e WebGL. Sem alteração da simulação. Custo de até quatro luzes por fragmento e onze testes de sombra no chão; desempenho em dispositivo real pendente. Coordenadas do shader correspondem ao Campo 01 padrão 40 x 24 m; generalização para outros estádios pendente.

## PC-first: shadow mapping
Desktop: four 2048² depth layers, each rendered from one floodlight every frame; 3x3 PCF, per-light occlusion, buildings and actors cast shadows. Web high quality: 1024² layers; auto/low retain analytic fallback. Framebuffer completeness fallback. No volumetric scattering or bloom yet. GPU cost and visual bias require hardware review.

## HDR e bloom
Desktop usa framebuffer RGBA16F com profundidade, extração de brilho acima de 1, blur gaussiano separável em meia resolução, composição e curva aproximada ACES com gamma. Web em qualidade alta usa o mesmo pipeline se EXT_color_buffer_float e framebuffer completo; fallback direto. Emissão dos refletores identificada por posição e cor do painel existente, não material emissivo genérico. Sem volumetria real nesta entrega; névoa anterior preservada. Sem medição de GPU física.

## Volumetria
Ray marching de 16 amostras por pixel na composição HDR, limitado pela profundidade da cena e pela altura da névoa. Quatro cones, atenuação e consulta aos mapas de sombra, densidade exponencial por altura. Desktop e Web alto com HDR e sombras disponíveis. Não há ainda densidade local vinculada às partículas; custo e banding pendentes de avaliação. Correção preventiva de ordem de inclusão de cmath no desktop após falha MSVC.

## SSAO
Oclusão ambiental em espaço de tela no passe de composição HDR: reconstrução de posição pelo depth buffer, normal geométrica por diferenças de profundidade com seleção do vizinho mais próximo, 16 amostras hemisféricas determinísticas, raio de 0,18 a 1 m, bias de 3,5 cm e redução máxima de 42%. Aplicada antes do bloom e da dispersão volumétrica; não altera a física. Desktop HDR e navegador alto compatível. Sem filtro temporal ou bilateral dedicado; não considera geometria fora da tela. Custo e aparência em GPU física pendentes.

## PBR metallic-roughness
No HDR, iluminação direta Cook–Torrance com distribuição GGX, geometria Smith-Schlick, Fresnel Schlick e difusão Lambert com conservação aproximada de energia. Parâmetros por camada de material, albedo convertido para linear, normal geométrica e direção de visão reconstruída pela matriz VP. Quatro refletores com PCF. Ambiente aproximado, sem IBL, mapas de normal, transparência ou reflexões de vidro; fallback LDR anterior. Uniformes e bola ainda usam Plain quando não têm material próprio. Valores iniciais precisam de ajuste visual.

## Color grading — Várzea noturna
Após ACES aproximado, balanço cromático por luminância com sombras frias e altas luzes quentes, saturação adaptativa (0,94–1,045), contraste suave e dessaturação discreta de altas luzes. Conversão final sRGB por função de transferência por partes. Sem vinheta, granulação ou aberração cromática para preservar legibilidade. Perfil fixo no HDR desktop e Web alto; fallback direto inalterado. Sem LUT externa, sem novos buffers ou passagens. Ajustes visuais em monitor físico pendentes.
