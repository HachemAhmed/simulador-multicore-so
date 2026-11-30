#include "simulador.hpp"

#include <stdexcept>

// STUB: carregar_lote na issue #4; executar na #3 (com troca de contexto da #5).

Simulador::Simulador(Config config, std::unique_ptr<Escalonador> escalonador, std::unique_ptr<Memoria> memoria)
    : config_(std::move(config)), escalonador_(std::move(escalonador)), memoria_(std::move(memoria)) {}

Simulador::~Simulador() = default;

void Simulador::carregar_lote(const std::vector<EntradaLote>&) {
    if (iniciado_) {
        throw std::logic_error("lote ja em execucao: novos processos sao proibidos");
    }
    throw NaoImplementado("#4 Simulador::carregar_lote");
}

void Simulador::executar() {
    iniciado_ = true;
    throw NaoImplementado("#3 Simulador::executar");
}

ResultadoSimulacao Simulador::resultado() const {
    throw NaoImplementado("#3 Simulador::resultado");
}
