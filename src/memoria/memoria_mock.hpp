#ifndef MEMORIA_MOCK_HPP
#define MEMORIA_MOCK_HPP

#include "memoria.hpp"
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * MOCK para desenvolvimento em paralelo: cada processo tem 64K palavras
 * próprias, sem paginação e sem faltas de página. Thread-safe.
 * Permite ao núcleo (#3) e aos escalonadores rodarem programas reais antes
 * da MemoriaPaginada existir. Não use nos experimentos.
 */
class MemoriaMock : public Memoria {
public:
    void carregar_processo(int pid, const std::vector<uint16_t>& imagem) override {
        std::lock_guard<std::mutex> guarda(trava_);
        auto& espaco = espacos_[pid];
        espaco.assign(1u << BITS_ENDERECO, 0);
        for (std::size_t i = 0; i < imagem.size() && i < espaco.size(); ++i) espaco[i] = imagem[i];
    }

    void liberar_processo(int pid) override {
        std::lock_guard<std::mutex> guarda(trava_);
        espacos_.erase(pid);
    }

    ResultadoAcesso traduzir(int pid, uint16_t endereco_logico, Ciclo) override {
        std::lock_guard<std::mutex> guarda(trava_);
        espaco(pid);
        return {0, endereco_logico, false};
    }

    ResultadoAcesso ler(int pid, uint16_t endereco_logico, Ciclo) override {
        std::lock_guard<std::mutex> guarda(trava_);
        return {espaco(pid)[endereco_logico], endereco_logico, false};
    }

    ResultadoAcesso escrever(int pid, uint16_t endereco_logico, uint16_t valor, Ciclo) override {
        std::lock_guard<std::mutex> guarda(trava_);
        espaco(pid)[endereco_logico] = valor;
        return {valor, endereco_logico, false};
    }

    uint64_t faltas_pagina() const override { return 0; }
    uint64_t faltas_pagina(int) const override { return 0; }

private:
    std::vector<uint16_t>& espaco(int pid) {
        auto it = espacos_.find(pid);
        if (it == espacos_.end()) throw std::out_of_range("MemoriaMock: pid desconhecido " + std::to_string(pid));
        return it->second;
    }

    std::mutex trava_;
    std::unordered_map<int, std::vector<uint16_t>> espacos_;
};

#endif // MEMORIA_MOCK_HPP
