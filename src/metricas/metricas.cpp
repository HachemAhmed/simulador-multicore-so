#include "metricas.hpp"

#include <filesystem>

// Definições em docs/interfaces.md, seção "Métricas".
MetricasExecucao calcular_metricas(const ResultadoSimulacao& r) {
    const Config& c = r.config;
    MetricasExecucao m;
    const std::string rotulo = c.rotulo.empty() ? rotulo_padrao(c) : c.rotulo;

    // --- Por processo -----------------------------------------------------------
    double soma_espera = 0, soma_retorno = 0;
    uint32_t concluidos = 0;
    for (const PCB& p : r.processos) {
        LinhaProcesso l;
        l.rotulo = rotulo;
        l.pid = p.pid;
        l.nome = p.nome;
        l.prioridade = p.prioridade;
        l.burst_estimado = p.burst_estimado;
        l.instrucoes = p.instrucoes_executadas;
        l.chegada = p.tempos.chegada;
        l.inicio = p.tempos.iniciou ? p.tempos.inicio : 0;
        l.termino = p.tempos.termino;
        l.execucao = p.tempos.execucao;
        l.espera = p.espera();
        l.retorno = p.retorno();
        l.preempcoes = p.preempcoes;
        l.faltas_pagina = p.faltas_pagina;
        l.erro = p.estado == EstadoProcesso::ABORTADO;
        soma_espera += static_cast<double>(l.espera);
        soma_retorno += static_cast<double>(l.retorno);
        if (p.estado == EstadoProcesso::FINALIZADO) ++concluidos;
        m.processos.push_back(l);
    }

    // --- Por núcleo ---------------------------------------------------------------
    Ciclo soma_ocupado = 0;
    uint64_t trocas = 0;
    for (const EstatisticasNucleo& e : r.nucleos) {
        LinhaNucleo l;
        l.rotulo = rotulo;
        l.nucleo = e.id;
        l.ciclos_ocupado = e.ciclos_ocupado;
        l.ciclos_disco = e.ciclos_disco;
        l.ciclos_troca_contexto = e.ciclos_troca_contexto;
        l.ciclos_ocioso = e.ciclos_ocioso;
        l.eficiencia = r.makespan ? static_cast<double>(e.ciclos_ocupado) / static_cast<double>(r.makespan) : 0.0;
        l.processos_atendidos = e.processos_atendidos;
        l.trocas_contexto = e.trocas_contexto;
        soma_ocupado += e.ciclos_ocupado;
        trocas += e.trocas_contexto;
        m.nucleos.push_back(l);
    }

    // --- Resumo da execução -------------------------------------------------------
    const double n = static_cast<double>(r.processos.size());
    const double makespan = static_cast<double>(r.makespan);
    LinhaResumo& s = m.resumo;
    s.rotulo = rotulo;
    s.versao = "multicore";
    s.lote = c.lote;
    s.nucleos = c.nucleos;
    s.escalonador = para_texto(c.escalonador);
    s.modo = c.preemptivo ? "preemptivo" : "nao_preemptivo";
    s.quantum = c.preemptivo ? c.quantum : 0;
    s.substituicao = para_texto(c.substituicao);
    s.processos = static_cast<uint32_t>(r.processos.size());
    s.makespan = r.makespan;
    s.espera_media = n > 0 ? soma_espera / n : 0.0;
    s.retorno_medio = n > 0 ? soma_retorno / n : 0.0;
    s.utilizacao_cpu = makespan > 0 ? static_cast<double>(soma_ocupado) / (makespan * r.nucleos.size()) : 0.0;
    s.throughput = makespan > 0 ? concluidos * 1000.0 / makespan : 0.0;
    s.trocas_contexto = trocas;
    s.faltas_pagina = r.faltas_pagina;
    s.molduras = c.molduras;
    return m;
}

void gravar_metricas(const MetricasExecucao& m, const std::string& dir) {
    std::filesystem::create_directories(dir);
    formato_csv::acrescentar(dir, m.resumo);
    for (const auto& p : m.processos) formato_csv::acrescentar(dir, p);
    for (const auto& n : m.nucleos) formato_csv::acrescentar(dir, n);
}
