#ifndef ESCALONADOR_SJN_HPP
#define ESCALONADOR_SJN_HPP

#include "escalonador_ordenado.hpp"

/**
 * Shortest Job Next (#8): executa o processo com o menor burst restante
 * (burst_estimado - instruções já executadas), desempatando pela ordem de chegada.
 *
 * Modo preemptivo: ao fim do quantum, cede o núcleo se houver na fila um
 * processo com burst restante ESTRITAMENTE menor (Shortest Remaining Time).
 * Com todo o lote chegando no ciclo 0, os primeiros despachados já são os
 * menores e o restante deles só diminui; por isso o SRTF coincide com o SJN,
 * o que confirma a teoria.
 */
class EscalonadorSJN : public EscalonadorOrdenado {
public:
    EscalonadorSJN(bool preemptivo, Ciclo quantum) : EscalonadorOrdenado(preemptivo, quantum) {}
    std::string nome() const override { return "sjn"; }

protected:
    int64_t chave(const PCB& p) const override { return static_cast<int64_t>(p.burst_restante()); }
};

#endif // ESCALONADOR_SJN_HPP
