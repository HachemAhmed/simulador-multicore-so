/**
 * Simulador multicore — ponto de entrada.
 *
 * Uso: ./simulador [--config arquivo.cfg] [chave=valor ...]
 *   ex.: ./simulador escalonador=rr preemptivo=sim quantum=10 nucleos=2
 *
 * Os "chave=valor" sobrescrevem o arquivo de configuração (padrão:
 * config/padrao.cfg), o que permite aos scripts de experimentos (#22)
 * variar um parâmetro por execução.
 */
#include "comum/config.hpp"
#include "escalonador/escalonador.hpp"
#include "loader/lote.hpp"
#include "memoria/memoria_paginada.hpp"
#include "metricas/metricas.hpp"
#include "nucleo/simulador.hpp"

#include <iostream>
#include <string>

namespace {

Config ler_argumentos(int argc, char* argv[]) {
    std::string caminho = "config/padrao.cfg";
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--config") caminho = argv[i + 1];
    }
    Config config = carregar_config(caminho);
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--config") { ++i; continue; }
        const auto igual = arg.find('=');
        if (igual == std::string::npos) throw std::runtime_error("argumento invalido (use chave=valor): " + arg);
        aplicar_parametro(config, arg.substr(0, igual), arg.substr(igual + 1));
    }
    if (config.rotulo.empty()) config.rotulo = rotulo_padrao(config);
    return config;
}

void imprimir(const Config& c) {
    std::cout << "[config] rotulo=" << c.rotulo << " nucleos=" << c.nucleos
              << " escalonador=" << para_texto(c.escalonador)
              << " preemptivo=" << (c.preemptivo ? "sim" : "nao") << " quantum=" << c.quantum
              << " substituicao=" << para_texto(c.substituicao) << " molduras=" << c.molduras
              << " lote=" << c.lote << '\n';
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const Config config = ler_argumentos(argc, argv);
        imprimir(config);

        const std::vector<EntradaLote> lote = ler_lote(config.lote);
        auto memoria = std::make_unique<MemoriaPaginada>(criar_politica_substituicao(config.substituicao), config.molduras);
        Simulador simulador(config, criar_escalonador(config), std::move(memoria));

        simulador.carregar_lote(lote); // todo o lote entra no ciclo 0; depois disso, nenhum processo novo
        simulador.executar();
        gravar_metricas(calcular_metricas(simulador.resultado()), config.dir_saida);
        std::cout << "[ok] metricas gravadas em " << config.dir_saida << "/\n";
        return 0;
    } catch (const NaoImplementado& e) {
        std::cerr << "[stub] " << e.what() << '\n';
        return 2;
    } catch (const std::exception& e) {
        std::cerr << "[erro] " << e.what() << '\n';
        return 1;
    }
}
