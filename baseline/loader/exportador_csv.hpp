#ifndef EXPORTADOR_CSV_HPP
#define EXPORTADOR_CSV_HPP

#include "clock_types.hpp"
#include <cstdint>
#include <string>
#include <vector>

/**
 * Adaptação do baseline para a comparação com o multicore (issue #18).
 *
 * O baseline passa a ler o MESMO manifesto de lote do multicore
 * (lotes/<nome>.lote: "programa prioridade burst") e a gravar as MESMAS métricas,
 * no MESMO formato CSV (src/metricas/formato_csv.hpp, incluído daqui).
 */
struct EntradaLoteBaseline {
    std::string caminho;
    int prioridade = 0;
    uint32_t burst_estimado = 0;
};

/// Lê o manifesto do lote (mesmo formato do multicore).
std::vector<EntradaLoteBaseline> lerLoteBaseline(const std::string& caminho);

/**
 * Converte as métricas de cada job em resumo.csv, processos.csv e nucleos.csv.
 *
 * O baseline zera o relógio a cada job; aqui os tempos são ACUMULADOS ao longo
 * do lote, como num único núcleo executando FCFS sem preempção:
 *   inicio_i = termino_{i-1};  execucao_i = clock do job i;  termino_i = inicio_i + execucao_i
 * Cada job conta como 1 despacho (trocas_contexto), sem custo de troca, e não
 * há paginação (faltas = 0).
 */
void exportarCsvBaseline(const std::vector<EntradaLoteBaseline>& lote, const std::vector<JobMetrics>& metricas,
                         const std::string& caminhoLote, const std::string& dirSaida);

#endif // EXPORTADOR_CSV_HPP
