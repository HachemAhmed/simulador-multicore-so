#ifndef ESCALONADOR_RR_HPP
#define ESCALONADOR_RR_HPP

#include "escalonador_ordenado.hpp"

/**
 * Round Robin (#9): fila circular. Ao esgotar o quantum, o processo vai para o
 * FIM da fila se houver alguém esperando (com a fila vazia, o quantum é renovado
 * e trocar de contexto seria só desperdício).
 *
 * Cenário não preemptivo: sem quantum não há rodízio, e o RR se reduz ao FCFS.
 * É a definição clássica (Tanenbaum): RR = FCFS + preempção por tempo.
 */
class EscalonadorRR : public EscalonadorOrdenado {
public:
    EscalonadorRR(bool preemptivo, Ciclo quantum) : EscalonadorOrdenado(preemptivo, quantum) {}
    std::string nome() const override { return "rr"; }

protected:
    int64_t chave(const PCB&) const override { return 0; } // só a ordem de entrada importa
    bool deve_ceder(const PCB&, const PCB&) const override { return true; }
};

#endif // ESCALONADOR_RR_HPP
