# Computação Gráfica e Visualização I (INF01047) - INF/UFRGS

DESCRIÇÂO:

O projeto consiste no desenvolvimento de um jogo 3D inspirado em PEAK, utilizando C++ e OpenGL. O jogador controla um personagem, podendo alternar entre a visão em primeira e terceira pessoa, podendo andar, correr, pular, escalar e realizar um impulso durante o salto. O objetivo do jogo é alcançar o topo da montanha, utilizando os recursos encontrados pelo caminho para administrar a capacidade de escalada do personagem.

Para a iluminação, foi utilizado o modelo de Blinn-Phong, com o Sol representado por uma fonte de luz direcional. A curva de Bézier foi implementada como o elemento do vento que o ocorre de tempo em tempo.
As funcionalidades extras foram a HUD, utilizando de imagens e manipulação de formas e desenhos para gerar a barra de estamina e a interface da mochila, e também as sprites de itens que também acrescentaram ao resultado final da interface, podendo identificar os objetos coletados.



CONTRIBUIÇÕES:

André: Ficou responsável principalmente pela construção visual do cenário. Desenvolveu os modelos de rochas, caixas e palmeiras, além de trabalhar na criação do mar e na configuração da iluminação. Também realizou a aplicação das texturas nos objetos e implementou o sistema de colisão entre o personagem e as rochas e caixas.

Lucas: Ficou responsável pela parte de movimentação, criação da HUD, implementação de objetos de interação e suas particularidades, além de importações de objetos 3D gratuitos (disponibilizados na internet) e imagens utilizadas nas interfaces e sprites de itens.

IA:

Durante o desenvolvimento, foi utilizado o Claude no auxilio de algumas implementações, sendo mais necessario envolvendo cálculos matemáticos de transformações geométricas e detecção de colisões. Também auxiliou na definição das posições dos vértices de rochas e de outros objetos com geometrias mais complexas. Na parte de HUD foi essencial, simplificando ou fazendo por si algumas das intefaces.

ATALHOS DO TECLADO:

- W/A/S/D: Movimentação para frente, esquerda, trás e direita, considerando a direção da câmera.
- Shift esquerdo: Corre enquanto estiver no chão e possuir estamina.
- Espaço: Pula.
- Shift esquerdo (no ar): Executa um dash.
- Botão esquerdo do mouse (segurar): Escala.
- Botão direito do mouse: Consome o item selecionado.
- F: Pega um item do chão.
- G: Solta o item que está na mão ou na mochila, caso a mão esteja vazia.
- C: Alterna entre primeira e terceira pessoa.
- ESC: Pausa ou retoma o jogo.
- 1/2: Itens carregados pelo personagem.
- 3: Mochila carregada pelo personagem.

IMAGENS DO FUNCIONAMENTO DA APLICAÇÃO:
![alt text](/images/imagem_inicio.png)
![alt text](/images/imagem_fim.png)


