#ifndef CHARACTER_H
#define CHARACTER_H

#include <GLFW/glfw3.h>
#include <cmath>

#include "health.h"

#define DASH_MOMENTUM 14.0f
#define GRAVITY -23.0f

class Player
{
public:
  float posX, posY, posZ;

  float velocidade;
  float velocidadeCorrida;
  float velocidadeY;

  float ultimaVelX;
  float ultimaVelZ;

  float custoCorrida; 
  float custoDash;    
  float custoEscalada;
  float regenEstamina;
  float delayRegen;   
  float tempoParado;   

  float velocidadeDash; 
  float subidaDash;     
  float duracaoDash;    
  float tempoDash;      
  bool dashUsado;       
  bool shiftAnterior;   

  bool isNoChao;
  bool tocandoParede;
  bool escalando;

  float velocidadeEscalada;        
  float velocidadeEscaladaLateral; 

  float impulsoX;
  float impulsoZ;

  float paredeNX;
  float paredeNZ;

  float gravidade;
  float forcaPulo;
  float velocidadeAr;
  float alturaChao;

  Player(float startX = 0.0f, float startY = 0.0f, float startZ = 0.0f)
      : posX(startX), posY(startY), posZ(startZ),
        velocidade(8.0f),
        velocidadeCorrida(12.0f),
        velocidadeY(0.0f),
        custoCorrida(35.0f), custoDash(25.0f), custoEscalada(15.0f),
        regenEstamina(15.0f), delayRegen(0.5f), tempoParado(0.0f),
        velocidadeDash(18.0f), subidaDash(5.0f), duracaoDash(0.25f), tempoDash(0.0f),
        dashUsado(false), shiftAnterior(false),
        isNoChao(true), tocandoParede(false), escalando(false),
        velocidadeEscalada(5.0f), velocidadeEscaladaLateral(4.0f),
        impulsoX(0.0f), impulsoZ(0.0f),
        ultimaVelX(0.0f), ultimaVelZ(0.0f),
        paredeNX(0.0f), paredeNZ(1.0f),
        gravidade(GRAVITY), forcaPulo(10.0f),
        velocidadeAr(8.0f),
        alturaChao(0.0f)
  {
  }

  void pular(float dirX, float dirZ, float velocidadeAtual)
  {
    if (isNoChao)
    {
      velocidadeY = forcaPulo;
      isNoChao = false;
      velocidadeAr = velocidadeAtual; 

      float mag = sqrt(dirX * dirX + dirZ * dirZ);
      if (mag > 0.0001f)
      {
        dirX /= mag;
        dirZ /= mag;
        impulsoX = dirX * velocidadeAtual;
        impulsoZ = dirZ * velocidadeAtual;
      }
      else
      {
        impulsoX = 0.0f;
        impulsoZ = 0.0f;
      }
    }
  }

  void atualizarFisica(float deltaT)
  {
    if (tempoDash > 0.0f)
      tempoDash -= deltaT;

    if (escalando)
    {
      velocidadeY = 0.0f;
      return; 
    }

    velocidadeY += gravidade * deltaT;
    posY += velocidadeY * deltaT;

    if (!isNoChao)
    {
      posX += impulsoX * deltaT;
      posZ += impulsoZ * deltaT;
    }

    if (posY <= alturaChao)
    {
      posY = alturaChao;
      velocidadeY = 0.0f;
      isNoChao = true;

      impulsoX = 0.0f;
      impulsoZ = 0.0f;
    }
  }

  // faz o vento no jogo ---- (windX, windZ) = direção * força, com módulo de 0 a 1
  void aplicarVento(float windX, float windZ, float deltaT)
  {
    if (windX * windX + windZ * windZ < 1e-6f)
      return;

    if (escalando)
    {
      // tangente da parede (mesma convenção usada em processaInput)
      float dirX = paredeNZ, dirZ = -paredeNX;
      float lateral = windX * dirX + windZ * dirZ;           // empurrão para os lados
      float longe = windX * paredeNX + windZ * paredeNZ;     // > 0: sopra para longe da parede

      posX += dirX * lateral * 3.0f * deltaT;
      posZ += dirZ * lateral * 3.0f * deltaT;
      if (longe > 0.0f)
      {
        posY -= longe * 2.5f * deltaT;                       // perde a pegada e escorrega
        if (posY < alturaChao)
          posY = alturaChao;
      }
    }
    else if (isNoChao)
    {
      posX += windX * 3.5f * deltaT;
      posZ += windZ * 3.5f * deltaT;
    }
    else
    {
      impulsoX += windX * 12.0f * deltaT;                    // no ar: acelera a deriva
      impulsoZ += windZ * 12.0f * deltaT;
    }
  }

  void iniciarQueda()
  {
    if (isNoChao)
    {
      isNoChao = false;
      impulsoX = ultimaVelX;
      impulsoZ = ultimaVelZ;

      float v = sqrt(ultimaVelX * ultimaVelX + ultimaVelZ * ultimaVelZ);
      velocidadeAr = (v > 0.0001f) ? v : velocidade;
    }
  }

