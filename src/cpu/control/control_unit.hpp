#ifndef CONTROL_UNIT_HPP
#define CONTROL_UNIT_HPP

#include "../../defines.hpp"
#include "../barramento.hpp"
#include "../registers/register_bank.hpp"
#include "../ula/ula.hpp"
#include <cstdint>

/**
 * Layout de bits (igual ao baseline):
 *   [15:12] opcode | [11:8] regDest | [7:4] regF1 | [3:0] regF2
 *   Tipo I (LOAD/STORE/BEQ): [7:0] endereço (8 bits)
 *   JUMP: [11:0] endereço (12 bits)
 */
struct InstrucaoDecodificada {
    uint16_t opcode = 0;
    uint16_t regDest = 0;
    uint16_t regF1 = 0;
    uint16_t regF2 = 0;
    uint16_t endereco = 0;
    uint16_t enderecoJump = 0;
};

/**
 * Unidade de Controle: ciclo Busca -> Decodificação -> Execução.
 *
 * Portada do baseline. Única mudança: todo acesso à memória passa pelo
 * BarramentoMemoria recebido em step(), com ENDEREÇOS LÓGICOS do processo
 * (sem somar a base física 0x0200 e sem contadores globais), para que vários
 * núcleos executem processos diferentes sobre a mesma memória.
 */
class ControlUnit {
private:
    bool haltStatus;

    void dispararULA(RegisterBank& regBank, ULA& ula, uint16_t opcode,
                     uint16_t regDest, uint16_t regF1, uint16_t regF2);

public:
    ControlUnit();

    void reset();
    bool isHalted() const;

    /// Busca: lê a instrução em PC (lógico), grava no IR e incrementa o PC.
    uint16_t fetch(RegisterBank& regBank, BarramentoMemoria& memoria);

    /// Decodificação por mascaramento de bits.
    InstrucaoDecodificada decode(uint16_t IR) const;

    /// Execução. @throws std::runtime_error para opcode inválido.
    void execute(const InstrucaoDecodificada& instr, RegisterBank& regBank,
                 ULA& ula, BarramentoMemoria& memoria);

    /// Ciclo completo de uma instrução. Não faz nada se já estiver em HALT.
    void step(RegisterBank& regBank, ULA& ula, BarramentoMemoria& memoria);
};

#endif // CONTROL_UNIT_HPP
