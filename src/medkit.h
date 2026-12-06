#ifndef MEDKIT_H
#define MEDKIT_H

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <glad/glad.h>
#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "backpack.h"
#include "character.h"
#include "health.h"
#include "matrices.h"

// Id do kit como Item (mão / mochila). Diferente de ITEM_MACA (food.h) e dos ids de teste (1..5).
enum IdItemKit
{
    ITEM_KIT = 10
};

inline Item criarKit(float cura = 30.0f)
{
    return Item(ITEM_KIT, "Kit", 1.0f, TipoItem::Cura, 0.0f, cura);
}

struct KitMundo
{
    glm::vec3 pos = glm::vec3(0.0f);
    float anguloY = 0.0f;
};

struct SistemaKits
{
    std::vector<KitMundo> kits;
    std::vector<std::string> formas;

    float curaFixa = 30.0f;
    float tamanho = 1.5f; // maior dimensao no mundo (antes 2.2)
    float alcance = 4.5f;
    float cosMira = 0.80f;
    float rotX = 0.0f;

    float escala = 1.0f;
    glm::vec3 pivo = glm::vec3(0.0f);
    float raio = 1.0f;

    // Usados para desenhar o kit na mão: centro do modelo e sua maior dimensão (em unidades do .obj)
    glm::vec3 centro = glm::vec3(0.0f);
    float maiorDim = 1.0f;

    void calibrar(const glm::vec3 &bmin, const glm::vec3 &bmax)
    {
        glm::vec3 ext = bmax - bmin;
        float maior = std::max(ext.x, std::max(ext.y, ext.z));
        maiorDim = std::max(maior, 1e-4f);
        centro = (bmin + bmax) * 0.5f;
        escala = tamanho / std::max(maior, 1e-4f);
        pivo = glm::vec3((bmin.x + bmax.x) * 0.5f, bmin.y, (bmin.z + bmax.z) * 0.5f);
        raio = std::max(1.0f, std::hypot(ext.x, ext.z) * 0.5f * escala * 1.15f);
    }

    void adicionar(const glm::vec3 &p, float anguloY)
    {
        KitMundo k;
        k.pos = p;
        k.anguloY = anguloY;
        kits.push_back(k);
    }

    bool precisaCura(const Health &vida) const { return vida.penalidadeDano > 0.01f; }

    int mirada(const Player &player, float cameraTheta) const
    {
        if (player.escalando)
            return -1;

        float fx = std::sin(cameraTheta), fz = std::cos(cameraTheta);
        int melhor = -1;
        float melhorDist = 1e9f;

        for (size_t i = 0; i < kits.size(); ++i)
        {
            float dx = kits[i].pos.x - player.posX;
            float dz = kits[i].pos.z - player.posZ;
            float dist = std::sqrt(dx * dx + dz * dz);
            if (dist > alcance || std::fabs(player.posY - kits[i].pos.y) > 4.0f)
                continue;
            if (dist >= 1.2f && (dx * fx + dz * fz) / dist < cosMira)
                continue;
            if (dist < melhorDist)
            {
                melhorDist = dist;
                melhor = (int)i;
            }
        }
        return melhor;
    }

    // Tira o kit do mundo e devolve como Item (para a mão).
    Item pegar(int indice)
    {
        kits.erase(kits.begin() + indice);
        return criarKit(curaFixa);
    }

    // Larga um kit no mundo (ex.: tecla G com o kit na mão).
    void soltar(const glm::vec3 &p, float anguloY) { adicionar(p, anguloY); }

    // Aplica a cura de um kit que já está na mão/mochila. Retorna quanto dano foi curado.
    float aplicarCura(Health &vida, float pontos) const
    {
        float antes = vida.penalidadeDano;
        vida.curarDano(pontos);
        return antes - vida.penalidadeDano;
    }

    float usar(int indice, Health &vida)
    {
        if (indice < 0 || indice >= (int)kits.size() || !precisaCura(vida))
            return 0.0f;

        float antes = vida.penalidadeDano;
        vida.curarDano(curaFixa);
        float curou = antes - vida.penalidadeDano;
        kits.erase(kits.begin() + indice);
        return curou;
    }

    template <class DesenharForma>
    void desenhar(GLint modelUniform, GLint objectIdUniform, int kitObjectId,
                  DesenharForma &&desenharForma) const
    {
        glUniform1i(objectIdUniform, kitObjectId);
        for (const KitMundo &k : kits)
        {
            glm::mat4 m = Matrix_Translate(k.pos.x, k.pos.y, k.pos.z) *
                          Matrix_Rotate_Y(k.anguloY) *
                          Matrix_Scale(escala, escala, escala) *
                          Matrix_Rotate_X(rotX) *
                          Matrix_Translate(-pivo.x, -pivo.y, -pivo.z);
            glUniformMatrix4fv(modelUniform, 1, GL_FALSE, glm::value_ptr(m));
            for (const std::string &nome : formas)
                desenharForma(nome.c_str());
        }
    }
};

#endif // MEDKIT_H