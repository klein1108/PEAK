#ifndef HEALTH_H
#define HEALTH_H

#include <algorithm>
#include <cmath>

// Sistema de vida no estilo PEAK.
//
// A barra inteira representa vidaBase (100 pontos). A parte VERDE é a vida
// atual e é sempre o que sobra depois de descontar as três penalidades, que
// são as ÚNICAS coisas que reduzem a vida máxima:
//
//   penalidadePeso -> peso dos itens carregados na mochila (recalculado todo frame)
//   penalidadeFome -> cresce com o tempo; diminui ao comer
//   penalidadeDano -> acumula ao tomar dano; diminui ao curar
//
// vida máxima efetiva = vidaBase - (peso + fome + dano)
class Health
{
public:
  float vidaBase = 100.0f;

  float penalidadePeso = 0.0f;
  float penalidadeFome = 0.0f;
  float penalidadeDano = 0.0f;

  float pontosPorKg = 4.0f; // cada kg carregado "come" 4 pontos da vida máxima
  float taxaFome = 0.15f;   // pontos de vida máxima perdidos por segundo

  // Chamar uma vez por frame.
  //   pesoCarregadoKG: peso que o jogador está carregando agora
  //   (ex.: mochila.estado == Equipped ? mochila.pesoItens() : 0)
  void atualizar(float deltaT, float pesoCarregadoKG)
  {
    penalidadePeso = std::max(0.0f, pesoCarregadoKG) * pontosPorKg;
    penalidadeFome += taxaFome * deltaT;
    limitar();
  }

  void aplicarDano(float pontos)
  {
    penalidadeDano += std::max(0.0f, pontos);
    limitar();
  }

  void curarDano(float pontos)
  {
    penalidadeDano -= std::max(0.0f, pontos);
    limitar();
  }

  void comer(float pontos)
  {
    penalidadeFome -= std::max(0.0f, pontos);
    limitar();
  }

  float penalidadeTotal() const
  {
    return penalidadePeso + penalidadeFome + penalidadeDano;
  }

  // Vida máxima efetiva = tamanho da parte verde da barra.
  float vidaMaximaEfetiva() const
  {
    return std::max(0.0f, vidaBase - penalidadeTotal());
  }

  bool morto() const { return vidaMaximaEfetiva() <= 0.0f; }

  void reviver()
  {
    penalidadePeso = 0.0f;
    penalidadeFome = 0.0f;
    penalidadeDano = 0.0f;
  }

private:
  void limitar()
  {
    penalidadePeso = std::fmax(0.0f, std::fmin(penalidadePeso, vidaBase));
    penalidadeFome = std::fmax(0.0f, std::fmin(penalidadeFome, vidaBase));
    penalidadeDano = std::fmax(0.0f, std::fmin(penalidadeDano, vidaBase));
  }
};

#endif // HEALTH_H