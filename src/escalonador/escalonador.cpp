#include "escalonador.hpp"
#include "escalonador_mock.hpp"

#include <iostream>

// Enquanto as políticas reais não existem, a fábrica devolve o mock e avisa.
// Cada issue troca a sua linha pela classe real.
std::unique_ptr<Escalonador> criar_escalonador(const Config& config) {
    std::cerr << "[aviso] escalonador '" << para_texto(config.escalonador)
              << "' ainda e o mock (FIFO simples)\n";
    switch (config.escalonador) {
        case PoliticaEscalonamento::FCFS:       // TODO(#7)
        case PoliticaEscalonamento::SJN:        // TODO(#8)
        case PoliticaEscalonamento::RR:         // TODO(#9)
        case PoliticaEscalonamento::PRIORIDADE: // TODO(#10)
            break;
    }
    return std::make_unique<EscalonadorMock>(config.preemptivo, config.quantum);
}
