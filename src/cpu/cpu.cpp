#include "cpu.hpp"

CPU::CPU() { reset(); }

void CPU::reset() {
    regBank.reset();
    regBank.setPC(0);
    controlUnit.reset();
}

bool CPU::isHalted() const { return controlUnit.isHalted(); }

void CPU::step(BarramentoMemoria& memoria) { controlUnit.step(regBank, ula, memoria); }

CPUContext CPU::salvarContexto() const { return regBank.getContext(); }

void CPU::restaurarContexto(const CPUContext& contexto) {
    regBank.setContext(contexto);
    controlUnit.reset(); // um processo restaurado nunca está em HALT
}

void CPU::imprimirEstado(std::ostream& out) const { regBank.imprimirEstado(out); }

RegisterBank& CPU::getRegisterBank() { return regBank; }

const RegisterBank& CPU::getRegisterBank() const { return regBank; }
