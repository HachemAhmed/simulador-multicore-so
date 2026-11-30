#ifndef COMUM_CONFIG_HPP
#define COMUM_CONFIG_HPP

#include "tipos.hpp"
#include <string>

enum class PoliticaEscalonamento { FCFS, SJN, RR, PRIORIDADE };
enum class PoliticaSubstituicaoTipo { FIFO, LRU };

/**
 * Configuração de uma execução do simulador.
 *
 * Lida de um arquivo "chave = valor" (ver config/padrao.cfg) e, em seguida,
 * sobrescrita por argumentos "chave=valor" da linha de comando, o que permite
 * aos scripts de experimentos variar um parâmetro sem criar um arquivo novo.
 *
 * Modelo de custo: os valores padrão reproduzem o do baseline (1 ciclo por
 * acesso à RAM, inclusive a busca da instrução; 50 ciclos por acesso a disco),
 * para que a comparação multicore x baseline seja justa.
 */
struct Config {
    // --- Arquitetura ---------------------------------------------------------
    int nucleos = 4;                     ///< n núcleos compartilhando a memória

    // --- Escalonamento -------------------------------------------------------
    PoliticaEscalonamento escalonador = PoliticaEscalonamento::FCFS;
    bool preemptivo = false;             ///< false: roda até o fim; true: respeita o quantum
    Ciclo quantum = 20;                  ///< em ciclos; ignorado se preemptivo == false

    // --- Memória -------------------------------------------------------------
    PoliticaSubstituicaoTipo substituicao = PoliticaSubstituicaoTipo::LRU;
    uint32_t molduras = 32;              ///< molduras físicas (padrão do projeto: 32; até 1024)

    // --- Modelo de custo (ciclos) ---------------------------------------------
    Ciclo custo_acesso_ram = 1;          ///< cada leitura/escrita na RAM, inclusive a busca
    Ciclo custo_acesso_disco = 50;       ///< cada falta de página (paginação por demanda: não
                                         ///< há custo separado de carga; no baseline, é a carga do job)
    Ciclo custo_troca_contexto = 1;      ///< salvar + restaurar contexto no núcleo

    // --- Entrada e saída -----------------------------------------------------
    std::string lote = "lotes/exemplo.lote"; ///< manifesto do lote (ver docs/interfaces.md)
    std::string dir_saida = "resultados";    ///< onde os CSVs são acrescentados
    std::string rotulo;                      ///< identifica a execução nos CSVs (vazio = gerado)
};

/// Lê um arquivo de configuração. Lança std::runtime_error se houver chave ou valor inválido.
Config carregar_config(const std::string& caminho);

/// Aplica um único "chave = valor" sobre a configuração (usado pelo arquivo e pela CLI).
void aplicar_parametro(Config& config, const std::string& chave, const std::string& valor);

/// Rótulo padrão da execução, ex.: "mc_n4_rr_preemptivo_q20_lru".
std::string rotulo_padrao(const Config& config);

std::string para_texto(PoliticaEscalonamento politica);   ///< "fcfs" | "sjn" | "rr" | "prioridade"
std::string para_texto(PoliticaSubstituicaoTipo politica); ///< "fifo" | "lru"

#endif // COMUM_CONFIG_HPP
