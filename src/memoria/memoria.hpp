#ifndef MEMORIA_MEMORIA_HPP
#define MEMORIA_MEMORIA_HPP

#include "../comum/tipos.hpp"
#include <cstdint>
#include <vector>

/**
 * Gerência de memória: PAGINAÇÃO (modelo Tanenbaum).
 *
 * O enunciado cita "memória segmentada" no objetivo, mas a especificação e a
 * rubrica descrevem endereço = bloco + deslocamento com substituição FIFO/LRU,
 * isto é, paginação. Segmentação fica como trabalho futuro.
 *
 *   Endereço lógico de 16 bits (palavra de 16 bits, como no baseline):
 *
 *     15                     6 5            0
 *    +------------------------+--------------+
 *    |   bloco (10 bits)      | desloc (6)   |
 *    +------------------------+--------------+
 *
 *   - 1024 blocos lógicos de 64 palavras por processo
 *   - 32 molduras físicas (2048 palavras), MENOR que o espaço lógico,
 *     para forçar substituição
 *   - endereço físico = moldura * 64 + deslocamento
 */
constexpr unsigned BITS_ENDERECO = 16;
constexpr unsigned BITS_DESLOCAMENTO = 6;
constexpr unsigned BITS_BLOCO = BITS_ENDERECO - BITS_DESLOCAMENTO; // 10
constexpr uint32_t TAM_BLOCO = 1u << BITS_DESLOCAMENTO;            // 64 palavras
constexpr uint32_t NUM_BLOCOS_LOGICOS = 1u << BITS_BLOCO;          // 1024
constexpr uint32_t NUM_MOLDURAS = 32;
constexpr uint32_t TAM_MEMORIA_FISICA = NUM_MOLDURAS * TAM_BLOCO;  // 2048 palavras
constexpr uint16_t MASCARA_DESLOCAMENTO = TAM_BLOCO - 1;           // 0x003F

static_assert(BITS_BLOCO == 10, "decisao de projeto: 10 bits de bloco");
static_assert(NUM_MOLDURAS < NUM_BLOCOS_LOGICOS, "memoria fisica deve ser menor que o espaco logico");

struct EnderecoLogico {
    uint16_t bloco;
    uint16_t deslocamento;
};

/// Fatia o endereço lógico em bloco (10 bits altos) e deslocamento (6 bits baixos).
constexpr EnderecoLogico decompor(uint16_t endereco) {
    return {static_cast<uint16_t>(endereco >> BITS_DESLOCAMENTO),
            static_cast<uint16_t>(endereco & MASCARA_DESLOCAMENTO)};
}

/// Endereço físico = moldura * 64 + deslocamento.
constexpr uint16_t endereco_fisico(uint16_t moldura, uint16_t deslocamento) {
    return static_cast<uint16_t>(moldura * TAM_BLOCO + deslocamento);
}

/// Entrada da tabela de blocos (uma tabela por processo, NUM_BLOCOS_LOGICOS entradas).
struct EntradaTabelaBlocos {
    bool presente = false;   ///< bit de presença: o bloco está em alguma moldura?
    uint16_t moldura = 0;    ///< válido se presente
    bool modificado = false; ///< escrito desde a carga? (se sim, volta à área de troca ao sair)
    Ciclo carregado_em = 0;  ///< ciclo em que entrou na moldura (FIFO)
    Ciclo ultimo_acesso = 0; ///< ciclo do último acesso (LRU)
};

/// Entrada da tabela de molduras (única, compartilhada pelos núcleos).
struct Moldura {
    bool ocupada = false;
    int pid = -1;            ///< dono do bloco nesta moldura
    uint16_t bloco = 0;
};

/// Resultado de um acesso; o núcleo usa falta_pagina para cobrar custo_acesso_disco.
struct ResultadoAcesso {
    uint16_t valor = 0;           ///< palavra lida (em ler) ou escrita (em escrever)
    uint16_t endereco_fisico = 0;
    bool falta_pagina = false;    ///< o bloco teve de ser trazido da área de troca
};

/**
 * Interface da memória principal unificada, compartilhada por todos os núcleos.
 *
 * Implementações DEVEM ser thread-safe: núcleos diferentes chamam ler/escrever
 * ao mesmo tempo. Na MemoriaPaginada, a tabela de molduras é protegida por lock.
 *
 * O parâmetro `agora` é o ciclo do relógio global no momento do acesso (usado
 * nos timestamps do FIFO/LRU); assim a memória não depende do relógio do núcleo.
 */
class Memoria {
public:
    virtual ~Memoria() = default;

    /**
     * Registra o processo e copia sua imagem lógica (instruções a partir do
     * endereço 0 e variáveis nos endereços do .data) para a área de troca.
     * Nenhum bloco vai para moldura aqui: a paginação é por demanda.
     */
    virtual void carregar_processo(int pid, const std::vector<uint16_t>& imagem) = 0;

    /// Libera as molduras e a tabela de blocos do processo (ao finalizar/abortar).
    virtual void liberar_processo(int pid) = 0;

    /// Traduz o endereço lógico; em falta de página, carrega o bloco (substituindo se preciso).
    virtual ResultadoAcesso traduzir(int pid, uint16_t endereco_logico, Ciclo agora) = 0;

    virtual ResultadoAcesso ler(int pid, uint16_t endereco_logico, Ciclo agora) = 0;
    virtual ResultadoAcesso escrever(int pid, uint16_t endereco_logico, uint16_t valor, Ciclo agora) = 0;

    virtual uint64_t faltas_pagina() const = 0;          ///< total
    virtual uint64_t faltas_pagina(int pid) const = 0;   ///< por processo
};

#endif // MEMORIA_MEMORIA_HPP
