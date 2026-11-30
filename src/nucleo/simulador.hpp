#ifndef NUCLEO_SIMULADOR_HPP
#define NUCLEO_SIMULADOR_HPP

#include "../comum/config.hpp"
#include "../escalonador/escalonador.hpp"
#include "../loader/lote.hpp"
#include "../memoria/memoria.hpp"
#include "../processo/pcb.hpp"
#include <memory>
#include <vector>

/**
 * Contabilidade de um núcleo. Invariante (conferida nos testes do #6):
 *   ciclos_ocupado + ciclos_troca_contexto + ciclos_ocioso == makespan
 */
struct EstatisticasNucleo {
    int id = 0;
    Ciclo ciclos_ocupado = 0;          ///< executando instruções (inclui faltas de página)
    Ciclo ciclos_troca_contexto = 0;   ///< sobrecarga de salvar/restaurar contexto
    Ciclo ciclos_ocioso = 0;           ///< sem processo (fila vazia)
    uint32_t trocas_contexto = 0;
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
 * Simulador multicore (#3): n núcleos, cada um com sua CPU, sobre UMA memória.
 *
 * Escalonador e memória são injetados: nos testes, use EscalonadorMock e
 * MemoriaMock; na integração (#20), as implementações reais.
 *
 * Determinismo: relógio global de ciclos e núcleos avançando em ordem fixa de
 * id a cada passo. Mesma entrada + mesma Config => mesmos CSVs.
 */
class Simulador {
public:
    Simulador(Config config, std::unique_ptr<Escalonador> escalonador, std::unique_ptr<Memoria> memoria);
    ~Simulador();

    /**
     * Cria um PCB por entrada (pid = posição no lote, a partir de 0), carrega a
     * imagem na memória e insere no escalonador, tudo no ciclo 0. (#4)
     * @throws std::logic_error se chamado depois de executar(): é proibido
     *         admitir processos durante a execução do lote.
     */
    void carregar_lote(const std::vector<EntradaLote>& lote);

    /// Executa até todos os processos terminarem. (#3)
    void executar();

    ResultadoSimulacao resultado() const;

private:
    Config config_;
    std::unique_ptr<Escalonador> escalonador_;
    std::unique_ptr<Memoria> memoria_;
    std::vector<PCB> processos_;
    bool iniciado_ = false;
};

#endif // NUCLEO_SIMULADOR_HPP
