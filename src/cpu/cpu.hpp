#ifndef CPU_HPP
#define CPU_HPP

#include "barramento.hpp"
#include "control/control_unit.hpp"
#include "registers/register_bank.hpp"
#include "ula/ula.hpp"
#include <cstdint>
#include <iostream>

/**
 * CPU de um núcleo: integra Banco de Registradores, ULA e Unidade de Controle
 * (mesma organização do baseline). Cada núcleo tem a sua CPU; a memória é
 * compartilhada e chega pelo BarramentoMemoria a cada step().
 *
 * Troca de contexto (#5): o estado completo (R0..R7, PC, IR) é o CPUContext
 * do baseline, salvo/restaurado no PCB via salvarContexto()/restaurarContexto().
 */
class CPU {
private:
    RegisterBank regBank;
    ULA ula;
    ControlUnit controlUnit;

public:
    CPU();

    /// Zera registradores, PC = 0 (início do espaço lógico) e limpa o HALT.
    void reset();

    bool isHalted() const;

    /// Executa uma instrução do processo ligado ao barramento.
    void step(BarramentoMemoria& memoria);

    /// Estado de hardware a ser guardado no PCB.
    CPUContext salvarContexto() const;

    /// Carrega o estado do PCB nos registradores e limpa o HALT.
    void restaurarContexto(const CPUContext& contexto);

    void imprimirEstado(std::ostream& out = std::cout) const;

    RegisterBank& getRegisterBank();
    const RegisterBank& getRegisterBank() const;
};

#endif // CPU_HPP
