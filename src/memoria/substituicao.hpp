#ifndef MEMORIA_SUBSTITUICAO_HPP
#define MEMORIA_SUBSTITUICAO_HPP

#include "../comum/config.hpp"
#include "../comum/tipos.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

/// Dados de uma moldura ocupada, montados pela MemoriaPaginada a partir das tabelas.
struct CandidatoVitima {
    uint16_t moldura;
    Ciclo carregado_em;   ///< usado pelo FIFO
    Ciclo ultimo_acesso;  ///< usado pelo LRU
};

/**
 * Política de substituição (FIFO #16, LRU #17).
 *
 * Função pura sobre a lista de molduras ocupadas: fácil de testar com as
 * sequências de referência do Tanenbaum. É chamada com o lock da memória
 * já adquirido. Empates: menor número de moldura (determinismo).
 */
class PoliticaSubstituicao {
public:
    virtual ~PoliticaSubstituicao() = default;

    /// Devolve o número da moldura a ser liberada. `ocupadas` nunca é vazia.
    virtual uint16_t escolher_vitima(const std::vector<CandidatoVitima>& ocupadas) const = 0;

    virtual std::string nome() const = 0; ///< "fifo" | "lru"
};

std::unique_ptr<PoliticaSubstituicao> criar_politica_substituicao(PoliticaSubstituicaoTipo tipo);

#endif // MEMORIA_SUBSTITUICAO_HPP
