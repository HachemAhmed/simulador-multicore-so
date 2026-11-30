#ifndef CPU_BARRAMENTO_HPP
#define CPU_BARRAMENTO_HPP

#include <cstdint>

/**
 * Barramento de memória visto pela CPU.
 *
 * No baseline a Unidade de Controle chamava as funções globais
 * LerMemoria/EscreverMemoria com endereço FÍSICO. No multicore cada núcleo
 * entrega à CPU um barramento ligado ao processo em execução, e a CPU passa a
 * enxergar apenas ENDEREÇOS LÓGICOS (16 bits). A tradução bloco + deslocamento,
 * as faltas de página e a contagem de ciclos ficam atrás desta interface.
 *
 * Quem implementa: o núcleo (#3), adaptando Memoria (memoria/memoria.hpp)
 * para o processo corrente. Nos testes, qualquer mock serve.
 */
class BarramentoMemoria {
public:
    virtual ~BarramentoMemoria() = default;

    /// Lê a palavra de 16 bits no endereço lógico do processo corrente.
    virtual uint16_t ler(uint16_t endereco_logico) = 0;

    /// Escreve a palavra de 16 bits no endereço lógico do processo corrente.
    virtual void escrever(uint16_t endereco_logico, uint16_t valor) = 0;
};

#endif // CPU_BARRAMENTO_HPP