  void processaInput(GLFWwindow *window, float cameraTheta, float cameraPhi, float deltaT, Health &vida)
  {
    if (tocandoParede && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS &&
        vida.estaminaDisponivel() > 0.0f)
    {
      escalando = true;
      tempoParado = 0.0f;
      dashUsado = false;
      tempoDash = 0.0f;
      shiftAnterior = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
      vida.gastarEstamina(custoEscalada * deltaT);
      isNoChao = false;
      impulsoX = 0.0f;
      impulsoZ = 0.0f;
      ultimaVelX = 0.0f;
      ultimaVelZ = 0.0f;
      velocidadeY = 0.0f;
      velocidadeAr = velocidade; 

      float frenteX = -paredeNX;
      float frenteZ = -paredeNZ;
      float direitaX = -frenteZ;
      float direitaZ = frenteX;

      float lateral = 0.0f;
      float vertical = 0.0f;
      if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        lateral += 1.0f;
      if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        lateral -= 1.0f;
      if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        vertical += 1.0f;
      if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        vertical -= 1.0f;

      float mag = sqrt(lateral * lateral + vertical * vertical);
      if (mag > 1.0f)
      {
        lateral /= mag;
        vertical /= mag;
      }

      
      posX += direitaX * lateral * velocidadeEscaladaLateral * deltaT;
      posZ += direitaZ * lateral * velocidadeEscaladaLateral * deltaT;
      posY += vertical * velocidadeEscalada * deltaT;


      if (posY < alturaChao)
        posY = alturaChao;

      return;
    }
    else
    {
      escalando = false;
    }

    float frenteX = sin(cameraTheta);
    float frenteZ = cos(cameraTheta);

    float direitaX = -cos(cameraTheta);
    float direitaZ = sin(cameraTheta);

    float dirX = 0.0f;
    float dirZ = 0.0f;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    {
      dirX += frenteX;
      dirZ += frenteZ;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    {
      dirX -= frenteX;
      dirZ -= frenteZ;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    {
      dirX += direitaX;
      dirZ += direitaZ;
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    {
      dirX -= direitaX;
      dirZ -= direitaZ;
    }

    float velocidadeAtual = velocidade;
    bool temInput = (dirX != 0.0f || dirZ != 0.0f);
    bool correndo = false;
    if (isNoChao && temInput && glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS &&
        vida.estaminaDisponivel() > 0.0f)
    {
      velocidadeAtual = velocidadeCorrida;
      vida.gastarEstamina(custoCorrida * deltaT);
      correndo = true;
    }

    bool pulou = false;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && isNoChao)
    {
      pular(dirX, dirZ, velocidadeAtual);
      pulou = true;
    }

    if (isNoChao)
      dashUsado = false;

    bool shiftAgora = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
    bool dashou = false;
    if (!isNoChao && !pulou && !dashUsado && shiftAgora && !shiftAnterior &&
        vida.estaminaDisponivel() >= custoDash)
    {
      float hx = sin(cameraTheta), hz = cos(cameraTheta);
      float vy = sin(cameraPhi);
      float ch = cos(cameraPhi);

      impulsoX = hx * ch * velocidadeDash;
      impulsoZ = hz * ch * velocidadeDash;
      velocidadeAr = std::fmax(velocidade, velocidadeDash * ch);
      velocidadeY = subidaDash + vy * velocidadeDash;

      tempoDash = duracaoDash;
      dashUsado = true;
      dashou = true;
      vida.gastarEstamina(custoDash);
    }
    shiftAnterior = shiftAgora;

    if (!correndo && !dashou)
    {
      tempoParado += deltaT;
      if (tempoParado >= delayRegen)
        vida.recuperarEstamina(regenEstamina * deltaT);
    }
    else
    {
      tempoParado = 0.0f;
    }

    if (isNoChao)
    {
      float mag = sqrt(dirX * dirX + dirZ * dirZ);
      if (mag > 0.0001f)
      {
        dirX /= mag;
        dirZ /= mag;

        posX += dirX * velocidadeAtual * deltaT;
        posZ += dirZ * velocidadeAtual * deltaT;

        ultimaVelX = dirX * velocidadeAtual;
        ultimaVelZ = dirZ * velocidadeAtual;
      }
      else
      {
        ultimaVelX = 0.0f;
        ultimaVelZ = 0.0f;
      }
    }
    else
    {
      float mag = sqrt(dirX * dirX + dirZ * dirZ);
      if (mag > 0.0001f && tempoDash <= 0.0f)
      {
        dirX /= mag;
        dirZ /= mag;

        impulsoX = dirX * velocidadeAr;
        impulsoZ = dirZ * velocidadeAr;
      }
    }
  }
};

#endif // CHARACTER_H