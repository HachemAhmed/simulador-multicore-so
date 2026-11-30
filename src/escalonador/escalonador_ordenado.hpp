#ifndef ESCALONADOR_ORDENADO_HPP
#define ESCALONADOR_ORDENADO_HPP

#include "escalonador.hpp"
#include <cstdint>
#include <utility>
#include <vector>

/**
 * Base comum das 4 políticas: a fila de prontos é ordenada por
 *   (chave da política, ordem de entrada na fila)
 * e sempre sai o menor. A ordem de entrada é um contador monotônico: desempata
 * de forma determinística e faz um processo preemptado ir para o FIM da sua
 * classe (é isso que dá o rodízio do RR e da Prioridade).
 *
 * Preempção (modo preemptivo, ao fim do quantum): o processo em execução cede
 * o núcleo se o melhor processo da fila "deve passar à frente" dele, segundo
 * deve_ceder(). Cada política define esse critério:
 *   FCFS        chave = chegada     cede se chave(melhor) <  chave(atual)  -> nunca (lote no ciclo 0)
 *   SJN         chave = burst rest. cede se chave(melhor) <  chave(atual)  -> SRTF
 *   Prioridade  chave = prioridade  cede se chave(melhor) <= chave(atual)  -> RR dentro da classe
 *   RR          chave = 0           cede sempre que houver alguém na fila
 */
class EscalonadorOrdenado : public Escalonador {
public:
    void inserir(PCB* processo) override;
    PCB* proximo_processo() override;
    bool preemptar(const PCB& em_execucao, Ciclo ciclos_na_fatia) const override;
    bool vazio() const override { return fila_.empty(); }
    std::size_t tamanho() const override { return fila_.size(); }

protected:
    EscalonadorOrdenado(bool preemptivo, Ciclo quantum) : Escalonador(preemptivo, quantum) {}

    /// Critério da política: menor chave executa antes.
    virtual int64_t chave(const PCB& processo) const = 0;

    /// O melhor da fila deve tomar o núcleo do processo em execução? Padrão: chave estritamente menor.
    virtual bool deve_ceder(const PCB& em_execucao, const PCB& melhor_da_fila) const {
        return chave(melhor_da_fila) < chave(em_execucao);
    }

private:
    struct Entrada {
        uint64_t ordem; ///< ordem de entrada na fila
        PCB* processo;
    };

    std::vector<Entrada>::const_iterator melhor() const;

    std::vector<Entrada> fila_;
    uint64_t proxima_ordem_ = 0;
};

#endif // ESCALONADOR_ORDENADO_HPP
