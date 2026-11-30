/**
 * Testes do bloco núcleo: carga do lote (#4), simulador multicore (#3),
 * troca de contexto (#5) e métricas (#6). Usa os mocks de escalonador e
 * memória, para isolar o núcleo das políticas.
 */
#include "escalonador/escalonador_mock.hpp"
#include "loader/lote.hpp"
#include "memoria/memoria_mock.hpp"
#include "metricas/metricas.hpp"
#include "nucleo/simulador.hpp"
#include "verifica.hpp"

#include <filesystem>

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

Config config_base(int nucleos, bool preemptivo = false, Ciclo quantum = 20) {
    Config c;
    c.nucleos = nucleos;
    c.preemptivo = preemptivo;
    c.quantum = quantum;
    c.lote = "lotes/exemplo.lote";
    c.rotulo = "teste";
    return c; // custos padrão: RAM 1, disco 50, troca de contexto 1
}

ResultadoSimulacao simular(const Config& c, const std::vector<EntradaLote>& lote) {
    Simulador s(c, std::make_unique<EscalonadorMock>(c.preemptivo, c.quantum), std::make_unique<MemoriaMock>());
    s.carregar_lote(lote);
    s.executar();
    return s.resultado();
}

std::string csv(const MetricasExecucao& m) {
    std::ostringstream s;
    s << formato_csv::para_csv(m.resumo) << '\n';
    for (const auto& p : m.processos) s << formato_csv::para_csv(p) << '\n';
    for (const auto& n : m.nucleos) s << formato_csv::para_csv(n) << '\n';
    return s.str();
}

void verifica_invariante_nucleos(const ResultadoSimulacao& r) {
    for (const auto& n : r.nucleos) {
        VERIFICA(n.ciclos_ocupado + n.ciclos_disco + n.ciclos_troca_contexto + n.ciclos_ocioso == r.makespan);
    }
}

// --- #4: lote e programas -------------------------------------------------------
void testa_loader() {
    const auto lote = ler_lote("lotes/exemplo.lote");
    VERIFICA(lote.size() == 3);
    VERIFICA(lote[0].caminho == "programas/job1_soma.txt" && lote[0].prioridade == 2 && lote[0].burst_estimado == 5);
    VERIFICA(lote[2].burst_estimado == 17);

    const Programa job1 = carregar_programa("programas/job1_soma.txt");
    VERIFICA(job1.instrucoes.size() == 5 && job1.variaveis.size() == 3);
    const auto imagem = montar_imagem(job1);
    VERIFICA(imagem.size() == 0x0D);
    VERIFICA(imagem[0] == 0x100A && imagem[4] == 0xF000);
    VERIFICA(imagem[0x0A] == 5 && imagem[0x0B] == 7 && imagem[0x0C] == 0);

    { std::ofstream("build/ruim.lote") << "programas/job1_soma.txt 1\n"; }
    bool lancou = false;
    try { ler_lote("build/ruim.lote"); } catch (const std::runtime_error&) { lancou = true; }
    VERIFICA(lancou);

    { std::ofstream("build/ruim.txt") << "100A\nXYZ\n"; }
    lancou = false;
    try { carregar_programa("build/ruim.txt"); } catch (const std::runtime_error&) { lancou = true; }
    VERIFICA(lancou);
}

// --- #4: nenhum processo entra depois do início ---------------------------------
void testa_proibicao_de_novos_processos() {
    const auto lote = ler_lote("lotes/exemplo.lote");
    const Config c = config_base(1);
    Simulador s(c, std::make_unique<EscalonadorMock>(), std::make_unique<MemoriaMock>());
    s.carregar_lote(lote);
    bool lancou = false;
    try { s.carregar_lote(lote); } catch (const std::logic_error&) { lancou = true; }
    VERIFICA(lancou);
    s.executar();
    lancou = false;
    try { s.carregar_lote(lote); } catch (const std::logic_error&) { lancou = true; }
    VERIFICA(lancou);
}

// --- #3 + #6: 1 núcleo, valores calculados à mão --------------------------------
// job1 = 8 ciclos (5 buscas + 3 acessos), job2 = 9, job3 = 23; troca = 1.
//   p0: despacho 0, executa 1..9      -> retorno 9,  execução 8,  espera 1
//   p1: despacho 9, executa 10..19    -> retorno 19, execução 9,  espera 10
//   p2: despacho 19, executa 20..43   -> retorno 43, execução 23, espera 20
void testa_um_nucleo_calculado_a_mao() {
    const ResultadoSimulacao r = simular(config_base(1), ler_lote("lotes/exemplo.lote"));
    VERIFICA(r.makespan == 43);
    VERIFICA(r.processos[0].tempos.termino == 9 && r.processos[0].tempos.execucao == 8);
    VERIFICA(r.processos[1].tempos.termino == 19 && r.processos[1].espera() == 10);
    VERIFICA(r.processos[2].tempos.termino == 43 && r.processos[2].espera() == 20);
    VERIFICA(r.processos[2].instrucoes_executadas == 17);
    VERIFICA(r.nucleos[0].ciclos_ocupado == 40 && r.nucleos[0].ciclos_troca_contexto == 3);
    VERIFICA(r.nucleos[0].ciclos_ocioso == 0 && r.nucleos[0].trocas_contexto == 3);
    verifica_invariante_nucleos(r);

    const MetricasExecucao m = calcular_metricas(r);
    VERIFICA_PROXIMO(m.resumo.espera_media, 31.0 / 3.0);
    VERIFICA_PROXIMO(m.resumo.retorno_medio, 71.0 / 3.0);
    VERIFICA_PROXIMO(m.resumo.utilizacao_cpu, 40.0 / 43.0);
    VERIFICA_PROXIMO(m.resumo.throughput, 3000.0 / 43.0);
    VERIFICA_PROXIMO(m.nucleos[0].eficiencia, 40.0 / 43.0);
    VERIFICA(m.resumo.versao == "multicore" && m.resumo.modo == "nao_preemptivo" && m.resumo.quantum == 0);
    VERIFICA(m.processos[1].espera == 10 && m.processos[1].retorno == 19 && !m.processos[1].erro);
}

