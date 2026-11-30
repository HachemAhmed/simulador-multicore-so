/**
 * Testes da memória paginada (#14–#17): divisão de bits, tabelas, lock e
 * algoritmos de substituição com as sequências de referência clássicas.
 */
#include "escalonador/escalonador.hpp"
#include "loader/lote.hpp"
#include "memoria/fifo.hpp"
#include "memoria/lru.hpp"
#include "memoria/memoria_mock.hpp"
#include "memoria/memoria_paginada.hpp"
#include "nucleo/simulador.hpp"
#include "verifica.hpp"

#include <thread>
#include <vector>

namespace {

/// Imagem em que cada palavra guarda o próprio endereço: fácil conferir o que foi lido.
std::vector<uint16_t> imagem_identidade() {
    std::vector<uint16_t> img(1u << BITS_ENDERECO);
    for (std::size_t i = 0; i < img.size(); ++i) img[i] = static_cast<uint16_t>(i);
    return img;
}

std::unique_ptr<MemoriaPaginada> memoria(PoliticaSubstituicaoTipo tipo, uint32_t molduras) {
    return std::make_unique<MemoriaPaginada>(criar_politica_substituicao(tipo), molduras);
}

/// Faltas ao percorrer uma sequência de referência de BLOCOS (um acesso por ciclo).
uint64_t faltas_na_sequencia(PoliticaSubstituicaoTipo tipo, uint32_t molduras, const std::vector<uint16_t>& blocos) {
    auto m = memoria(tipo, molduras);
    m->carregar_processo(0, {});
    Ciclo agora = 0;
    for (uint16_t b : blocos) m->ler(0, static_cast<uint16_t>(b * TAM_BLOCO), ++agora);
    VERIFICA(m->consistente());
    return m->faltas_pagina();
}

// --- #14 tradução ---------------------------------------------------------------------
void testa_traducao() {
    auto m = memoria(PoliticaSubstituicaoTipo::LRU, NUM_MOLDURAS);
    m->carregar_processo(5, imagem_identidade());

    ResultadoAcesso r = m->traduzir(5, 0x0000, 1);
    VERIFICA(r.falta_pagina && r.endereco_fisico == 0);           // bloco 0 -> moldura 0
    r = m->traduzir(5, 0x003F, 2);
    VERIFICA(!r.falta_pagina && r.endereco_fisico == 63);         // mesmo bloco, deslocamento 63
    r = m->traduzir(5, 0x0040, 3);
    VERIFICA(r.falta_pagina && r.endereco_fisico == 64);          // bloco 1 -> moldura 1, deslocamento 0
    r = m->traduzir(5, 0xFFFF, 4);
    VERIFICA(r.falta_pagina && r.endereco_fisico == 2 * 64 + 63); // bloco 1023 -> moldura 2

    VERIFICA(m->ler(5, 0x0041, 5).valor == 0x0041);
    VERIFICA(m->ler(5, 0xFFFF, 6).valor == 0xFFFF);
    VERIFICA(m->faltas_pagina(5) == 3 && m->faltas_pagina() == 3);
}

// --- #15 tabelas, write-back e liberação -----------------------------------------------
void testa_tabelas() {
    // Uma única moldura: todo acesso a outro bloco obriga substituição.
    auto m = memoria(PoliticaSubstituicaoTipo::FIFO, 1);
    m->carregar_processo(1, imagem_identidade());
    m->escrever(1, 0x0005, 0xBEEF, 1);     // bloco 0 modificado
    VERIFICA(m->ler(1, 0x0045, 2).valor == 0x0045); // bloco 1 expulsa o 0 (write-back)
    VERIFICA(m->ler(1, 0x0005, 3).valor == 0xBEEF); // o valor escrito sobreviveu à substituição
    VERIFICA(m->faltas_pagina(1) == 3 && m->consistente());

    // Substituição global entre processos e liberação das molduras.
    auto g = memoria(PoliticaSubstituicaoTipo::LRU, 2);
    g->carregar_processo(1, imagem_identidade());
    g->carregar_processo(2, imagem_identidade());
    g->ler(1, 0x0000, 1);
    g->ler(2, 0x0000, 2);
    g->ler(1, 0x0040, 3); // expulsa o bloco 0 do processo 1 (LRU)
    VERIFICA(g->molduras_livres() == 0 && g->consistente());
    g->liberar_processo(1);
    VERIFICA(g->molduras_livres() == 1 && g->consistente());
    VERIFICA(g->faltas_pagina(1) == 2); // a contagem sobrevive à liberação

    bool lancou = false;
    try { g->ler(1, 0, 4); } catch (const std::out_of_range&) { lancou = true; }
    VERIFICA(lancou);
}

// --- #15 lock: 4 threads (núcleos) disputando 32 molduras --------------------------------
void testa_concorrencia() {
    auto m = memoria(PoliticaSubstituicaoTipo::LRU, NUM_MOLDURAS);
    for (int pid = 0; pid < 4; ++pid) m->carregar_processo(pid, imagem_identidade());

    std::vector<std::thread> nucleos;
    std::vector<int> erros(4, 0);
    for (int pid = 0; pid < 4; ++pid) {
        nucleos.emplace_back([&, pid] {
            // 16 blocos por processo x 4 = 64 blocos disputando 32 molduras.
            uint32_t semente = 12345u + static_cast<uint32_t>(pid);
            for (int i = 0; i < 20000; ++i) {
                semente = semente * 1103515245u + 12345u;
                const auto end = static_cast<uint16_t>(((semente >> 8) % 16) * TAM_BLOCO + (semente >> 20) % TAM_BLOCO);
                const auto valor = static_cast<uint16_t>(end ^ (pid << 12));
                m->escrever(pid, end, valor, static_cast<Ciclo>(i));
                if (m->ler(pid, end, static_cast<Ciclo>(i)).valor != valor) ++erros[static_cast<std::size_t>(pid)];
            }
        });
    }
    for (auto& t : nucleos) t.join();
    VERIFICA(erros[0] + erros[1] + erros[2] + erros[3] == 0);
    VERIFICA(m->consistente());
    VERIFICA(m->faltas_pagina() > 64); // houve substituição de verdade
    VERIFICA(m->faltas_pagina() == m->faltas_pagina(0) + m->faltas_pagina(1) + m->faltas_pagina(2) + m->faltas_pagina(3));
}

// --- #16 / #17: sequências de referência clássicas ------------------------------------
// Silberschatz, Operating System Concepts: 7,0,1,2,0,3,0,4,2,3,0,3,2,1,2,0,1,7,0,1
// com 3 molduras -> FIFO 15 faltas, LRU 12 faltas.
const std::vector<uint16_t> REFERENCIA = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1};
// Anomalia de Belady: 1,2,3,4,1,2,5,1,2,3,4,5 -> FIFO 9 (3 molduras) e 10 (4 molduras);
// LRU 10 e 8 (algoritmo de pilha: mais molduras nunca pioram).
const std::vector<uint16_t> BELADY = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};

