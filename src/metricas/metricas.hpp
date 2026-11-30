#ifndef METRICAS_METRICAS_HPP
#define METRICAS_METRICAS_HPP

#include "../nucleo/simulador.hpp"
#include "formato_csv.hpp"
#include <string>
#include <vector>

/// Métricas de uma execução, já no formato dos CSVs.
struct MetricasExecucao {
    LinhaResumo resumo;
    std::vector<LinhaProcesso> processos;
    std::vector<LinhaNucleo> nucleos;
};

/// Calcula as métricas a partir do resultado da simulação (fórmulas em docs/interfaces.md). (#6)
MetricasExecucao calcular_metricas(const ResultadoSimulacao& resultado);

/// Acrescenta a execução aos três CSVs em `dir` (cria o diretório se preciso).
void gravar_metricas(const MetricasExecucao& metricas, const std::string& dir);

#endif // METRICAS_METRICAS_HPP
