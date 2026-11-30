#include "config.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>

namespace {

std::string aparar(const std::string& s) {
    const auto inicio = std::find_if_not(s.begin(), s.end(), [](unsigned char c) { return std::isspace(c); });
    const auto fim = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char c) { return std::isspace(c); }).base();
    return inicio < fim ? std::string(inicio, fim) : std::string();
}

std::string minusculo(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

Ciclo ler_inteiro(const std::string& chave, const std::string& valor, Ciclo minimo) {
    std::size_t lidos = 0;
    unsigned long long v = 0;
    try {
        v = std::stoull(valor, &lidos);
    } catch (const std::exception&) {
        lidos = 0;
    }
    if (lidos != valor.size() || v < minimo) {
        throw std::runtime_error("config: valor invalido para '" + chave + "': " + valor);
    }
    return static_cast<Ciclo>(v);
}

bool ler_booleano(const std::string& chave, const std::string& valor) {
    const std::string v = minusculo(valor);
    if (v == "sim" || v == "true" || v == "1") return true;
    if (v == "nao" || v == "não" || v == "false" || v == "0") return false;
    throw std::runtime_error("config: valor invalido para '" + chave + "' (use sim/nao): " + valor);
}

} // namespace

void aplicar_parametro(Config& c, const std::string& chave_bruta, const std::string& valor_bruto) {
    const std::string chave = minusculo(aparar(chave_bruta));
    const std::string valor = aparar(valor_bruto);
    const std::string v = minusculo(valor);

    if (chave == "nucleos") {
        c.nucleos = static_cast<int>(ler_inteiro(chave, valor, 1));
    } else if (chave == "escalonador") {
        if (v == "fcfs") c.escalonador = PoliticaEscalonamento::FCFS;
        else if (v == "sjn") c.escalonador = PoliticaEscalonamento::SJN;
        else if (v == "rr") c.escalonador = PoliticaEscalonamento::RR;
        else if (v == "prioridade") c.escalonador = PoliticaEscalonamento::PRIORIDADE;
        else throw std::runtime_error("config: escalonador invalido (fcfs|sjn|rr|prioridade): " + valor);
    } else if (chave == "preemptivo") {
        c.preemptivo = ler_booleano(chave, valor);
    } else if (chave == "quantum") {
        c.quantum = ler_inteiro(chave, valor, 1);
    } else if (chave == "substituicao") {
        if (v == "fifo") c.substituicao = PoliticaSubstituicaoTipo::FIFO;
        else if (v == "lru") c.substituicao = PoliticaSubstituicaoTipo::LRU;
        else throw std::runtime_error("config: substituicao invalida (fifo|lru): " + valor);
    } else if (chave == "molduras") {
        c.molduras = static_cast<uint32_t>(ler_inteiro(chave, valor, 1));
        if (c.molduras > 1024) throw std::runtime_error("config: molduras deve ser <= 1024 (64K palavras)");
    } else if (chave == "custo_acesso_ram") {
        c.custo_acesso_ram = ler_inteiro(chave, valor, 0);
    } else if (chave == "custo_acesso_disco") {
        c.custo_acesso_disco = ler_inteiro(chave, valor, 0);
    } else if (chave == "custo_troca_contexto") {
        c.custo_troca_contexto = ler_inteiro(chave, valor, 0);
    } else if (chave == "lote") {
        c.lote = valor;
    } else if (chave == "dir_saida") {
        c.dir_saida = valor;
    } else if (chave == "rotulo") {
        c.rotulo = valor;
    } else {
        throw std::runtime_error("config: chave desconhecida: " + chave_bruta);
    }
}

Config carregar_config(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    if (!arquivo) {
        throw std::runtime_error("config: nao foi possivel abrir " + caminho);
    }
    Config config;
    std::string linha;
    int numero = 0;
    while (std::getline(arquivo, linha)) {
        ++numero;
        linha = aparar(linha.substr(0, linha.find('#'))); // '#' inicia comentário
        if (linha.empty()) continue;
        const auto igual = linha.find('=');
        if (igual == std::string::npos) {
            throw std::runtime_error(caminho + ":" + std::to_string(numero) + ": esperado 'chave = valor'");
        }
        aplicar_parametro(config, linha.substr(0, igual), linha.substr(igual + 1));
    }
    return config;
}

std::string para_texto(PoliticaEscalonamento p) {
    switch (p) {
        case PoliticaEscalonamento::FCFS: return "fcfs";
        case PoliticaEscalonamento::SJN: return "sjn";
        case PoliticaEscalonamento::RR: return "rr";
        case PoliticaEscalonamento::PRIORIDADE: return "prioridade";
    }
    return "?";
}

std::string para_texto(PoliticaSubstituicaoTipo p) {
    return p == PoliticaSubstituicaoTipo::FIFO ? "fifo" : "lru";
}

std::string rotulo_padrao(const Config& c) {
    std::string r = "mc_n" + std::to_string(c.nucleos) + "_" + para_texto(c.escalonador);
    r += c.preemptivo ? "_preemptivo_q" + std::to_string(c.quantum) : "_naopreemptivo";
    r += "_" + para_texto(c.substituicao);
    if (c.molduras != Config{}.molduras) r += "_m" + std::to_string(c.molduras);
    return r;
}
