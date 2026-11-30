#ifndef NUCLEO_SIMULADOR_HPP
#define NUCLEO_SIMULADOR_HPP

#include "../comum/config.hpp"
#include "../cpu/cpu.hpp"
#include "../escalonador/escalonador.hpp"
#include "../loader/lote.hpp"
#include "../memoria/memoria.hpp"
#include "../processo/pcb.hpp"
#include <cstddef>
#include <memory>
#include <set>
#include <vector>

/**
 * Contabilidade de um núcleo. Invariante (conferida nos testes):
 *   ciclos_ocupado + ciclos_disco + ciclos_troca_contexto + ciclos_ocioso == makespan
 * Só ciclos_ocupado é trabalho útil (entra na utilização e na eficiência).
 */
struct EstatisticasNucleo {
    int id = 0;
    Ciclo ciclos_ocupado = 0;          ///< executando instruções (acessos à RAM): trabalho útil
    Ciclo ciclos_disco = 0;            ///< parado à espera do disco (faltas de página)
    Ciclo ciclos_troca_contexto = 0;   ///< sobrecarga de carregar um contexto (custo_troca_contexto)
    Ciclo ciclos_ocioso = 0;           ///< sem processo (fila vazia)
    uint32_t trocas_contexto = 0;      ///< despachos de processo neste núcleo
    uint32_t processos_atendidos = 0;  ///< processos distintos que passaram pelo núcleo
};

/// Tudo que as métricas (#6) precisam de uma execução.
struct ResultadoSimulacao {
    Config config;
    Ciclo makespan = 0;                      ///< ciclo em que o último processo terminou
    std::vector<PCB> processos;              ///< estado final, em ordem de pid
    std::vector<EstatisticasNucleo> nucleos; ///< em ordem de id
    uint64_t faltas_pagina = 0;
};

/**
 * Simulador multicore: n núcleos, cada um com a sua CPU, sobre UMA memória.
 *
 * Modelo de execução (determinístico): relógio global de ciclos; a cada ciclo
 * os núcleos são visitados em ordem fixa de id. Um núcleo livre
 *   1. preempta o processo corrente se a fatia atingiu o quantum e o
 *      escalonador concordar (salva o contexto no PCB e devolve à fila);
 *   2. se estiver sem processo, despacha o próximo da fila global
 *      (restaura o contexto; custo_troca_contexto ciclos);
 *   3. executa UMA instrução e fica ocupado pelo custo dela.
 *
 * Escalonador e memória são injetados: nos testes, os mocks; na execução real,
 * as implementações das issues #7–#17.
 */
class Simulador {
public:
    /// Limite de instruções por processo (mesma proteção do baseline contra laços sem HALT).
    static constexpr uint32_t LIMITE_INSTRUCOES = 1000000;

    Simulador(Config config, std::unique_ptr<Escalonador> escalonador, std::unique_ptr<Memoria> memoria);
    ~Simulador();

    /**
     * Cria um PCB por entrada (pid = posição no lote, a partir de 0), carrega a
     * imagem na memória e insere no escalonador, tudo no ciclo 0.
     * @throws std::logic_error se chamado depois de executar() ou duas vezes:
     *         é proibido admitir processos durante a execução do lote.
     * @throws std::runtime_error se algum programa for inválido.
     */
    void carregar_lote(const std::vector<EntradaLote>& lote);

    /// Executa até todos os processos terminarem.
    void executar();

    ResultadoSimulacao resultado() const;

private:
    struct Nucleo {
        CPU cpu;
        PCB* processo = nullptr;
        Ciclo livre_em = 0;      ///< ciclo a partir do qual o núcleo pode agir de novo
        Ciclo fatia = 0;         ///< ciclos executados desde o último despacho/renovação do quantum
        EstatisticasNucleo estatisticas;
        std::set<int> pids;      ///< processos distintos atendidos
    };

    void passo(Nucleo& nucleo, Ciclo agora);
    void salvar_contexto(Nucleo& nucleo);
    void despachar(Nucleo& nucleo, PCB* processo, Ciclo agora);
    void executar_instrucao(Nucleo& nucleo, Ciclo agora);
    Ciclo proximo_ciclo(Ciclo agora) const;

    Config config_;
    std::unique_ptr<Escalonador> escalonador_;
    std::unique_ptr<Memoria> memoria_;
    std::vector<PCB> processos_;
    std::vector<Nucleo> nucleos_;
    std::size_t restantes_ = 0;
    Ciclo makespan_ = 0;
    bool iniciado_ = false;
    bool concluido_ = false;
};

#endif // NUCLEO_SIMULADOR_HPP
