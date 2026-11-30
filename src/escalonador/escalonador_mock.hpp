#ifndef ESCALONADOR_MOCK_HPP
#define ESCALONADOR_MOCK_HPP

#include "escalonador.hpp"
#include <deque>

/**
 * MOCK para desenvolvimento em paralelo: fila simples por ordem de inserção.
 * Serve para o núcleo (#3) e as métricas (#6) rodarem antes das políticas reais.
 * Não use nos experimentos.
 */
class EscalonadorMock : public Escalonador {
public:
    EscalonadorMock(bool preemptivo = false, Ciclo quantum = 20) : Escalonador(preemptivo, quantum) {}

    void inserir(PCB* processo) override { fila_.push_back(processo); }

    PCB* proximo_processo() override {
        if (fila_.empty()) return nullptr;
        PCB* p = fila_.front();
        fila_.pop_front();
        return p;
    }

    bool vazio() const override { return fila_.empty(); }
    std::size_t tamanho() const override { return fila_.size(); }
    std::string nome() const override { return "mock"; }

private:
    std::deque<PCB*> fila_;
};

#endif // ESCALONADOR_MOCK_HPP
