#include "memoria_paginada.hpp"

// STUB: cada método será implementado nas issues indicadas.

MemoriaPaginada::MemoriaPaginada(std::unique_ptr<PoliticaSubstituicao> politica)
    : politica_(std::move(politica)),
      fisica_(TAM_MEMORIA_FISICA, 0),
      molduras_(NUM_MOLDURAS) {}

void MemoriaPaginada::carregar_processo(int, const std::vector<uint16_t>&) {
    throw NaoImplementado("#15 MemoriaPaginada::carregar_processo");
}

void MemoriaPaginada::liberar_processo(int) {
    throw NaoImplementado("#15 MemoriaPaginada::liberar_processo");
}

ResultadoAcesso MemoriaPaginada::traduzir(int, uint16_t, Ciclo) {
    throw NaoImplementado("#14 MemoriaPaginada::traduzir");
}

ResultadoAcesso MemoriaPaginada::ler(int, uint16_t, Ciclo) {
    throw NaoImplementado("#14 MemoriaPaginada::ler");
}

ResultadoAcesso MemoriaPaginada::escrever(int, uint16_t, uint16_t, Ciclo) {
    throw NaoImplementado("#14 MemoriaPaginada::escrever");
}

uint64_t MemoriaPaginada::faltas_pagina() const {
    std::lock_guard<std::mutex> guarda(trava_);
    return faltas_total_;
}

uint64_t MemoriaPaginada::faltas_pagina(int pid) const {
    std::lock_guard<std::mutex> guarda(trava_);
    const auto it = processos_.find(pid);
    return it == processos_.end() ? 0 : it->second.faltas;
}
