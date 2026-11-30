#include "escalonador_ordenado.hpp"

#include <algorithm>

void EscalonadorOrdenado::inserir(PCB* processo) {
    fila_.push_back({proxima_ordem_++, processo});
}

// Menor (chave, ordem de entrada). Busca linear: o lote tem dezenas de processos.
std::vector<EscalonadorOrdenado::Entrada>::const_iterator EscalonadorOrdenado::melhor() const {
    return std::min_element(fila_.begin(), fila_.end(), [this](const Entrada& a, const Entrada& b) {
        const int64_t ka = chave(*a.processo), kb = chave(*b.processo);
        return ka != kb ? ka < kb : a.ordem < b.ordem;
    });
}

PCB* EscalonadorOrdenado::proximo_processo() {
    if (fila_.empty()) return nullptr;
    const auto it = melhor();
    PCB* p = it->processo;
    fila_.erase(it);
    return p;
}

bool EscalonadorOrdenado::preemptar(const PCB& em_execucao, Ciclo ciclos_na_fatia) const {
    if (!preemptivo_ || ciclos_na_fatia < quantum_ || fila_.empty()) return false;
    return deve_ceder(em_execucao, *melhor()->processo);
}
