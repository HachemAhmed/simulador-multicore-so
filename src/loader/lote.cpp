#include "lote.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

std::string aparar(const std::string& s) {
    const auto inicio = std::find_if_not(s.begin(), s.end(), [](unsigned char c) { return std::isspace(c); });
    const auto fim = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char c) { return std::isspace(c); }).base();
    return inicio < fim ? std::string(inicio, fim) : std::string();
}

uint16_t ler_hex16(const std::string& texto, const std::string& onde) {
    std::size_t lidos = 0;
    unsigned long v = 0;
    try {
        v = std::stoul(texto, &lidos, 16);
    } catch (const std::exception&) {
        lidos = 0;
    }
    if (lidos != texto.size() || v > 0xFFFF) {
        throw std::runtime_error(onde + ": valor hexadecimal de 16 bits invalido: '" + texto + "'");
    }
    return static_cast<uint16_t>(v);
}

} // namespace

// Manifesto: "caminho prioridade burst_estimado" por linha; '#' inicia comentário.
std::vector<EntradaLote> ler_lote(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    if (!arquivo) throw std::runtime_error("lote: nao foi possivel abrir " + caminho);

    std::vector<EntradaLote> lote;
    std::string linha;
    int numero = 0;
    while (std::getline(arquivo, linha)) {
        ++numero;
        linha = aparar(linha.substr(0, linha.find('#')));
        if (linha.empty()) continue;

        std::istringstream campos(linha);
        EntradaLote e;
        long long prioridade = 0, burst = -1;
        std::string sobra;
        if (!(campos >> e.caminho >> prioridade >> burst) || (campos >> sobra) || burst < 0) {
            throw std::runtime_error(caminho + ":" + std::to_string(numero) +
                                     ": esperado 'programa prioridade burst_estimado'");
        }
        e.prioridade = static_cast<int>(prioridade);
        e.burst_estimado = static_cast<uint32_t>(burst);
        lote.push_back(e);
    }
    if (lote.empty()) throw std::runtime_error("lote: nenhum programa em " + caminho);
    return lote;
}

// Porta de JobParser::carregarArquivo (baseline/loader/parser.cpp), com o mesmo
// formato: instruções em hexadecimal, comentários "//", seção ".data" com
// "endereco valor" (ou só "valor", alocado logo após o que já foi lido).
Programa carregar_programa(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    if (!arquivo) throw std::runtime_error("programa: nao foi possivel abrir " + caminho);

    Programa programa;
    programa.nome = caminho;
    bool secao_dados = false;
    std::string linha;
    int numero = 0;
    while (std::getline(arquivo, linha)) {
        ++numero;
        const std::string onde = caminho + ":" + std::to_string(numero);
        linha = aparar(linha.substr(0, linha.find("//")));
        if (linha.empty()) continue;
        if (linha == ".data" || linha == ".DATA") { secao_dados = true; continue; }
        if (linha == ".text" || linha == ".TEXT") { secao_dados = false; continue; }

        if (!secao_dados) {
            programa.instrucoes.push_back(ler_hex16(linha, onde));
            continue;
        }
        std::istringstream campos(linha);
        std::string a, b;
        campos >> a;
        if (campos >> b) {
            programa.variaveis.emplace_back(ler_hex16(a, onde), ler_hex16(b, onde));
        } else {
            const auto endereco = static_cast<uint16_t>(programa.instrucoes.size() + programa.variaveis.size());
            programa.variaveis.emplace_back(endereco, ler_hex16(a, onde));
        }
    }
    if (programa.instrucoes.empty()) throw std::runtime_error("programa sem instrucoes: " + caminho);
    return programa;
}

// Instruções a partir do endereço lógico 0; variáveis do .data sobrescrevem
// a posição indicada (mesma ordem de carga do RAMLoader do baseline).
std::vector<uint16_t> montar_imagem(const Programa& programa) {
    std::size_t tamanho = programa.instrucoes.size();
    for (const auto& v : programa.variaveis) tamanho = std::max<std::size_t>(tamanho, v.first + 1u);

    std::vector<uint16_t> imagem(tamanho, 0);
    std::copy(programa.instrucoes.begin(), programa.instrucoes.end(), imagem.begin());
    for (const auto& v : programa.variaveis) imagem[v.first] = v.second;
    return imagem;
}
