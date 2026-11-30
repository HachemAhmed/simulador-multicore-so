#include "escalonador.hpp"
#include "fcfs.hpp"
#include "prioridade.hpp"
#include "rr.hpp"
#include "sjn.hpp"

std::unique_ptr<Escalonador> criar_escalonador(const Config& config) {
    const bool p = config.preemptivo;
    const Ciclo q = config.quantum;
    switch (config.escalonador) {
        case PoliticaEscalonamento::FCFS: return std::make_unique<EscalonadorFCFS>(p, q);
        case PoliticaEscalonamento::SJN: return std::make_unique<EscalonadorSJN>(p, q);
        case PoliticaEscalonamento::RR: return std::make_unique<EscalonadorRR>(p, q);
        case PoliticaEscalonamento::PRIORIDADE: return std::make_unique<EscalonadorPrioridade>(p, q);
    }
    throw std::invalid_argument("politica de escalonamento desconhecida");
}
