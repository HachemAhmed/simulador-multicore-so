/**
 * Integração dos módulos (#20): núcleo + escalonadores reais + memória paginada
 * real + métricas, sobre o lote de experimentos, em TODAS as combinações.
 *
 * Os bursts de lotes/experimento.lote foram medidos no baseline; exigir que o
 * multicore execute exatamente o mesmo número de instruções e termine com os
 * mesmos registradores em qualquer configuração valida a equivalência
 * semântica entre as duas versões e a correção da troca de contexto e da
 * paginação (um erro de tradução ou de write-back mudaria os resultados).
 */
#include "escalonador/escalonador.hpp"
#include "loader/lote.hpp"
#include "memoria/memoria_paginada.hpp"
#include "metricas/metricas.hpp"
#include "nucleo/simulador.hpp"
#include "verifica.hpp"

#include <array>
#include <sstream>
#include <vector>

namespace {

ResultadoSimulacao simular(const Config& c, const std::vector<EntradaLote>& lote) {
    Simulador s(c, criar_escalonador(c),
                std::make_unique<MemoriaPaginada>(criar_politica_substituicao(c.substituicao)));
    s.carregar_lote(lote);
    s.executar();
    return s.resultado();
}

std::string csv(const ResultadoSimulacao& r) {
    const MetricasExecucao m = calcular_metricas(r);
    std::ostringstream s;
    s << formato_csv::para_csv(m.resumo) << '\n';
    for (const auto& p : m.processos) s << formato_csv::para_csv(p) << '\n';
    for (const auto& n : m.nucleos) s << formato_csv::para_csv(n) << '\n';
    return s.str();
}

} // namespace

int main() {
    const auto lote = ler_lote("lotes/experimento.lote");
    std::vector<std::array<uint16_t, 8>> registradores_referencia;
    int execucoes = 0;
    uint64_t faltas_fifo = 0, faltas_lru = 0;

    for (int nucleos : {1, 2, 4}) {
        for (auto politica : {PoliticaEscalonamento::FCFS, PoliticaEscalonamento::SJN, PoliticaEscalonamento::RR,
                              PoliticaEscalonamento::PRIORIDADE}) {
            for (bool preemptivo : {false, true}) {
                for (auto substituicao : {PoliticaSubstituicaoTipo::FIFO, PoliticaSubstituicaoTipo::LRU}) {
                    Config c;
                    c.nucleos = nucleos;
                    c.escalonador = politica;
                    c.preemptivo = preemptivo;
                    c.quantum = 20;
                    c.substituicao = substituicao;
                    c.lote = "lotes/experimento.lote";
                    c.rotulo = rotulo_padrao(c);

                    const ResultadoSimulacao r = simular(c, lote);
                    ++execucoes;
                    uint64_t faltas_processos = 0;
                    for (std::size_t i = 0; i < r.processos.size(); ++i) {
                        const PCB& p = r.processos[i];
                        VERIFICA(p.estado == EstadoProcesso::FINALIZADO);
                        VERIFICA(p.instrucoes_executadas == p.burst_estimado); // = medido no baseline
                        if (registradores_referencia.size() < r.processos.size()) {
                            registradores_referencia.push_back(p.contexto.R);
                        } else {
                            VERIFICA(p.contexto.R == registradores_referencia[i]);
                        }
                        faltas_processos += p.faltas_pagina;
                    }
                    for (const auto& n : r.nucleos) {
                        VERIFICA(n.ciclos_ocupado + n.ciclos_disco + n.ciclos_troca_contexto + n.ciclos_ocioso == r.makespan);
                    }
                    VERIFICA(faltas_processos == r.faltas_pagina);
                    VERIFICA(r.faltas_pagina >= 83); // pelo menos 1 falta por bloco lógico distinto do lote
                    if (!preemptivo && politica == PoliticaEscalonamento::FCFS) {
                        (substituicao == PoliticaSubstituicaoTipo::FIFO ? faltas_fifo : faltas_lru) += r.faltas_pagina;
                    }
                    if (nucleos == 4 && politica == PoliticaEscalonamento::RR) {
                        VERIFICA(csv(r) == csv(simular(c, lote))); // determinismo
                    }
                }
            }
        }
    }
    VERIFICA(execucoes == 48);
    VERIFICA(faltas_lru < faltas_fifo); // o lote foi desenhado para o LRU se beneficiar da localidade
    std::cout << "integracao: " << execucoes << " configuracoes; faltas FCFS nao preemptivo FIFO=" << faltas_fifo
              << " LRU=" << faltas_lru << '\n';
    return resultado_dos_testes("test_integracao");
}
