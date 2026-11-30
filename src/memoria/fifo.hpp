#ifndef MEMORIA_FIFO_HPP
#define MEMORIA_FIFO_HPP

#include "substituicao.hpp"
#include <algorithm>

/**
 * FIFO (#16): substitui o bloco que está há MAIS TEMPO na memória
 * (menor carregado_em), independentemente de quanto é usado.
 * Simples, mas sujeito à anomalia de Belady (mais molduras podem gerar mais faltas).
 * Empate: menor número de moldura.
 */
class SubstituicaoFIFO : public PoliticaSubstituicao {
public:
    uint16_t escolher_vitima(const std::vector<CandidatoVitima>& ocupadas) const override {
        return std::min_element(ocupadas.begin(), ocupadas.end(), [](const CandidatoVitima& a, const CandidatoVitima& b) {
                   return a.carregado_em != b.carregado_em ? a.carregado_em < b.carregado_em : a.moldura < b.moldura;
               })->moldura;
    }
    std::string nome() const override { return "fifo"; }
};

#endif // MEMORIA_FIFO_HPP
