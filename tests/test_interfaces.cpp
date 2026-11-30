/**
 * Testes das interfaces (#1): garantem que o contrato compila e que os mocks
 * funcionam, para que cada módulo seja desenvolvido em paralelo.
 * Rodar com: make test
 */
#include "comum/config.hpp"
#include "cpu/cpu.hpp"
#include "escalonador/escalonador_mock.hpp"
#include "memoria/memoria.hpp"
#include "memoria/memoria_mock.hpp"
#include "metricas/formato_csv.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

static int falhas = 0;

#define VERIFICA(cond)                                                              \
    do {                                                                            \
        if (!(cond)) {                                                              \
            std::cerr << "FALHOU " << __FILE__ << ":" << __LINE__ << ": " #cond "\n"; \
            ++falhas;                                                               \
        }                                                                           \
    } while (0)

// Barramento de teste: liga a CPU a um processo da MemoriaMock e conta acessos.
class BarramentoTeste : public BarramentoMemoria {
public:
    BarramentoTeste(Memoria& m, int pid) : m_(m), pid_(pid) {}
    uint16_t ler(uint16_t e) override { ++acessos; return m_.ler(pid_, e, 0).valor; }
    void escrever(uint16_t e, uint16_t v) override { ++acessos; m_.escrever(pid_, e, v, 0); }
    int acessos = 0;

private:
    Memoria& m_;
    int pid_;
};

static void testa_decomposicao_endereco() {
    VERIFICA(decompor(0x0000).bloco == 0 && decompor(0x0000).deslocamento == 0);
    VERIFICA(decompor(0x003F).bloco == 0 && decompor(0x003F).deslocamento == 63);
    VERIFICA(decompor(0x0040).bloco == 1 && decompor(0x0040).deslocamento == 0);
    VERIFICA(decompor(0xFFFF).bloco == 1023 && decompor(0xFFFF).deslocamento == 63);
    VERIFICA(endereco_fisico(0, 0) == 0);
    VERIFICA(endereco_fisico(31, 63) == TAM_MEMORIA_FISICA - 1);
}

static void testa_config() {
    Config c = carregar_config("config/padrao.cfg");
    VERIFICA(c.nucleos == 4 && c.escalonador == PoliticaEscalonamento::FCFS && !c.preemptivo);
    VERIFICA(c.custo_acesso_ram == 1 && c.custo_acesso_disco == 50);
    aplicar_parametro(c, "escalonador", "RR");
    aplicar_parametro(c, "preemptivo", "sim");
    aplicar_parametro(c, "quantum", "10");
    VERIFICA(c.escalonador == PoliticaEscalonamento::RR && c.preemptivo && c.quantum == 10);
    VERIFICA(rotulo_padrao(c) == "mc_n4_rr_preemptivo_q10_lru");
    bool lancou = false;
    try { aplicar_parametro(c, "chave_que_nao_existe", "1"); } catch (const std::runtime_error&) { lancou = true; }
    VERIFICA(lancou);
    lancou = false;
    try { aplicar_parametro(c, "quantum", "0"); } catch (const std::runtime_error&) { lancou = true; }
    VERIFICA(lancou);
}

static void testa_escalonador_mock() {
    PCB a, b;
    a.pid = 0;
    b.pid = 1;
    EscalonadorMock nao_preemptivo(false, 5);
    nao_preemptivo.inserir(&a);
    nao_preemptivo.inserir(&b);
    VERIFICA(!nao_preemptivo.preemptar(a, 1000)); // modo não preemptivo nunca preempta
    VERIFICA(nao_preemptivo.proximo_processo() == &a);
    VERIFICA(nao_preemptivo.proximo_processo() == &b);
    VERIFICA(nao_preemptivo.proximo_processo() == nullptr);

    EscalonadorMock preemptivo(true, 5);
    VERIFICA(!preemptivo.preemptar(a, 5)); // fila vazia: não vale trocar
    preemptivo.inserir(&b);
    VERIFICA(!preemptivo.preemptar(a, 4));
    VERIFICA(preemptivo.preemptar(a, 5));
}

// Roda o job3 do baseline (laço com BEQ/JUMP) na CPU portada, com endereços lógicos.
static void testa_cpu_com_memoria_mock() {
    const std::vector<uint16_t> codigo = {0x100A, 0x110B, 0x130C, 0x7308, 0x4331,
                                          0x330C, 0x8003, 0x330C, 0xF000};
    std::vector<uint16_t> imagem(0x0D, 0);
    for (std::size_t i = 0; i < codigo.size(); ++i) imagem[i] = codigo[i];
    imagem[0x0A] = 0;
    imagem[0x0B] = 1;
    imagem[0x0C] = 3;

    MemoriaMock memoria;
    memoria.carregar_processo(7, imagem);
    BarramentoTeste barramento(memoria, 7);
    CPU cpu;
    int instrucoes = 0;
    while (!cpu.isHalted() && instrucoes < 1000) {
        cpu.step(barramento);
        ++instrucoes;
    }
    VERIFICA(cpu.isHalted());
    VERIFICA(instrucoes == 17);          // mesmo valor que o baseline imprime
    VERIFICA(barramento.acessos == 23);  // idem: "Acessos a Memoria (RAM): 23"
    VERIFICA(memoria.ler(7, 0x0C, 0).valor == 0);

    // Troca de contexto: salvar, sujar a CPU, restaurar.
    const CPUContext ctx = cpu.salvarContexto();
    cpu.reset();
    cpu.restaurarContexto(ctx);
    VERIFICA(cpu.getRegisterBank().getPC() == ctx.PC && !cpu.isHalted());
}

static void testa_formato_csv() {
    const std::string dir = "build";
    std::remove("build/resumo.csv");
    LinhaResumo l;
    l.rotulo = "teste";
    l.versao = "baseline";
    formato_csv::acrescentar(dir, l);
    formato_csv::acrescentar(dir, l);
    std::ifstream f("build/resumo.csv");
    std::string cabecalho, linha1, linha2, extra;
    std::getline(f, cabecalho);
    std::getline(f, linha1);
    std::getline(f, linha2);
    VERIFICA(cabecalho == formato_csv::CABECALHO_RESUMO);
    VERIFICA(linha1.rfind("teste,baseline,", 0) == 0 && linha1 == linha2);
    VERIFICA(!std::getline(f, extra)); // cabeçalho escrito uma única vez
}

int main() {
    testa_decomposicao_endereco();
    testa_config();
    testa_escalonador_mock();
    testa_cpu_com_memoria_mock();
    testa_formato_csv();
    if (falhas) {
        std::cerr << falhas << " verificacao(oes) falharam\n";
        return 1;
    }
    std::cout << "test_interfaces: todos os testes passaram\n";
    return 0;
}
