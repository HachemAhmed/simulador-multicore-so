#include "substituicao.hpp"
#include "fifo.hpp"
#include "lru.hpp"

#include <stdexcept>

std::unique_ptr<PoliticaSubstituicao> criar_politica_substituicao(PoliticaSubstituicaoTipo tipo) {
    switch (tipo) {
        case PoliticaSubstituicaoTipo::FIFO: return std::make_unique<SubstituicaoFIFO>();
        case PoliticaSubstituicaoTipo::LRU: return std::make_unique<SubstituicaoLRU>();
    }
    throw std::invalid_argument("politica de substituicao desconhecida");
}
