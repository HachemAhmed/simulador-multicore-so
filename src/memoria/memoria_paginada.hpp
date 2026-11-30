#ifndef MEMORIA_PAGINADA_HPP
#define MEMORIA_PAGINADA_HPP

#include "memoria.hpp"
#include "substituicao.hpp"
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

/**
 * Memória paginada real (Thallys: #14 tradução, #15 tabelas + lock,
 * #16/#17 substituição). Os membros abaixo são uma sugestão de partida.
 *
 * Fluxo de um acesso (com trava_ adquirida):
 *   decompor(end) -> tabela[bloco].presente?
 *     sim: atualiza ultimo_acesso -> endereco_fisico(moldura, desloc)
 *     não: FALTA DE PÁGINA -> moldura livre? senão politica_->escolher_vitima()
 *          -> se a vítima estiver modificada, copia de volta para a área de troca do dono
 *          -> zera presente na tabela do dono -> copia o bloco da área de troca
 *          -> atualiza tabela e moldura -> conta a falta
 */
class MemoriaPaginada : public Memoria {
public:
    explicit MemoriaPaginada(std::unique_ptr<PoliticaSubstituicao> politica);

    void carregar_processo(int pid, const std::vector<uint16_t>& imagem) override;
    void liberar_processo(int pid) override;
    ResultadoAcesso traduzir(int pid, uint16_t endereco_logico, Ciclo agora) override;
    ResultadoAcesso ler(int pid, uint16_t endereco_logico, Ciclo agora) override;
    ResultadoAcesso escrever(int pid, uint16_t endereco_logico, uint16_t valor, Ciclo agora) override;
    uint64_t faltas_pagina() const override;
    uint64_t faltas_pagina(int pid) const override;

private:
    /// Tudo que a memória guarda de um processo.
    struct EspacoProcesso {
        std::vector<EntradaTabelaBlocos> tabela;  ///< NUM_BLOCOS_LOGICOS entradas
        std::vector<uint16_t> area_troca;         ///< imagem lógica completa ("disco")
        uint64_t faltas = 0;
    };

    mutable std::mutex trava_;                    ///< protege TUDO abaixo
    std::unique_ptr<PoliticaSubstituicao> politica_;
    std::vector<uint16_t> fisica_;                ///< TAM_MEMORIA_FISICA palavras
    std::vector<Moldura> molduras_;               ///< NUM_MOLDURAS entradas
    std::unordered_map<int, EspacoProcesso> processos_;
    uint64_t faltas_total_ = 0;
};

#endif // MEMORIA_PAGINADA_HPP
