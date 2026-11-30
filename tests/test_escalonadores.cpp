/**
 * Testes dos escalonadores (#7–#13): ordem de cada política calculada à mão,
 * modos não preemptivo e preemptivo, e distribuição entre núcleos.
 */
#include "escalonador/fcfs.hpp"
#include "escalonador/fila_compartilhada.hpp"
#include "escalonador/prioridade.hpp"
#include "escalonador/rr.hpp"
#include "escalonador/sjn.hpp"
#include "loader/lote.hpp"
#include "memoria/memoria_mock.hpp"
#include "metricas/metricas.hpp"
#include "nucleo/simulador.hpp"
#include "verifica.hpp"

#include <thread>
#include <vector>

namespace {

std::vector<PCB> processos(const std::vector<std::pair<int, uint32_t>>& prioridade_burst) {
    std::vector<PCB> v(prioridade_burst.size());
    for (std::size_t i = 0; i < v.size(); ++i) {
        v[i].pid = static_cast<int>(i);
        v[i].prioridade = prioridade_burst[i].first;
        v[i].burst_estimado = prioridade_burst[i].second;
    }
    return v;
}

std::vector<int> ordem_de_saida(Escalonador& e, std::vector<PCB>& ps) {
    for (auto& p : ps) e.inserir(&p);
    std::vector<int> ordem;
    while (PCB* p = e.proximo_processo()) ordem.push_back(p->pid);
    return ordem;
}

// Processos: (prioridade, burst). pid = posição.
const std::vector<std::pair<int, uint32_t>> CASO = {{2, 30}, {0, 10}, {1, 20}, {0, 5}, {2, 10}};

// --- #7 FCFS -----------------------------------------------------------------------
void testa_fcfs() {
    auto ps = processos(CASO);
    EscalonadorFCFS e(false, 10);
    VERIFICA((ordem_de_saida(e, ps) == std::vector<int>{0, 1, 2, 3, 4}));

    // Preemptivo: nunca cede (ninguém chegou antes).
    EscalonadorFCFS ep(true, 10);
    ep.inserir(&ps[1]);
    VERIFICA(!ep.preemptar(ps[0], 1000));
    VERIFICA(ep.nome() == "fcfs");
}

// --- #8 SJN ------------------------------------------------------------------------
void testa_sjn() {
    auto ps = processos(CASO);
    EscalonadorSJN e(false, 10);
    // bursts 30,10,20,5,10 -> 3(5), 1(10), 4(10, chegou depois do 1), 2(20), 0(30)
    VERIFICA((ordem_de_saida(e, ps) == std::vector<int>{3, 1, 4, 2, 0}));

    // Preemptivo (SRTF): cede só a quem tem burst restante estritamente menor.
    EscalonadorSJN ep(true, 10);
    ps[2].instrucoes_executadas = 15; // restante 5
    ep.inserir(&ps[3]);               // restante 5: empate, não cede
    VERIFICA(!ep.preemptar(ps[2], 10));
    ps[2].instrucoes_executadas = 10; // restante 10 > 5: cede
    VERIFICA(ep.preemptar(ps[2], 10));
    VERIFICA(!ep.preemptar(ps[2], 9)); // fatia ainda não chegou ao quantum
}

// --- #9 Round Robin -----------------------------------------------------------------
void testa_rr() {
    auto ps = processos(CASO);
    EscalonadorRR e(true, 10);
    VERIFICA((ordem_de_saida(e, ps) == std::vector<int>{0, 1, 2, 3, 4}));

    // Rodízio: quem é preemptado volta para o fim da fila.
    for (auto& p : ps) e.inserir(&p);
    PCB* atual = e.proximo_processo();          // 0
    VERIFICA(e.preemptar(*atual, 10));
    e.inserir(atual);
    VERIFICA(e.proximo_processo()->pid == 1);
    VERIFICA((ordem_de_saida(e, ps).size() == 9)); // 2,3,4,0 + os 5 reinseridos

    EscalonadorRR vazio(true, 10);
    VERIFICA(!vazio.preemptar(ps[0], 10)); // ninguém esperando: renova o quantum
}

// --- #10 Prioridade -----------------------------------------------------------------
void testa_prioridade() {
    auto ps = processos(CASO);
    EscalonadorPrioridade e(false, 10);
    // prioridades 2,0,1,0,2 -> 1, 3 (empate pela chegada), 2, 0, 4
    VERIFICA((ordem_de_saida(e, ps) == std::vector<int>{1, 3, 2, 0, 4}));

    EscalonadorPrioridade ep(true, 10);
    ep.inserir(&ps[3]);                 // prioridade 0 esperando
    VERIFICA(ep.preemptar(ps[1], 10));  // atual prioridade 0: mesma classe -> rodízio
    VERIFICA(ep.preemptar(ps[2], 10));  // atual prioridade 1: chegou alguém melhor
    EscalonadorPrioridade ep2(true, 10);
    ep2.inserir(&ps[0]);                // prioridade 2 esperando
    VERIFICA(!ep2.preemptar(ps[1], 10)); // atual prioridade 0 não cede a pior
}

// --- #11 modo não preemptivo ----------------------------------------------------------
void testa_modo_nao_preemptivo() {
    auto ps = processos(CASO);
    EscalonadorFCFS f(false, 1);
    EscalonadorSJN s(false, 1);
    EscalonadorRR r(false, 1);
    EscalonadorPrioridade p(false, 1);
    for (Escalonador* e : std::vector<Escalonador*>{&f, &s, &r, &p}) {
        e->inserir(&ps[3]);
        VERIFICA(!e->preemptar(ps[0], 1000000)); // nunca interrompe
    }
}

// --- Ponta a ponta com o simulador (memória mock, 1 núcleo) ---------------------------
ResultadoSimulacao simular(PoliticaEscalonamento politica, bool preemptivo, Ciclo quantum, int nucleos,
                           const std::vector<EntradaLote>& lote) {
    Config c;
    c.nucleos = nucleos;
    c.escalonador = politica;
    c.preemptivo = preemptivo;
    c.quantum = quantum;
    c.rotulo = "teste";
    Simulador s(c, criar_escalonador(c), std::make_unique<MemoriaMock>());
    s.carregar_lote(lote);
    s.executar();
    return s.resultado();
}

// lotes/exemplo.lote: job1 (prio 2, burst 5, 8 ciclos), job2 (prio 1, 6, 9), job3 (prio 0, 17, 23).
void testa_simulacao_por_politica() {
    const auto lote = ler_lote("lotes/exemplo.lote");

    // Prioridade não preemptiva: job3, job2, job1.
    const auto pr = simular(PoliticaEscalonamento::PRIORIDADE, false, 20, 1, lote);
    VERIFICA(pr.processos[2].tempos.termino == 24); // despacho 0 + 1 troca + 23
    VERIFICA(pr.processos[1].tempos.termino == 34);
    VERIFICA(pr.processos[0].tempos.termino == 43);

    // SJN com o lote invertido: ainda executa o mais curto (job1) primeiro.
    const std::vector<EntradaLote> invertido = {lote[2], lote[1], lote[0]};
    const auto sjn = simular(PoliticaEscalonamento::SJN, false, 20, 1, invertido);
    VERIFICA(sjn.processos[2].tempos.termino == 9);  // job1
    VERIFICA(sjn.processos[1].tempos.termino == 19); // job2
    VERIFICA(sjn.processos[0].tempos.termino == 43); // job3

    // FCFS = RR no modo não preemptivo; FCFS preemptivo = não preemptivo.
    const auto fcfs = calcular_metricas(simular(PoliticaEscalonamento::FCFS, false, 20, 1, lote)).resumo;
    const auto rr_np = calcular_metricas(simular(PoliticaEscalonamento::RR, false, 20, 1, lote)).resumo;
    const auto fcfs_p = calcular_metricas(simular(PoliticaEscalonamento::FCFS, true, 4, 1, lote)).resumo;
    VERIFICA(fcfs.makespan == 43 && rr_np.makespan == 43 && fcfs_p.makespan == 43);
    VERIFICA_PROXIMO(fcfs.espera_media, rr_np.espera_media);
    VERIFICA(fcfs_p.trocas_contexto == 3);
}

// --- #12 modo preemptivo com quantum ----------------------------------------------------
void testa_modo_preemptivo() {
    const auto lote = ler_lote("lotes/exemplo.lote");
    const auto np = simular(PoliticaEscalonamento::RR, false, 4, 1, lote);
    const auto rr = simular(PoliticaEscalonamento::RR, true, 4, 1, lote);

    uint32_t preempcoes = 0;
    for (std::size_t i = 0; i < lote.size(); ++i) {
        VERIFICA(rr.processos[i].estado == EstadoProcesso::FINALIZADO);
        VERIFICA(rr.processos[i].contexto.R == np.processos[i].contexto.R); // mesmo estado final
        preempcoes += rr.processos[i].preempcoes;
    }
    VERIFICA(preempcoes > 0);
    VERIFICA(rr.processos[0].tempos.termino < np.processos[2].tempos.termino); // o curto não espera o longo inteiro
    VERIFICA(rr.makespan == np.makespan + preempcoes); // cada preempção custa 1 troca

    // Prioridade preemptiva: classes diferentes -> nenhuma preempção.
    const auto pr = simular(PoliticaEscalonamento::PRIORIDADE, true, 4, 1, lote);
    for (const auto& p : pr.processos) VERIFICA(p.preempcoes == 0);

    // Prioridade preemptiva com dois processos de mesma prioridade -> rodízio.
    std::vector<EntradaLote> mesma = {lote[2], lote[2]};
    const auto rod = simular(PoliticaEscalonamento::PRIORIDADE, true, 4, 1, mesma);
    VERIFICA(rod.processos[0].preempcoes > 0 && rod.processos[1].preempcoes > 0);
}

// --- #13 distribuição entre núcleos -----------------------------------------------------
void testa_distribuicao() {
    const auto base = ler_lote("lotes/exemplo.lote");
    std::vector<EntradaLote> lote;
    for (int i = 0; i < 3; ++i) lote.insert(lote.end(), base.begin(), base.end()); // 9 processos

    const auto r = simular(PoliticaEscalonamento::FCFS, false, 20, 4, lote);
    for (int pid = 0; pid < 4; ++pid) {
        VERIFICA(r.processos[pid].tempos.inicio == 0);   // os 4 primeiros começam juntos
        VERIFICA(r.processos[pid].ultimo_nucleo == pid); // núcleos livres atendidos em ordem de id
    }
    // Calculado à mão: o núcleo 2 pega um job3 (termina em 24) e, quando fica
    // livre, a fila já esvaziou; os outros três atendem mais de um processo.
    uint32_t atendidos = 0;
    for (const auto& n : r.nucleos) {
        VERIFICA(n.processos_atendidos >= 1);
        atendidos += n.processos_atendidos;
    }
    VERIFICA(atendidos == 9 && r.nucleos[2].processos_atendidos == 1 && r.makespan == 43);
    // Nenhum núcleo fica ocioso enquanto há fila: cada processo da fila começa
    // exatamente quando algum processo termina.
    for (std::size_t pid = 4; pid < r.processos.size(); ++pid) {
        bool comecou_quando_alguem_terminou = false;
        for (const auto& outro : r.processos) {
            comecou_quando_alguem_terminou |= outro.tempos.termino == r.processos[pid].tempos.inicio;
        }
        VERIFICA(comecou_quando_alguem_terminou);
    }
    const auto r2 = simular(PoliticaEscalonamento::FCFS, false, 20, 4, lote);
    for (std::size_t i = 0; i < r.processos.size(); ++i) {
        VERIFICA(r.processos[i].ultimo_nucleo == r2.processos[i].ultimo_nucleo); // determinístico
    }

    // A fila compartilhada aguenta acesso concorrente real.
    FilaProntosCompartilhada fila(std::make_unique<EscalonadorRR>(true, 10));
    std::vector<PCB> ps(4000);
    std::vector<std::thread> threads;
    std::vector<int> retirados(4, 0);
    for (int t = 0; t < 4; ++t) {
        threads.emplace_back([&, t] {
            for (int i = 0; i < 1000; ++i) {
                fila.inserir(&ps[static_cast<std::size_t>(t * 1000 + i)]);
                if (fila.proximo_processo()) ++retirados[static_cast<std::size_t>(t)];
            }
        });
    }
    for (auto& th : threads) th.join();
    VERIFICA(retirados[0] + retirados[1] + retirados[2] + retirados[3] + static_cast<int>(fila.tamanho()) == 4000);
}

} // namespace

int main() {
    testa_fcfs();
    testa_sjn();
    testa_rr();
    testa_prioridade();
    testa_modo_nao_preemptivo();
    testa_simulacao_por_politica();
    testa_modo_preemptivo();
    testa_distribuicao();
    return resultado_dos_testes("test_escalonadores");
}
