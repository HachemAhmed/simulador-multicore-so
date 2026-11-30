#ifndef DEFINES_HPP
#define DEFINES_HPP

/**
 * Conjunto de instruções (ISA) da máquina RISC de 16 bits, herdado do baseline.
 * Formato: [15:12] opcode | [11:8] regDest | [7:4] regF1 | [3:0] regF2
 *          LOAD/STORE/BEQ: [7:0] endereço | JUMP: [11:0] endereço
 *
 * Diferença em relação ao baseline: lá os endereços dos jobs eram relativos à
 * base física 0x0200 (área do SO). Aqui eles são ENDEREÇOS LÓGICOS do processo,
 * traduzidos pela memória paginada (ver memoria/memoria.hpp).
 */
enum Opcodes {
    OP_LOAD  = 0x1, // Memória -> Registrador
    OP_ADD   = 0x2, // Soma
    OP_STORE = 0x3, // Registrador -> Memória
    OP_SUB   = 0x4, // Subtração
    OP_AND   = 0x5, // AND bit a bit
    OP_OR    = 0x6, // OR bit a bit
    OP_BEQ   = 0x7, // Desvio se igual
    OP_JUMP  = 0x8, // Salto incondicional
    OP_HALT  = 0xF  // Fim do processo
};

#endif // DEFINES_HPP
