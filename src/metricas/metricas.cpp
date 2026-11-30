#include "metricas.hpp"

#include <filesystem>

MetricasExecucao calcular_metricas(const ResultadoSimulacao&) {
    throw NaoImplementado("#6 calcular_metricas");
}

void gravar_metricas(const MetricasExecucao& m, const std::string& dir) {
    std::filesystem::create_directories(dir);
    formato_csv::acrescentar(dir, m.resumo);
    for (const auto& p : m.processos) formato_csv::acrescentar(dir, p);
    for (const auto& n : m.nucleos) formato_csv::acrescentar(dir, n);
}
