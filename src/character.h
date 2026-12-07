#ifndef CHARACTER_H
#define CHARACTER_H

#include <GLFW/glfw3.h>
#include <algorithm>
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

  // ================= QUEDA / DANO DE QUEDA / TROPEÇO =================
  // --- ajustes (mexa aqui para calibrar o "peso" da queda) ---
  float multiplicadorQueda = 1.3f;      // gravidade extra só quando está descendo (queda mais "pesada")
  float velocidadeTerminal = -55.0f;    // velocidade máxima de queda (m/s)
  float alturaSegura = 25.0f;           // altura mínima de queda para começar a dar dano (queda comum)
  float danoPorMetro = 3.5f;            // pontos de dano por metro ACIMA da altura mínima
  float limiarTropeco = 8.0f;           // queda a partir desta altura faz o personagem tropeçar
  float alturaQuicada = 3.0f;           // durante um tropeço, quedas menores que isto são só "quicadas" (não reiniciam o tropeço)
  float rampaAtrito = 2.0f;             // depois do tempo mínimo de atordoamento o atrito cresce nesta taxa (1/s), para o deslize sempre acabar
  float atritoTropeco = 0.3f;           // coef. de atrito do tropeço (menor = desliza mais longe)
  float restituicaoParede = 0.35f;      // quanto do momentum volta ao bater em parede (0 = para seco)
  float velImpactoParede = 10.0f;       // batida em parede acima disto (tropeçando) causa dano
  float fatorArremesso = 0.35f;         // fração da velocidade de impacto que vira arremesso horizontal
  float velocidadeArremessoMax = 30.0f; // limite da velocidade do arremesso (m/s)
  float ricochete = 0.22f;              // fração do impacto que vira quique vertical
  float impactoMinRicochete = 14.0f;    // impacto (m/s) mínimo para quicar
  float alturaArremessoForte = 35.0f;   // a partir desta queda ele é SEMPRE arremessado (mesmo caindo reto)
  float alturaGiro = 35.0f;             // a partir desta queda o corpo gira (cambalhota)
  float anguloOlhar = 0.0f;             // para onde ele olha (yaw da câmera); o jogo atualiza todo frame

  // giro visual do corpo ao tropeçar (o jogo aplica na matriz do personagem)
  float giro = 0.0f;                        // ângulo acumulado (rad) em torno do eixo perpendicular ao arremesso
  float giroVel = 0.0f;                     // velocidade angular (rad/s)
  float giroEixoX = 1.0f, giroEixoZ = 0.0f; // eixo horizontal do giro (mundo)
  float giroAmort = 1.0f;                   // amortecimento do giro (maior = para mais rápido)

  // --- estado (preenchido pelo jogo) ---
  bool emAr = false;                         // estava no ar no último frame
  float picoY = 0.0f;                        // ponto mais alto desde que saiu do chão
  float arX = 0.0f, arZ = 0.0f, arVY = 0.0f; // velocidade no último frame no ar
  float tempoVentoNoAr = 0.0f;               // tempo no ar sendo empurrado pelo vento
  float ultimaAlturaQueda = 0.0f;

  bool tropecando = false;
  float tropecoX = 0.0f, tropecoZ = 0.0f; // velocidade horizontal durante o tropeço (no chão)
  float tempoTropeco = 0.0f, tempoTropecoMin = 0.0f;

  // normal da superfície em que pisa (preenchida por ResolvePlayerRockCollisions)
  float chaoNX = 0.0f, chaoNY = 1.0f, chaoNZ = 0.0f;

  // velocidade que o vento dá ao jogador no chão (conservada se ele cair da borda)
  float ventoSoloX = 0.0f, ventoSoloZ = 0.0f;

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

    // Caindo: gravidade maior + velocidade terminal
    float g = gravidade;
    if (velocidadeY < 0.0f)
      g *= multiplicadorQueda;
    velocidadeY += g * deltaT;
    if (velocidadeY < velocidadeTerminal)
      velocidadeY = velocidadeTerminal;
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
    ventoSoloX = 0.0f;
    ventoSoloZ = 0.0f;
    if (windX * windX + windZ * windZ < 1e-6f)
      return;

    if (escalando)
    {
      // tangente da parede (mesma convenção usada em processaInput)
      float dirX = paredeNZ, dirZ = -paredeNX;
      float lateral = windX * dirX + windZ * dirZ;       // empurrão para os lados
      float longe = windX * paredeNX + windZ * paredeNZ; // > 0: sopra para longe da parede

      posX += dirX * lateral * 3.0f * deltaT;
      posZ += dirZ * lateral * 3.0f * deltaT;
      if (longe > 0.0f)
      {
        posY -= longe * 2.5f * deltaT; // perde a pegada e escorrega
        if (posY < alturaChao)
          posY = alturaChao;
      }
    }
    else if (isNoChao)
    {
      if (tropecando)
      {
        tropecoX += windX * 10.0f * deltaT; // o vento também empurra quem está rolando
        tropecoZ += windZ * 10.0f * deltaT;
      }
      else
      {
        posX += windX * 3.5f * deltaT;
        posZ += windZ * 3.5f * deltaT;
        ventoSoloX = windX * 3.5f; // se sair da borda, leva essa velocidade para o ar
        ventoSoloZ = windZ * 3.5f;
      }
    }
    else
    {
      impulsoX += windX * 12.0f * deltaT; // no ar: acelera a deriva
      impulsoZ += windZ * 12.0f * deltaT;
      if (windX * windX + windZ * windZ > 0.04f)
        tempoVentoNoAr += deltaT; // foi "arremessado" pelo vento
    }
  }

  // Chamar logo depois de atualizarFisica(), antes das colisões.
  // Move o personagem enquanto ele tropeça/rola no chão, com atrito e deslize em ladeiras.
  void atualizarTropeco(float deltaT)
  {
    // ---- giro visual do corpo ----
    const float DOIS_PI = 6.2831853f;
    if (tropecando)
    {
      // girando: o corpo fica na posição em que o giro parar até o tropeço acabar
      if (giroVel > 0.3f)
      {
        giro += giroVel * deltaT;
        giroVel *= std::exp(-giroAmort * deltaT);
      }
      else
        giroVel = 0.0f;
    }
    else if (giro != 0.0f)
    {
      // o movimento acabou: endireita suavemente o boneco (e a câmera 1ª pessoa) para a posição original
      giroVel = 0.0f;
      float alvo = std::round(giro / DOIS_PI) * DOIS_PI;
      giro += (alvo - giro) * (1.0f - std::exp(-6.0f * deltaT));
      if (std::fabs(alvo - giro) < 0.01f)
        giro = 0.0f;
    }

    if (!tropecando)
      return;

    tempoTropeco += deltaT;
    if (!isNoChao || escalando)
      return; // no ar o movimento horizontal é o "impulso"

    const float G = std::fabs(gravidade);
    float incl = std::sqrt(chaoNX * chaoNX + chaoNZ * chaoNZ); // 0 = plano

    // componente da gravidade ao longo da ladeira (para baixo)
    tropecoX += G * chaoNY * chaoNX * deltaT;
    tropecoZ += G * chaoNY * chaoNZ * deltaT;

    // atrito de Coulomb: só vence ladeiras menos inclinadas que atan(atritoTropeco)
    float v = std::sqrt(tropecoX * tropecoX + tropecoZ * tropecoZ);
    // passado o atordoamento mínimo, o atrito aumenta com o tempo: em ladeira o deslize não dura para sempre
    float extra = std::max(0.0f, tempoTropeco - tempoTropecoMin);
    float atrito = atritoTropeco * (1.0f + rampaAtrito * extra) * G * chaoNY * deltaT;
    if (v > atrito)
    {
      float k = (v - atrito) / v;
      tropecoX *= k;
      tropecoZ *= k;
    }
    else
    {
      tropecoX = tropecoZ = 0.0f;
    }

    posX += tropecoX * deltaT;
    posZ += tropecoZ * deltaT;

    // se cair da borda no meio do tropeço, iniciarQueda() leva essa velocidade para o ar
    ultimaVelX = tropecoX;
    ultimaVelZ = tropecoZ;

    v = std::sqrt(tropecoX * tropecoX + tropecoZ * tropecoZ);
    bool parou = v < 0.8f && tempoTropeco >= tempoTropecoMin;
    if (parou || tempoTropeco > tempoTropecoMin + 4.0f)
    {
      tropecando = false;
      tropecoX = tropecoZ = 0.0f;
      ultimaVelX = ultimaVelZ = 0.0f;
    }
  }

  // Chamar depois de resolver colisões, com o deslocamento horizontal que elas causaram
  // (posição depois - posição antes). Rebate o momentum para o personagem "quicar" entre props.
  void reagirAColisao(float dx, float dz, Health &vida)
  {
    if (escalando)
      return;
    float m = std::sqrt(dx * dx + dz * dz);
    if (m < 1e-4f)
      return;

    bool refletir = tropecando || (!isNoChao && tempoVentoNoAr > 0.3f);
    if (!refletir)
      return;

    float nx = dx / m, nz = dz / m; // normal da parede (aponta para fora dela)
    bool noChaoRolando = isNoChao && tropecando;
    float &vx = noChaoRolando ? tropecoX : impulsoX;
    float &vz = noChaoRolando ? tropecoZ : impulsoZ;

    float vn = vx * nx + vz * nz;
    if (vn >= 0.0f)
      return;

    vx -= (1.0f + restituicaoParede) * vn * nx;
    vz -= (1.0f + restituicaoParede) * vn * nz;

    if (tropecando && -vn > velImpactoParede)
      vida.aplicarDano((-vn - velImpactoParede) * 0.8f);
  }

  // Chamar uma vez por frame depois de colisões e iniciarQueda().
  // Devolve o dano de queda aplicado neste frame (0 se nenhum).
  float atualizarQueda(float deltaT, Health &vida)
  {
    (void)deltaT;
    if (escalando)
    {
      emAr = false;
      picoY = posY;
      tropecando = false;
      tempoVentoNoAr = 0.0f;
      return 0.0f;
    }

    if (!isNoChao)
    {
      if (!emAr)
      {
        emAr = true;
        picoY = posY;
      }
      picoY = std::fmax(picoY, posY);
      arX = impulsoX;
      arZ = impulsoZ;
      arVY = velocidadeY;
      return 0.0f;
    }

    float dano = 0.0f;
    if (emAr)
    {
      emAr = false;
      dano = aterrissar(picoY - posY, vida);
    }
    picoY = posY;
    return dano;
  }

