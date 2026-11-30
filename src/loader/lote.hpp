#ifndef LOADER_LOTE_HPP
#define LOADER_LOTE_HPP

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

/**
 * Uma linha do manifesto do lote (ex.: lotes/exemplo.lote):
 *
 *   # programa                 prioridade  burst_estimado
 *   programas/job1_soma.txt    2           5
 *
 * - prioridade: MENOR valor = MAIOR prioridade
 * - burst_estimado: instruções que o programa executa (para o SJN). Dica: o
 *   baseline imprime "Instrucoes Executadas" de cada job, que é o valor exato.
 * - '#' inicia comentário; caminhos relativos à raiz do repositório.
 *
 * Os arquivos de programa continuam no formato do baseline (hex + .data), sem
 * alteração, para que o baseline leia exatamente os mesmos programas.
 */
struct EntradaLote {
    std::string caminho;
    int prioridade = 0;
    uint32_t burst_estimado = 0;
};

/// Programa lido do disco no formato do baseline.
struct Programa {
    std::string nome;
    std::vector<uint16_t> instrucoes;                         ///< a partir do endereço lógico 0
    std::vector<std::pair<uint16_t, uint16_t>> variaveis;     ///< {endereço lógico, valor} do .data
};

/// Lê o manifesto. @throws std::runtime_error em linha mal formada ou lote vazio.
std::vector<EntradaLote> ler_lote(const std::string& caminho);

/// Lê um programa no formato do baseline (porta de JobParser::carregarArquivo).
/// @throws std::runtime_error se o arquivo não abrir ou tiver valor inválido.
Programa carregar_programa(const std::string& caminho);

/// Imagem lógica do processo: instruções a partir de 0, variáveis nos seus endereços.
std::vector<uint16_t> montar_imagem(const Programa& programa);

#endif // LOADER_LOTE_HPP