void testa_fifo() {
    VERIFICA(faltas_na_sequencia(PoliticaSubstituicaoTipo::FIFO, 3, REFERENCIA) == 15);
    VERIFICA(faltas_na_sequencia(PoliticaSubstituicaoTipo::FIFO, 3, BELADY) == 9);
    VERIFICA(faltas_na_sequencia(PoliticaSubstituicaoTipo::FIFO, 4, BELADY) == 10); // Belady

    SubstituicaoFIFO fifo;
    VERIFICA(fifo.escolher_vitima({{0, 5, 1}, {1, 2, 9}, {2, 2, 0}}) == 1); // mais antigo; empate -> menor moldura
}

void testa_lru() {
    VERIFICA(faltas_na_sequencia(PoliticaSubstituicaoTipo::LRU, 3, REFERENCIA) == 12);
    VERIFICA(faltas_na_sequencia(PoliticaSubstituicaoTipo::LRU, 3, BELADY) == 10);
    VERIFICA(faltas_na_sequencia(PoliticaSubstituicaoTipo::LRU, 4, BELADY) == 8);

    SubstituicaoLRU lru;
    VERIFICA(lru.escolher_vitima({{0, 0, 7}, {1, 9, 3}, {2, 1, 3}}) == 1); // menos recente; empate -> menor moldura
}

// --- Integração com o simulador: mesmo estado final da memória mock ----------------------
void testa_simulador_com_paginacao() {
    const auto lote = ler_lote("lotes/exemplo.lote");
    Config c;
    c.nucleos = 2;
    c.escalonador = PoliticaEscalonamento::RR;
    c.preemptivo = true;
    c.quantum = 3;
    c.rotulo = "teste";

    Simulador ref(c, criar_escalonador(c), std::make_unique<MemoriaMock>());
    ref.carregar_lote(lote);
    ref.executar();
    // Só 1 moldura para 3 processos em 2 núcleos: substituição a todo instante.
    Simulador pag(c, criar_escalonador(c), memoria(PoliticaSubstituicaoTipo::FIFO, 1));
    pag.carregar_lote(lote);
    pag.executar();

    const auto a = ref.resultado(), b = pag.resultado();
    for (std::size_t i = 0; i < lote.size(); ++i) {
        VERIFICA(b.processos[i].estado == EstadoProcesso::FINALIZADO);
        VERIFICA(a.processos[i].contexto.R == b.processos[i].contexto.R);
    }
    VERIFICA(b.faltas_pagina > 3);
    VERIFICA(b.makespan > a.makespan); // cada falta custa 50 ciclos
    Ciclo disco = 0;
    for (const auto& n : b.nucleos) disco += n.ciclos_disco;
    VERIFICA(disco == b.faltas_pagina * 50); // e esses ciclos são espera de disco, não trabalho útil

    // Com 32 molduras, cada job do exemplo cabe no bloco 0: exatamente 1 falta cada.
    Simulador cheio(c, criar_escalonador(c), memoria(PoliticaSubstituicaoTipo::LRU, NUM_MOLDURAS));
    cheio.carregar_lote(lote);
    cheio.executar();
    const auto r = cheio.resultado();
    VERIFICA(r.faltas_pagina == 3);
    for (const auto& p : r.processos) VERIFICA(p.faltas_pagina == 1);
}

} // namespace

int main() {
    testa_traducao();
    testa_tabelas();
    testa_concorrencia();
    testa_fifo();
    testa_lru();
    testa_simulador_com_paginacao();
    return resultado_dos_testes("test_memoria");
}
