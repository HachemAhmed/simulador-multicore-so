#ifndef PROCESSO_PCB_HPP
#define PROCESSO_PCB_HPP

#include "../comum/tipos.hpp"
#include "../cpu/registers/register_bank.hpp" // CPUContext
#include <cstdint>
#include <string>

enum class EstadoProcesso {
    PRONTO,      ///< na fila de prontos (todo o lote começa aqui, no ciclo 0)
    EXECUTANDO,  ///< ocupando um núcleo
    FINALIZADO,  ///< executou HALT
    ABORTADO     ///< erro de execução (opcode inválido, endereço inválido...)
};

/**
 * Tempos para as métricas, todos em ciclos do relógio global.
 * Definições (Tanenbaum):
 *   retorno = termino - chegada
 *   espera  = retorno - execucao   (tudo que não foi execução: fila de prontos
 *                                   e sobrecarga de troca de contexto)
 */
struct TemposProcesso {
    Ciclo chegada = 0;      ///< sempre 0: lote inicial, sem admissões depois
    bool iniciou = false;   ///< false até a primeira vez em um núcleo
    Ciclo inicio = 0;       ///< ciclo da primeira execução (válido se iniciou)
    Ciclo termino = 0;      ///< ciclo em que finalizou ou abortou
    Ciclo execucao = 0;     ///< ciclos ocupando um núcleo (instruções + faltas de página)
};

/**
 * Process Control Block.
 *
 * Criado uma única vez por programa do lote (#4) e nunca durante a simulação.
 * Ponteiros para PCBs circulam entre escalonador e núcleos; o dono dos PCBs é
 * o Simulador.
 */
struct PCB {
    // --- Identificação ---------------------------------------------------------
    int pid = -1;
    std::string nome;                   ///< caminho do programa

    // --- Estado e contexto (salvo/restaurado na troca de contexto, #5) ---------
    EstadoProcesso estado = EstadoProcesso::PRONTO;
    CPUContext contexto{};              ///< R0..R7, PC (lógico) e IR

    // --- Dados para o escalonamento --------------------------------------------
    int prioridade = 0;                 ///< MENOR valor = MAIOR prioridade
    uint32_t burst_estimado = 0;        ///< instruções previstas (vem do manifesto do lote)
    uint32_t instrucoes_executadas = 0; ///< instruções concluídas até agora

    // --- Contadores e tempos para as métricas ----------------------------------
    TemposProcesso tempos;
    int ultimo_nucleo = -1;             ///< núcleo em que executou por último
    uint32_t preempcoes = 0;            ///< vezes que perdeu o núcleo por quantum
    uint32_t faltas_pagina = 0;

    uint32_t burst_restante() const {
        return burst_estimado > instrucoes_executadas ? burst_estimado - instrucoes_executadas : 0;
    }
    bool terminou() const {
        return estado == EstadoProcesso::FINALIZADO || estado == EstadoProcesso::ABORTADO;
    }
    Ciclo retorno() const { return tempos.termino - tempos.chegada; }
    Ciclo espera() const { return retorno() - tempos.execucao; }
};

#endif // PROCESSO_PCB_HPP
