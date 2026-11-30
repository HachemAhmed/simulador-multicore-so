#ifndef MEMORIA_LRU_HPP
#define MEMORIA_LRU_HPP

#include "substituicao.hpp"
#include <algorithm>

/**
 * LRU (#17): substitui o bloco usado há MAIS TEMPO (menor ultimo_acesso),
 * apostando na localidade temporal. A tabela de blocos guarda o ciclo do
 * último acesso, atualizado a cada leitura/escrita. É um algoritmo de pilha:
 * não sofre a anomalia de Belady. Empate: menor número de moldura.
 */
class SubstituicaoLRU : public PoliticaSubstituicao {
public:
    uint16_t escolher_vitima(const std::vector<CandidatoVitima>& ocupadas) const override {
        return std::min_element(ocupadas.begin(), ocupadas.end(), [](const CandidatoVitima& a, const CandidatoVitima& b) {
                   return a.ultimo_acesso != b.ultimo_acesso ? a.ultimo_acesso < b.ultimo_acesso : a.moldura < b.moldura;
               })->moldura;
    }
    std::string nome() const override { return "lru"; }
};

#endif // MEMORIA_LRU_HPP
