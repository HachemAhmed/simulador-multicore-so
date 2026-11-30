#ifndef NUCLEO_BARRAMENTO_NUCLEO_HPP
#define NUCLEO_BARRAMENTO_NUCLEO_HPP

#include "../cpu/barramento.hpp"
#include "../memoria/memoria.hpp"

/**
 * Liga a CPU de um núcleo ao processo em execução durante UMA instrução e
 * contabiliza o seu custo pelo modelo do baseline:
 *   custo_acesso_ram por acesso (inclusive a busca) + custo_acesso_disco por falta.
 *
 * Cada acesso recebe como timestamp o ciclo em que acontece dentro da
 * instrução (início + custo acumulado), o que dá ao LRU uma ordem fiel.
 */
class BarramentoNucleo : public BarramentoMemoria {
public:
    BarramentoNucleo(Memoria& memoria, int pid, Ciclo inicio, Ciclo custo_ram, Ciclo custo_disco)
        : memoria_(memoria), pid_(pid), inicio_(inicio), custo_ram_(custo_ram), custo_disco_(custo_disco) {}

    uint16_t ler(uint16_t endereco_logico) override {
        const ResultadoAcesso r = memoria_.ler(pid_, endereco_logico, inicio_ + custo_);
        contabilizar(r);
        return r.valor;
    }

    void escrever(uint16_t endereco_logico, uint16_t valor) override {
        contabilizar(memoria_.escrever(pid_, endereco_logico, valor, inicio_ + custo_));
    }

    Ciclo custo() const { return custo_; }
    uint32_t faltas() const { return faltas_; }

private:
    void contabilizar(const ResultadoAcesso& r) {
        if (r.falta_pagina) {
            custo_ += custo_disco_;
            ++faltas_;
        }
        custo_ += custo_ram_;
    }

    Memoria& memoria_;
    int pid_;
    Ciclo inicio_;
    Ciclo custo_ram_;
    Ciclo custo_disco_;
    Ciclo custo_ = 0;
    uint32_t faltas_ = 0;
};

#endif // NUCLEO_BARRAMENTO_NUCLEO_HPP
