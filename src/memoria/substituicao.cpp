#include "substituicao.hpp"

std::unique_ptr<PoliticaSubstituicao> criar_politica_substituicao(PoliticaSubstituicaoTipo tipo) {
    switch (tipo) {
        case PoliticaSubstituicaoTipo::FIFO: throw NaoImplementado("#16 politica FIFO");
        case PoliticaSubstituicaoTipo::LRU: throw NaoImplementado("#17 politica LRU");
    }
    return nullptr;
}
