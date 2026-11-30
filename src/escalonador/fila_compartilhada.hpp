#ifndef ESCALONADOR_FILA_COMPARTILHADA_HPP
#define ESCALONADOR_FILA_COMPARTILHADA_HPP

#include "escalonador.hpp"
#include <memory>
#include <mutex>

/**
 * Distribuição das tarefas entre os núcleos (#13).
 *
 * Estratégia: UMA fila de prontos global, compartilhada por todos os núcleos
 * (como no escalonamento SMP clássico). Todo núcleo livre pega o próximo
 * processo da fila; um processo pode, portanto, migrar de núcleo após uma
 * preempção. Vantagem: balanceamento automático de carga, sem núcleo ocioso
 * enquanto houver processo pronto.
 *
 * Este decorador envolve qualquer política e serializa o acesso à fila com um
 * mutex (região crítica). A ordem de atribuição é determinística porque o
 * simulador visita os núcleos livres em ordem crescente de id a cada ciclo.
 */
class FilaProntosCompartilhada : public Escalonador {
public:
    explicit FilaProntosCompartilhada(std::unique_ptr<Escalonador> politica)
        : Escalonador(politica->preemptivo(), politica->quantum()), politica_(std::move(politica)) {}

    void inserir(PCB* processo) override {
        std::lock_guard<std::mutex> guarda(trava_);
        politica_->inserir(processo);
    }

    PCB* proximo_processo() override {
        std::lock_guard<std::mutex> guarda(trava_);
        return politica_->proximo_processo();
    }

    bool preemptar(const PCB& em_execucao, Ciclo ciclos_na_fatia) const override {
        std::lock_guard<std::mutex> guarda(trava_);
        return politica_->preemptar(em_execucao, ciclos_na_fatia);
    }

    bool vazio() const override {
        std::lock_guard<std::mutex> guarda(trava_);
        return politica_->vazio();
    }

    std::size_t tamanho() const override {
        std::lock_guard<std::mutex> guarda(trava_);
        return politica_->tamanho();
    }

    std::string nome() const override { return politica_->nome(); }

private:
    mutable std::mutex trava_;
    std::unique_ptr<Escalonador> politica_;
};

#endif // ESCALONADOR_FILA_COMPARTILHADA_HPP