private:
  float aterrissar(float h, Health &vida)
  {
    float dano = 0.0f;
    if (h > alturaSegura)
      dano = std::min((h - alturaSegura) * danoPorMetro, vida.vidaBase);
    if (dano > 0.0f)
      vida.aplicarDano(dano);
    ultimaAlturaQueda = h;

    // Já está tropeçando e só deu uma quicada (terreno irregular / ricochete): continua o deslize como estava.
    // Antes, cada pouso reiniciava o tropeço: somava energia ladeira abaixo e estendia o tempo travado.
    if (tropecando && h < alturaQuicada)
    {
      tropecoX = arX * 0.9f;
      tropecoZ = arZ * 0.9f;
      ultimaVelX = tropecoX;
      ultimaVelZ = tropecoZ;
      return dano;
    }

    float incl = std::sqrt(chaoNX * chaoNX + chaoNZ * chaoNZ);
    bool ladeira = incl > 0.3f && h >= 3.5f;
    bool arremessado = tempoVentoNoAr > 0.4f && h >= 2.0f;
    bool tropeca = tropecando || h >= limiarTropeco || ladeira || arremessado;
    tempoVentoNoAr = 0.0f;

    if (tropeca)
    {
      float impacto = std::max(0.0f, -arVY); // velocidade vertical no momento do impacto

      // Arremesso: a direção é a do movimento horizontal que ele tinha ao cair.
      // Sem movimento horizontal, usa a descida da ladeira (se houver); senão só atordoa.
      float vx = arX * 0.85f, vz = arZ * 0.85f;
      float hv = std::sqrt(arX * arX + arZ * arZ);
      float dirX = 0.0f, dirZ = 0.0f;
      if (hv > 1.0f)
      {
        dirX = arX / hv;
        dirZ = arZ / hv;
      }
      else if (incl > 0.05f)
      {
        dirX = chaoNX / incl;
        dirZ = chaoNZ / incl;
      }
      else if (h >= alturaArremessoForte)
      {
        // queda muito alta e sem direção própria: ele tropeça para frente (para onde olhava)
        dirX = std::sin(anguloOlhar);
        dirZ = std::cos(anguloOlhar);
      }
      // quanto mais rápido caiu, mais forte é jogado nessa direção
      // (só em queda muito alta; abaixo disso ele apenas tropeça mantendo o momentum que já tinha)
      float boost = (h >= alturaArremessoForte) ? impacto * fatorArremesso : 0.0f;
      vx += dirX * boost;
      vz += dirZ * boost;
      // parte do impacto também vira deslize ladeira abaixo
      vx += chaoNX * impacto * 0.35f;
      vz += chaoNZ * impacto * 0.35f;

      float vt = std::sqrt(vx * vx + vz * vz);
      if (vt > velocidadeArremessoMax)
      {
        vx *= velocidadeArremessoMax / vt;
        vz *= velocidadeArremessoMax / vt;
      }

      tropecoX = vx;
      tropecoZ = vz;

      // gira o corpo (cambalhota) na direção do arremesso; mais rápido = mais voltas
      if (!tropecando && vt > 6.0f && h >= alturaGiro)
      {
        giroEixoX = vz / vt; // eixo = cima x direção => (dz, 0, -dx)
        giroEixoZ = -vx / vt;
        giro = 0.0f;
        giroVel = std::min(std::max(4.0f + vt * 0.4f, 6.0f), 12.0f);
      }

      if (!tropecando)
        tempoTropeco = 0.0f;
      tropecando = true;
      // quanto mais forte a queda, mais tempo atordoado
      tempoTropecoMin = tempoTropeco + std::min(0.4f + dano * 0.03f, 2.5f);
      ultimaVelX = tropecoX;
      ultimaVelZ = tropecoZ;

      // Ricochete: impacto forte quica para cima e o corpo voa na direção do arremesso
      if (h >= alturaArremessoForte && impacto > impactoMinRicochete)
      {
        velocidadeY = impacto * ricochete;
        isNoChao = false;
        impulsoX = tropecoX;
        impulsoZ = tropecoZ;
        velocidadeAr = std::fmax(velocidade, vt);
        emAr = true;
        picoY = posY;
      }
    }
    return dano;
  }

public:
  void iniciarQueda()
  {
    if (isNoChao)
    {
      isNoChao = false;
      impulsoX = ultimaVelX + ventoSoloX;
      impulsoZ = ultimaVelZ + ventoSoloZ;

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

    // Tropeçando: sem controle até o momentum acabar (só dá para agarrar parede, acima)
    if (tropecando)
    {
      shiftAnterior = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
      return;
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