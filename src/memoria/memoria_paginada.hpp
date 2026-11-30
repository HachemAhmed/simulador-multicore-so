#ifndef MEMORIA_PAGINADA_HPP
#define MEMORIA_PAGINADA_HPP

#include "memoria.hpp"
#include "substituicao.hpp"
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

/**
 * Memória principal paginada, compartilhada por todos os núcleos.
 *
 * - Tradução (#14): endereço lógico de 16 bits = bloco (10) + deslocamento (6);
 *   endereço físico = moldura * 64 + deslocamento.
 * - Tabelas (#15): uma tabela de blocos por processo (bit de presença, moldura,
 *   bit de modificação, timestamps) e uma tabela de molduras global.
 *   Um único mutex protege as duas: toda tradução, falta de página e
 *   substituição é uma região crítica.
 * - Paginação por demanda: carregar_processo só copia a imagem para a área de
 *   troca do processo; cada bloco vai para uma moldura na primeira referência.
 * - Substituição global (#16 FIFO, #17 LRU): a vítima pode ser de qualquer
 *   processo. Se estiver modificada, é copiada de volta para a área de troca
 *   do dono antes de a moldura ser reutilizada.
 *
 * Fluxo de um acesso (com trava_ adquirida):
 *   decompor(end) -> tabela[bloco].presente?
 *     sim: atualiza ultimo_acesso -> endereco_fisico(moldura, desloc)
 *     não: FALTA DE PÁGINA -> moldura livre (menor índice)? senão politica_->escolher_vitima()
 *          -> grava a vítima de volta se modificada -> zera presença na tabela do dono
 *          -> copia o bloco da área de troca -> atualiza tabela e moldura -> conta a falta
 */
class MemoriaPaginada : public Memoria {
public:
    explicit MemoriaPaginada(std::unique_ptr<PoliticaSubstituicao> politica, uint32_t num_molduras = NUM_MOLDURAS);

    void carregar_processo(int pid, const std::vector<uint16_t>& imagem) override;
    void liberar_processo(int pid) override;
    ResultadoAcesso traduzir(int pid, uint16_t endereco_logico, Ciclo agora) override;
    ResultadoAcesso ler(int pid, uint16_t endereco_logico, Ciclo agora) override;
    ResultadoAcesso escrever(int pid, uint16_t endereco_logico, uint16_t valor, Ciclo agora) override;
    uint64_t faltas_pagina() const override;
    uint64_t faltas_pagina(int pid) const override; ///< continua válido depois de liberar_processo

    uint32_t num_molduras() const { return static_cast<uint32_t>(molduras_.size()); }
    uint32_t molduras_livres() const;

    /// Confere a coerência entre tabela de molduras e tabelas de blocos (usado nos testes).
    bool consistente() const;

private:
    /// Tudo que a memória guarda de um processo.
    struct EspacoProcesso {
        std::vector<EntradaTabelaBlocos> tabela;  ///< NUM_BLOCOS_LOGICOS entradas
        std::vector<uint16_t> area_troca;         ///< imagem lógica completa (o "disco")
    };

    ResultadoAcesso resolver(int pid, uint16_t endereco_logico, Ciclo agora, bool escrita);
    void tratar_falta(EspacoProcesso& espaco, int pid, uint16_t bloco, Ciclo agora);
    uint16_t obter_moldura();
    EspacoProcesso& espaco(int pid);

    mutable std::mutex trava_;                     ///< protege TUDO abaixo
    std::unique_ptr<PoliticaSubstituicao> politica_;
    std::vector<uint16_t> fisica_;                 ///< num_molduras * TAM_BLOCO palavras
    std::vector<Moldura> molduras_;                ///< tabela de molduras
    std::unordered_map<int, EspacoProcesso> processos_;
    std::unordered_map<int, uint64_t> faltas_por_pid_;
    uint64_t faltas_total_ = 0;
};

#endif // MEMORIA_PAGINADA_HPP
