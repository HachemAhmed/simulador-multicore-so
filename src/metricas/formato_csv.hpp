#ifndef METRICAS_FORMATO_CSV_HPP
#define METRICAS_FORMATO_CSV_HPP

/**
 * Formato ÚNICO dos logs de métricas, usado pelo multicore E pelo baseline.
 *
 * Header-only e sem dependências do resto do src/, para que o baseline possa
 * incluí-lo diretamente (#18):  #include "../src/metricas/formato_csv.hpp"
 *
 * Três arquivos em <dir_saida>/, sempre ACRESCENTADOS (uma execução não apaga
 * a anterior). O cabeçalho é escrito só quando o arquivo é criado. A coluna
 * `rotulo` liga as linhas dos três arquivos à mesma execução.
 *
 *   resumo.csv    uma linha por execução
 *   processos.csv uma linha por processo
 *   nucleos.csv   uma linha por núcleo
 *
 * Unidades: tempos em ciclos; utilizacao_cpu e eficiencia em [0,1];
 * throughput em processos por 1000 ciclos. Decimais com ponto, 4 casas.
 * Definições das métricas: docs/interfaces.md.
 */

#include <cstdint>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

struct LinhaResumo {
    std::string rotulo;
    std::string versao;        ///< "multicore" | "baseline"
    std::string lote;
    int nucleos = 1;
    std::string escalonador;   ///< "fcfs" | "sjn" | "rr" | "prioridade"
    std::string modo;          ///< "preemptivo" | "nao_preemptivo"
    uint64_t quantum = 0;      ///< 0 no modo não preemptivo
    std::string substituicao;  ///< "fifo" | "lru" | "nenhuma" (baseline)
    uint32_t processos = 0;
    uint64_t makespan = 0;
    double espera_media = 0;
    double retorno_medio = 0;
    double utilizacao_cpu = 0;
    double throughput = 0;
    uint64_t trocas_contexto = 0;
    uint64_t faltas_pagina = 0;
    uint32_t molduras = 0;     ///< molduras físicas; 0 = sem paginação (baseline)
};

struct LinhaProcesso {
    std::string rotulo;
    int pid = 0;
    std::string nome;
    int prioridade = 0;
    uint32_t burst_estimado = 0;
    uint32_t instrucoes = 0;
    uint64_t chegada = 0;
    uint64_t inicio = 0;
    uint64_t termino = 0;
    uint64_t execucao = 0;
    uint64_t espera = 0;
    uint64_t retorno = 0;
    uint32_t preempcoes = 0;
    uint32_t faltas_pagina = 0;
    bool erro = false;
};

struct LinhaNucleo {
    std::string rotulo;
    int nucleo = 0;
    uint64_t ciclos_ocupado = 0;          ///< trabalho útil
    uint64_t ciclos_disco = 0;            ///< parado à espera do disco
    uint64_t ciclos_troca_contexto = 0;
    uint64_t ciclos_ocioso = 0;
    double eficiencia = 0;
    uint32_t processos_atendidos = 0;
    uint32_t trocas_contexto = 0;
};

namespace formato_csv {

inline const char* const CABECALHO_RESUMO =
    "rotulo,versao,lote,nucleos,escalonador,modo,quantum,substituicao,processos,makespan,"
    "espera_media,retorno_medio,utilizacao_cpu,throughput,trocas_contexto,faltas_pagina,molduras";
inline const char* const CABECALHO_PROCESSOS =
    "rotulo,pid,nome,prioridade,burst_estimado,instrucoes,chegada,inicio,termino,execucao,"
    "espera,retorno,preempcoes,faltas_pagina,erro";
inline const char* const CABECALHO_NUCLEOS =
    "rotulo,nucleo,ciclos_ocupado,ciclos_disco,ciclos_troca_contexto,ciclos_ocioso,eficiencia,"
    "processos_atendidos,trocas_contexto";

inline std::string decimal(double v) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(4) << v;
    return s.str();
}

inline std::string para_csv(const LinhaResumo& l) {
    std::ostringstream s;
    s << l.rotulo << ',' << l.versao << ',' << l.lote << ',' << l.nucleos << ',' << l.escalonador << ','
      << l.modo << ',' << l.quantum << ',' << l.substituicao << ',' << l.processos << ',' << l.makespan << ','
      << decimal(l.espera_media) << ',' << decimal(l.retorno_medio) << ',' << decimal(l.utilizacao_cpu) << ','
      << decimal(l.throughput) << ',' << l.trocas_contexto << ',' << l.faltas_pagina << ',' << l.molduras;
    return s.str();
}

inline std::string para_csv(const LinhaProcesso& l) {
    std::ostringstream s;
    s << l.rotulo << ',' << l.pid << ',' << l.nome << ',' << l.prioridade << ',' << l.burst_estimado << ','
      << l.instrucoes << ',' << l.chegada << ',' << l.inicio << ',' << l.termino << ',' << l.execucao << ','
      << l.espera << ',' << l.retorno << ',' << l.preempcoes << ',' << l.faltas_pagina << ',' << (l.erro ? 1 : 0);
    return s.str();
}

inline std::string para_csv(const LinhaNucleo& l) {
    std::ostringstream s;
    s << l.rotulo << ',' << l.nucleo << ',' << l.ciclos_ocupado << ',' << l.ciclos_disco << ','
      << l.ciclos_troca_contexto << ','
      << l.ciclos_ocioso << ',' << decimal(l.eficiencia) << ',' << l.processos_atendidos << ','
      << l.trocas_contexto;
    return s.str();
}

/// Acrescenta uma linha ao CSV, escrevendo o cabeçalho se o arquivo ainda não existe ou está vazio.
inline void acrescentar(const std::string& caminho, const char* cabecalho, const std::string& linha) {
    bool vazio;
    {
        std::ifstream existente(caminho, std::ios::ate);
        vazio = !existente || existente.tellg() == 0;
    }
    std::ofstream saida(caminho, std::ios::app);
    if (!saida) throw std::runtime_error("nao foi possivel abrir " + caminho);
    if (vazio) saida << cabecalho << '\n';
    saida << linha << '\n';
}

inline void acrescentar(const std::string& dir, const LinhaResumo& l) {
    acrescentar(dir + "/resumo.csv", CABECALHO_RESUMO, para_csv(l));
}
inline void acrescentar(const std::string& dir, const LinhaProcesso& l) {
    acrescentar(dir + "/processos.csv", CABECALHO_PROCESSOS, para_csv(l));
}
inline void acrescentar(const std::string& dir, const LinhaNucleo& l) {
    acrescentar(dir + "/nucleos.csv", CABECALHO_NUCLEOS, para_csv(l));
}

} // namespace formato_csv

#endif // METRICAS_FORMATO_CSV_HPP
