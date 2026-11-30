#include "simulador.hpp"
#include "barramento_nucleo.hpp"
#include "../escalonador/fila_compartilhada.hpp"

#include <algorithm>
#include <iostream>
#include <limits>
#include <stdexcept>

Simulador::Simulador(Config config, std::unique_ptr<Escalonador> escalonador, std::unique_ptr<Memoria> memoria)
    : config_(std::move(config)),
      // Uma fila de prontos global, protegida por mutex, compartilhada por todos os núcleos (#13).
      escalonador_(std::make_unique<FilaProntosCompartilhada>(std::move(escalonador))),
      memoria_(std::move(memoria)) {
    if (config_.nucleos < 1) throw std::invalid_argument("simulador: nucleos deve ser >= 1");
    nucleos_.resize(static_cast<std::size_t>(config_.nucleos));
    for (std::size_t i = 0; i < nucleos_.size(); ++i) nucleos_[i].estatisticas.id = static_cast<int>(i);
}

Simulador::~Simulador() = default;

// ---------------------------------------------------------------------------
// Carga do lote (#4): todo o lote entra no ciclo 0, antes de executar().
// ---------------------------------------------------------------------------
void Simulador::carregar_lote(const std::vector<EntradaLote>& lote) {
    if (iniciado_) throw std::logic_error("lote em execucao: novos processos sao proibidos");
    if (!processos_.empty()) throw std::logic_error("lote ja carregado: novos processos sao proibidos");
    if (lote.empty()) throw std::invalid_argument("lote vazio");

    // Lê todos os programas antes de registrar qualquer processo: um programa
    // inválido aborta a carga inteira com uma mensagem clara.
    std::vector<Programa> programas;
    programas.reserve(lote.size());
    for (const auto& entrada : lote) programas.push_back(carregar_programa(entrada.caminho));

    // O vetor é preenchido de uma vez: os ponteiros entregues ao escalonador
    // continuam válidos durante toda a simulação.
    processos_.resize(lote.size());
    for (std::size_t i = 0; i < lote.size(); ++i) {
        PCB& p = processos_[i];
        p.pid = static_cast<int>(i);
        p.nome = lote[i].caminho;
        p.prioridade = lote[i].prioridade;
        p.burst_estimado = lote[i].burst_estimado;
        p.estado = EstadoProcesso::PRONTO;
        p.contexto = CPUContext{}; // R0..R7 = 0, PC = 0 (início do espaço lógico), IR = 0
        p.tempos.chegada = 0;
        memoria_->carregar_processo(p.pid, montar_imagem(programas[i]));
    }
    for (auto& p : processos_) escalonador_->inserir(&p);
    restantes_ = processos_.size();
}

// ---------------------------------------------------------------------------
// Laço principal (#3)
// ---------------------------------------------------------------------------
void Simulador::executar() {
    if (concluido_) throw std::logic_error("simulacao ja executada");
    if (processos_.empty()) throw std::logic_error("carregue o lote antes de executar");
    iniciado_ = true;

    Ciclo agora = 0;
    while (restantes_ > 0) {
        for (auto& nucleo : nucleos_) passo(nucleo, agora); // ordem fixa de id: determinismo
        // Invariante: processo não terminado está na fila ou em um núcleo. Se não
        // estiver em lugar nenhum, falha com mensagem em vez de girar para sempre.
        const bool algum_ocupado = std::any_of(nucleos_.begin(), nucleos_.end(),
                                               [](const Nucleo& n) { return n.processo != nullptr; });
        if (restantes_ > 0 && !algum_ocupado && escalonador_->vazio()) {
            throw std::logic_error("simulador: processos pendentes fora da fila e dos nucleos");
        }
        agora = proximo_ciclo(agora);
    }

    for (const auto& p : processos_) makespan_ = std::max(makespan_, p.tempos.termino);
    for (auto& n : nucleos_) {
        auto& e = n.estatisticas;
        e.ciclos_ocioso = makespan_ - e.ciclos_ocupado - e.ciclos_disco - e.ciclos_troca_contexto;
        e.processos_atendidos = static_cast<uint32_t>(n.pids.size());
    }
    concluido_ = true;
}

// Salta ciclos em que nenhum núcleo pode mudar de estado. Se há fila e núcleo
// ocioso, o próximo ciclo é o seguinte (o ocioso pega trabalho já); senão,
// nada acontece até o primeiro núcleo ocupado ficar livre.
Ciclo Simulador::proximo_ciclo(Ciclo agora) const {
    Ciclo proximo = std::numeric_limits<Ciclo>::max();
    bool ha_ocioso = false;
    for (const auto& n : nucleos_) {
        if (n.processo) proximo = std::min(proximo, n.livre_em);
        else ha_ocioso = true;
    }
    if ((ha_ocioso && !escalonador_->vazio()) || proximo == std::numeric_limits<Ciclo>::max()) {
        return agora + 1;
    }
    return std::max(agora + 1, proximo);
}

