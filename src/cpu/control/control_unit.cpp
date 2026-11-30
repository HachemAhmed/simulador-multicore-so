#include "control_unit.hpp"
#include <stdexcept>
#include <string>

ControlUnit::ControlUnit() : haltStatus(false) {}

void ControlUnit::reset() { haltStatus = false; }

bool ControlUnit::isHalted() const { return haltStatus; }

// --- Busca --------------------------------------------------------------------
uint16_t ControlUnit::fetch(RegisterBank& regBank, BarramentoMemoria& memoria) {
    const uint16_t IR = memoria.ler(regBank.getPC());
    regBank.setIR(IR);
    regBank.incrementPC();
    return IR;
}

// --- Decodificação ------------------------------------------------------------
InstrucaoDecodificada ControlUnit::decode(uint16_t IR) const {
    InstrucaoDecodificada instr;
    instr.opcode = (IR >> 12) & 0x000F;
    instr.regDest = (IR >> 8) & 0x000F;
    instr.regF1 = (IR >> 4) & 0x000F;
    instr.regF2 = IR & 0x000F;
    instr.endereco = IR & 0x00FF;
    instr.enderecoJump = IR & 0x0FFF;
    return instr;
}

// --- Despacho para a ULA --------------------------------------------------------
void ControlUnit::dispararULA(RegisterBank& regBank, ULA& ula, uint16_t opcode,
                              uint16_t regDest, uint16_t regF1, uint16_t regF2) {
    const uint16_t val1 = regBank.read(regF1);
    const uint16_t val2 = regBank.read(regF2);
    if (!ula.executeOpcode(opcode, val1, val2)) {
        throw std::runtime_error("ControlUnit::dispararULA - opcode invalido: " + std::to_string(opcode));
    }
    regBank.write(regDest, static_cast<uint16_t>(ula.result));
}

// --- Execução -----------------------------------------------------------------
// Os endereços das instruções já são lógicos: não há base física a somar.
void ControlUnit::execute(const InstrucaoDecodificada& instr, RegisterBank& regBank,
                          ULA& ula, BarramentoMemoria& memoria) {
    switch (instr.opcode) {
    case OP_LOAD:
        regBank.write(instr.regDest, memoria.ler(instr.endereco));
        break;
    case OP_STORE:
        memoria.escrever(instr.endereco, regBank.read(instr.regDest));
        break;
    case OP_ADD:
    case OP_SUB:
    case OP_AND:
    case OP_OR:
        dispararULA(regBank, ula, instr.opcode, instr.regDest, instr.regF1, instr.regF2);
        break;
    case OP_BEQ:
        // Comparação via subtração na ULA; a UC decide o desvio.
        ula.execute(SUB, regBank.read(instr.regDest), regBank.read(instr.regF1));
        if (ula.result == 0) {
            regBank.setPC(instr.endereco);
        }
        break;
    case OP_JUMP:
        regBank.setPC(instr.enderecoJump);
        break;
    case OP_HALT:
        haltStatus = true;
        break;
    default:
        throw std::runtime_error("ControlUnit::execute - opcode invalido: 0x" + std::to_string(instr.opcode));
    }
}

void ControlUnit::step(RegisterBank& regBank, ULA& ula, BarramentoMemoria& memoria) {
    if (haltStatus) return;
    const uint16_t IR = fetch(regBank, memoria);
    execute(decode(IR), regBank, ula, memoria);
}
