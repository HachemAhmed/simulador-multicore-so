#ifndef ESCALONADOR_FCFS_HPP
#define ESCALONADOR_FCFS_HPP

#include "escalonador_ordenado.hpp"

/**
 * First Come, First Served (#7): executa na ordem de chegada à fila de prontos.
 *
 * É intrinsecamente não preemptivo: no cenário preemptivo, ao fim do quantum o
 * processo só cederia o núcleo a quem chegou ANTES dele, o que nunca ocorre,
 * pois o lote inteiro chega no ciclo 0 e é atendido na ordem do lote.
 * Resultado esperado: FCFS preemptivo = FCFS não preemptivo.
 */
class EscalonadorFCFS : public EscalonadorOrdenado {
public:
    EscalonadorFCFS(bool preemptivo, Ciclo quantum) : EscalonadorOrdenado(preemptivo, quantum) {}
    std::string nome() const override { return "fcfs"; }

protected:
    int64_t chave(const PCB& p) const override { return static_cast<int64_t>(p.tempos.chegada); }
};

#endif // ESCALONADOR_FCFS_HPP
