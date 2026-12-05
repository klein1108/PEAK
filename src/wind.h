#ifndef WIND_H
#define WIND_H
#include <cmath>
#include <cstdlib>

struct Wind
{
    float intervalo = 50.0f; // segundos entre rajadas
    float duracao   = 14.0f; // duração de cada rajada
    float espera    = 0.0f;  // tempo desde o fim da última rajada
    float t         = 0.0f;  // tempo dentro da rajada atual
    bool  ativo     = false;
    float dirX = 0.0f, dirZ = 1.0f; // direção horizontal (unitária)
    float forca = 0.0f;             // 0..1, vem da curva de Bézier

    // Bézier cúbica: P0 = 0, P1 = P2 = 1.333, P3 = 0  ->  pico de 1.0 no meio
    static float bezier(float u)
    {
        const float P1 = 1.3333f, P2 = 1.3333f;
        float v = 1.0f - u;
        return 3.0f * v * v * u * P1 + 3.0f * v * u * u * P2;
    }

    void atualizar(float dt)
    {
        if (!ativo)
        {
            forca = 0.0f;
            espera += dt;
            if (espera >= intervalo)
            {
                ativo = true;
                t = 0.0f;
                float ang = 6.2831853f * (float)rand() / (float)RAND_MAX;
                dirX = std::sin(ang);
                dirZ = std::cos(ang);
            }
        }
        else
        {
            t += dt;
            float u = t / duracao;
            if (u >= 1.0f) { ativo = false; espera = 0.0f; forca = 0.0f; }
            else           { forca = bezier(u); }
        }
    }
};
#endif