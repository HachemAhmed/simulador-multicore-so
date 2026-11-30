#include "exportador_csv.hpp"

#include "../../src/metricas/formato_csv.hpp" // formato único, compartilhado com o multicore

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

std::vector<EntradaLoteBaseline> lerLoteBaseline(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    if (!arquivo) throw std::runtime_error("lote: nao foi possivel abrir " + caminho);

    std::vector<EntradaLoteBaseline> lote;
    std::string linha;
    int numero = 0;
    while (std::getline(arquivo, linha)) {
        ++numero;
        linha = linha.substr(0, linha.find('#'));
        std::istringstream campos(linha);
        EntradaLoteBaseline e;
        if (!(campos >> e.caminho)) continue; // linha vazia ou só comentário
        long long burst = -1;
        std::string sobra;
        if (!(campos >> e.prioridade >> burst) || (campos >> sobra) || burst < 0) {
            throw std::runtime_error(caminho + ":" + std::to_string(numero) +
                                     ": esperado 'programa prioridade burst_estimado'");
        }
        e.burst_estimado = static_cast<uint32_t>(burst);
        lote.push_back(e);
    }
    if (lote.empty()) throw std::runtime_error("lote: nenhum programa em " + caminho);
    return lote;
}

void exportarCsvBaseline(const std::vector<EntradaLoteBaseline>& lote, const std::vector<JobMetrics>& metricas,
                         const std::string& caminhoLote, const std::string& dirSaida) {
    const std::string rotulo = "baseline";
    std::filesystem::create_directories(dirSaida);

    uint64_t relogio = 0, somaEspera = 0, somaRetorno = 0, ciclosDisco = 0;
    uint32_t concluidos = 0;
    for (std::size_t i = 0; i < metricas.size(); ++i) {
        const JobMetrics& m = metricas[i];
        LinhaProcesso p;
        p.rotulo = rotulo;
        p.pid = static_cast<int>(i);
        p.nome = lote[i].caminho;
        p.prioridade = lote[i].prioridade;
        p.burst_estimado = lote[i].burst_estimado;
        p.instrucoes = m.instrucoesExecutadas;
        p.chegada = 0;
        p.inicio = relogio;
        p.execucao = m.clockTotal;
        p.termino = relogio + m.clockTotal;
        p.retorno = p.termino - p.chegada;
        p.espera = p.retorno - p.execucao;
        p.erro = m.erroKernel;
        relogio = p.termino;
        ciclosDisco += static_cast<uint64_t>(m.acessosDisco) * 50; // carga do job: 50 ciclos por acesso a disco
        somaEspera += p.espera;
        somaRetorno += p.retorno;
        if (!m.erroKernel) ++concluidos;
        formato_csv::acrescentar(dirSaida, p);
    }

    const uint64_t makespan = relogio;
    const double n = static_cast<double>(metricas.size());

    LinhaNucleo nucleo;
    nucleo.rotulo = rotulo;
    nucleo.nucleo = 0;
    // Um núcleo, nunca ocioso (jobs em sequência, sem custo de troca): o tempo é
    // trabalho útil ou espera de disco (carga de cada job), como no multicore.
    nucleo.ciclos_disco = ciclosDisco;
    nucleo.ciclos_ocupado = makespan - ciclosDisco;
    const double util = makespan ? static_cast<double>(nucleo.ciclos_ocupado) / static_cast<double>(makespan) : 0.0;
    nucleo.eficiencia = util;
    nucleo.processos_atendidos = static_cast<uint32_t>(metricas.size());
    nucleo.trocas_contexto = static_cast<uint32_t>(metricas.size());
    formato_csv::acrescentar(dirSaida, nucleo);

    LinhaResumo r;
    r.rotulo = rotulo;
    r.versao = "baseline";
    r.lote = caminhoLote;
    r.nucleos = 1;
    r.escalonador = "fcfs"; // lote sequencial na ordem do manifesto
    r.modo = "nao_preemptivo";
    r.quantum = 0;
    r.substituicao = "nenhuma";
    r.processos = static_cast<uint32_t>(metricas.size());
    r.makespan = makespan;
    r.espera_media = n > 0 ? static_cast<double>(somaEspera) / n : 0.0;
    r.retorno_medio = n > 0 ? static_cast<double>(somaRetorno) / n : 0.0;
    r.utilizacao_cpu = util;
    r.throughput = makespan ? concluidos * 1000.0 / static_cast<double>(makespan) : 0.0;
    r.trocas_contexto = metricas.size();
    r.faltas_pagina = 0;
    r.molduras = 0; // sem paginação: o programa inteiro fica na RAM de 64K palavras
    formato_csv::acrescentar(dirSaida, r);
}