void Simulador::passo(Nucleo& nucleo, Ciclo agora) {
    if (nucleo.livre_em > agora) return; // ainda executando instrução ou trocando contexto

    // 1. Fim da fatia: preempta se o escalonador concordar; senão renova o quantum.
    if (nucleo.processo && escalonador_->preemptivo() && nucleo.fatia >= escalonador_->quantum()) {
        if (escalonador_->preemptar(*nucleo.processo, nucleo.fatia)) {
            PCB* p = nucleo.processo;
            salvar_contexto(nucleo);
            ++p->preempcoes;
            escalonador_->inserir(p);
        } else {
            nucleo.fatia = 0;
        }
    }

    // 2. Núcleo sem processo: despacha o próximo da fila (distribuição, #13).
    if (!nucleo.processo) {
        PCB* p = escalonador_->proximo_processo();
        if (!p) return; // ocioso
        despachar(nucleo, p, agora);
        if (nucleo.livre_em > agora) return; // pagando o custo da troca de contexto
    }

    // 3. Uma instrução.
    executar_instrucao(nucleo, agora);
}

// ---------------------------------------------------------------------------
// Troca de contexto (#5)
// ---------------------------------------------------------------------------
void Simulador::salvar_contexto(Nucleo& nucleo) {
    PCB* p = nucleo.processo;
    p->contexto = nucleo.cpu.salvarContexto(); // R0..R7, PC, IR
    p->estado = EstadoProcesso::PRONTO;
    nucleo.processo = nullptr;
}

void Simulador::despachar(Nucleo& nucleo, PCB* p, Ciclo agora) {
    nucleo.cpu.restaurarContexto(p->contexto);
    nucleo.processo = p;
    nucleo.fatia = 0;
    nucleo.livre_em = agora + config_.custo_troca_contexto;
    nucleo.pids.insert(p->pid);
    ++nucleo.estatisticas.trocas_contexto;
    nucleo.estatisticas.ciclos_troca_contexto += config_.custo_troca_contexto;

    p->estado = EstadoProcesso::EXECUTANDO;
    p->ultimo_nucleo = nucleo.estatisticas.id;
    if (!p->tempos.iniciou) {
        p->tempos.iniciou = true;
        p->tempos.inicio = agora;
    }
}

void Simulador::executar_instrucao(Nucleo& nucleo, Ciclo agora) {
    PCB& p = *nucleo.processo;
    BarramentoNucleo barramento(*memoria_, p.pid, agora, config_.custo_acesso_ram, config_.custo_acesso_disco);

    bool erro = false;
    try {
        nucleo.cpu.step(barramento);
        ++p.instrucoes_executadas;
        if (p.instrucoes_executadas >= LIMITE_INSTRUCOES && !nucleo.cpu.isHalted()) {
            std::cerr << "[simulador] " << p.nome << " excedeu " << LIMITE_INSTRUCOES
                      << " instrucoes sem HALT (abortado)\n";
            erro = true;
        }
    } catch (const std::exception& e) {
        // Interrupção de hardware (opcode inválido, endereço inválido): aborta só este processo.
        std::cerr << "[simulador] " << p.nome << " abortado: " << e.what() << '\n';
        erro = true;
    }

    const Ciclo custo = std::max<Ciclo>(barramento.custo(), 1);
    p.tempos.execucao += custo;
    p.faltas_pagina += barramento.faltas();
    // O tempo parado à espera do disco é do processo (execução), mas não é trabalho útil do núcleo.
    const Ciclo disco = std::min<Ciclo>(custo, static_cast<Ciclo>(barramento.faltas()) * config_.custo_acesso_disco);
    nucleo.estatisticas.ciclos_disco += disco;
    nucleo.estatisticas.ciclos_ocupado += custo - disco;
    nucleo.fatia += custo;
    nucleo.livre_em = agora + custo;

    if (erro || nucleo.cpu.isHalted()) {
        p.estado = erro ? EstadoProcesso::ABORTADO : EstadoProcesso::FINALIZADO;
        p.contexto = nucleo.cpu.salvarContexto(); // estado final, útil para conferência
        p.tempos.termino = agora + custo;
        memoria_->liberar_processo(p.pid);
        nucleo.processo = nullptr;
        --restantes_;
    }
}

ResultadoSimulacao Simulador::resultado() const {
    if (!concluido_) throw std::logic_error("resultado indisponivel: execute a simulacao primeiro");
    ResultadoSimulacao r;
    r.config = config_;
    r.makespan = makespan_;
    r.processos = processos_;
    for (const auto& n : nucleos_) r.nucleos.push_back(n.estatisticas);
    r.faltas_pagina = memoria_->faltas_pagina();
    return r;
}
