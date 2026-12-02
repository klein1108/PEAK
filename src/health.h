#ifndef HEALTH_H
#define HEALTH_H

#include <algorithm>
#include <cmath>

class Health
{
public:
  float vidaBase = 100.0f;

  float penalidadePeso = 0.0f;
  float penalidadeFome = 0.0f;
  float penalidadeDano = 0.0f;

  float pontosPorKg = 4.0f; // cada kg carregado "come" 4 pontos da vida máxima
  float taxaFome = 0.15f;   // pontos de vida máxima perdidos por segundo

  
  float estaminaGasta = 0.0f;

  void atualizar(float deltaT, float pesoCarregadoKG)
  {
    penalidadePeso = std::max(0.0f, pesoCarregadoKG) * pontosPorKg;
    penalidadeFome += taxaFome * deltaT;
    limitar();
  }

  // Estamina atual (o que ainda resta de verde "cheio").
  float estaminaDisponivel() const
  {
    return std::max(0.0f, vidaMaximaEfetiva() - estaminaGasta);
  }

  void gastarEstamina(float pontos)
  {
    estaminaGasta += std::max(0.0f, pontos);
    limitar();
  }

  void recuperarEstamina(float pontos)
  {
    estaminaGasta -= std::max(0.0f, pontos);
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
    estaminaGasta = 0.0f;
  }

private:
  void limitar()
  {
    penalidadePeso = std::fmax(0.0f, std::fmin(penalidadePeso, vidaBase));
    penalidadeFome = std::fmax(0.0f, std::fmin(penalidadeFome, vidaBase));
    penalidadeDano = std::fmax(0.0f, std::fmin(penalidadeDano, vidaBase));
    // A estamina gasta nunca passa do que existe de vida verde.
    estaminaGasta = std::fmax(0.0f, std::fmin(estaminaGasta, vidaMaximaEfetiva()));
  }
};

#endif // HEALTH_H