// --- #3: 2 núcleos ---------------------------------------------------------------
//   núcleo 0: p0 (0..9), depois p2 (despacho 9, executa 10..33)
//   núcleo 1: p1 (0..10), depois ocioso até 33
void testa_dois_nucleos() {
    const ResultadoSimulacao r = simular(config_base(2), ler_lote("lotes/exemplo.lote"));
    VERIFICA(r.makespan == 33);
    VERIFICA(r.processos[2].ultimo_nucleo == 0 && r.processos[2].tempos.inicio == 9);
    VERIFICA(r.nucleos[0].ciclos_ocupado == 31 && r.nucleos[0].processos_atendidos == 2);
    VERIFICA(r.nucleos[1].ciclos_ocupado == 9 && r.nucleos[1].ciclos_ocioso == 23);
    verifica_invariante_nucleos(r);
    VERIFICA_PROXIMO(calcular_metricas(r).resumo.utilizacao_cpu, 40.0 / 66.0);
}

// --- #5: preempção e troca de contexto ------------------------------------------
// O estado final (registradores) tem de ser o mesmo com e sem preempção, mesmo
// quando o processo migra de núcleo.
void testa_troca_de_contexto() {
    const auto lote = ler_lote("lotes/exemplo.lote");
    const ResultadoSimulacao sem = simular(config_base(1), lote);
    const ResultadoSimulacao com = simular(config_base(2, true, 3), lote);

    uint32_t preempcoes = 0;
    for (std::size_t i = 0; i < lote.size(); ++i) {
        VERIFICA(com.processos[i].estado == EstadoProcesso::FINALIZADO);
        VERIFICA(com.processos[i].contexto.R == sem.processos[i].contexto.R);
        VERIFICA(com.processos[i].instrucoes_executadas == sem.processos[i].instrucoes_executadas);
        preempcoes += com.processos[i].preempcoes;
    }
    VERIFICA(preempcoes > 0);
    VERIFICA(sem.processos[0].contexto.R[2] == 12); // job1: C = A + B = 12
    VERIFICA(sem.processos[2].contexto.R[3] == 0);  // job3: contador chega a 0
    verifica_invariante_nucleos(com);

    uint64_t trocas = 0;
    for (const auto& n : com.nucleos) trocas += n.trocas_contexto;
    VERIFICA(trocas == lote.size() + preempcoes); // cada preempção gera um novo despacho
    VERIFICA(calcular_metricas(com).resumo.modo == "preemptivo");
}

// --- #3: determinismo -----------------------------------------------------------
void testa_determinismo() {
    const auto lote = ler_lote("lotes/exemplo.lote");
    const Config c = config_base(4, true, 5);
    VERIFICA(csv(calcular_metricas(simular(c, lote))) == csv(calcular_metricas(simular(c, lote))));
}

// --- #3: processo com opcode inválido é abortado sem derrubar o lote -------------
void testa_processo_abortado() {
    { std::ofstream("build/invalido.txt") << "100A\n0000\nF000\n"; } // 0x0 não é opcode válido
    std::vector<EntradaLote> lote = ler_lote("lotes/exemplo.lote");
    lote.push_back({"build/invalido.txt", 0, 3});
    const ResultadoSimulacao r = simular(config_base(2), lote);
    VERIFICA(r.processos[3].estado == EstadoProcesso::ABORTADO);
    VERIFICA(r.processos[0].estado == EstadoProcesso::FINALIZADO);
    const MetricasExecucao m = calcular_metricas(r);
    VERIFICA(m.processos[3].erro);
    VERIFICA_PROXIMO(m.resumo.throughput, 3000.0 / static_cast<double>(r.makespan)); // só os concluídos
}

} // namespace

int main() {
    std::filesystem::create_directories("build"); // arquivos temporários dos testes
    testa_loader();
    testa_proibicao_de_novos_processos();
    testa_um_nucleo_calculado_a_mao();
    testa_dois_nucleos();
    testa_troca_de_contexto();
    testa_determinismo();
    testa_processo_abortado();
    return resultado_dos_testes("test_nucleo");
}
