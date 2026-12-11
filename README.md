# Computação Gráfica e Visualização I (INF01047) - INF/UFRGS


DESCRIÇÂO :

Esse projeto representa um jogo 3D de escalada baseado em PEAK, feito em C++ com OpenGL, GLFW e GLAD. O jogador controla um personagem em primeira pessoa ou em terceira pessoa. O persongem controlado é capaz de correr, pular, escalar, dar um impulso no ar e andar. O objetivo principal do jogo é chegar até o topo da montanha, usando os recursos espalhados pelo mapa como meios para gerenciar a sua capacidade de escalada. O cenário e objetos são compostos por malhas carregadas de arquivos OBJ (personagem, mãos, mochila, consumíveis) ou são geradas por código de maneira procedural (rochas e caixas), cujas malhas são instanciadas pelo ambiente virtual, que,  após passarem por transformações de matrizes de modelagem, se tornam as grandes paredes ou estruturas que formam o a principal parte do cenário do jogo. A iluminação usa o modelo de Blinn-Phong com o Sol como luz direcional e sombras por shadow mapping. Os materiais usam texturas mapeadas por projeção triplanar em coordenadas de mundo, para não esticar ou ter deformidades na projeção da textura, e o céu com nuvens é realizado de forma procedural no código. Por fim, as rajadas de vento a cada 50 segundos têm intensidade controlada por uma curva de Bezier e direção aleatória. Elas empurram o personagem no chão, no ar e na parede e têm intensidade e direção controladas por  polinômios da curva de Bezier, com 4 pontos de controle. 

CONTRIBUIÇÔES :

André : Principal responsável por definir o cenário do jogo, como a modelagem de rochas, caixas, palmeiras, o mar e a iluminação. Além disso, também foi o responsável por adicionar a textura desses objetos e por adicionar um sistema de colisão entre o personagem e as rochas/caixas. 

IA :

A dupla fez o uso do Claude para a síntese de códigos responsáveis por realizar cálculos complexos matemáticos de transformações geométricas e de checagem de colisões. Além disso a IA também ajudou para definir a posição dos vértices dos modelos de rochas ou objetos com geometrias complexas. A IA foi útil em realizar trabalhos mecânicos e puramente matemáticos, porém não foi útil no posicionamento dos objetos pelo espaço virtual e na definição de alguns modelos de iluminação ou textura. 

ATALHOS DO TECLADO:

W/A/S/D - Movimentos para a frente, esquerda, trás e direita relativo à câmera
Shift esquerdo - Corre no chão enquanto tem estamina
Espaço - Pula
Shift esquerdo (no ar) - Dash no ar
Segurar botão esquerdo do mouse - Escalada
Botão direito do mouse - Consome o item
F - Pega um item do chão
G - Solta um item da mão ou mochila, caso a mão esteja vazia
C- Alterna entre primeira e terceira pessoa
ESC - Pausa e retoma






