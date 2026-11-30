#include "loader/batch_manager.hpp"
#include "loader/exportador_csv.hpp"
#include <exception>
#include <iostream>
#include <vector>
#include <string>

/**
 * Uso:
 *   ./simulador                          lote padrão de teste (tests/job*.txt)
 *   ./simulador job1.txt job2.txt ...    lista de jobs (comportamento original)
 *   ./simulador lote.lote [dir_saida]    manifesto do multicore: além do output.dat,
 *                                        grava as métricas em CSV no mesmo formato
 *                                        do multicore (padrão: resultados/)  [#18]
 */
static bool terminaCom(const std::string& s, const std::string& sufixo) {
    return s.size() >= sufixo.size() && s.compare(s.size() - sufixo.size(), sufixo.size(), sufixo) == 0;
}

int main(int argc, char* argv[]) {
    std::vector<std::string> listaJobs;

    if (argc > 1 && terminaCom(argv[1], ".lote")) {
        try {
            const std::string caminhoLote = argv[1];
            const std::string dirSaida = argc > 2 ? argv[2] : "resultados";
            const std::vector<EntradaLoteBaseline> lote = lerLoteBaseline(caminhoLote);
            for (const auto& e : lote) listaJobs.push_back(e.caminho);
            const std::vector<JobMetrics> metricas = BatchManager::executarLote(listaJobs);
            exportarCsvBaseline(lote, metricas, caminhoLote, dirSaida);
            std::cout << "[baseline] metricas gravadas em " << dirSaida << "/" << std::endl;
            return 0;
        } catch (const std::exception& e) {
            std::cerr << "[baseline] erro: " << e.what() << std::endl;
            return 1;
        }
    }

    if (argc > 1) {
        for (int i = 1; i < argc; ++i) {
            listaJobs.push_back(argv[i]);
        }
    } else {
        // Cargas padrão de teste para validação do Simulador RISC
        listaJobs = {
            "tests/job1_soma.txt",
            "tests/job2_vetor.txt",
            "tests/job3_loop.txt"
        };
    }

    BatchManager::executarLote(listaJobs);
    return 0;
}
