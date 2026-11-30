#ifndef ESCALONADOR_PRIORIDADE_HPP
#define ESCALONADOR_PRIORIDADE_HPP

#include "escalonador_ordenado.hpp"

/**
 * Escalonamento por Prioridade (#10): executa o processo de maior prioridade
 * (MENOR valor numérico), desempatando pela ordem de chegada à fila.
 *
 * Modo preemptivo: ao fim do quantum, cede o núcleo a um processo de prioridade
 * MAIOR OU IGUAL. Dentro de uma mesma prioridade isso gera rodízio (classes de
 * prioridade com Round Robin interno, como em Tanenbaum).
 *
 * Inanição: sem envelhecimento (aging). Como o lote é finito e nenhum processo
 * chega depois do ciclo 0, um processo de baixa prioridade espera no máximo
 * o término dos de prioridade maior, isto é, a espera é limitada.
 */
class EscalonadorPrioridade : public EscalonadorOrdenado {
public:
    EscalonadorPrioridade(bool preemptivo, Ciclo quantum) : EscalonadorOrdenado(preemptivo, quantum) {}
    std::string nome() const override { return "prioridade"; }

protected:
    int64_t chave(const PCB& p) const override { return p.prioridade; }
    bool deve_ceder(const PCB& em_execucao, const PCB& melhor) const override {
        return chave(melhor) <= chave(em_execucao);
    }
};

#endif // ESCALONADOR_PRIORIDADE_HPP
