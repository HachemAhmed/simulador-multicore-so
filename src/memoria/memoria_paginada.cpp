#include "memoria_paginada.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

MemoriaPaginada::MemoriaPaginada(std::unique_ptr<PoliticaSubstituicao> politica, uint32_t num_molduras)
    : politica_(std::move(politica)), fisica_(num_molduras * TAM_BLOCO, 0), molduras_(num_molduras) {
    if (!politica_) throw std::invalid_argument("MemoriaPaginada: politica de substituicao ausente");
    if (num_molduras == 0 || num_molduras > NUM_BLOCOS_LOGICOS) {
        throw std::invalid_argument("MemoriaPaginada: numero de molduras invalido");
    }
}

// ---------------------------------------------------------------------------
// Processos
// ---------------------------------------------------------------------------
void MemoriaPaginada::carregar_processo(int pid, const std::vector<uint16_t>& imagem) {
    std::lock_guard<std::mutex> guarda(trava_);
    if (processos_.count(pid)) throw std::logic_error("MemoriaPaginada: pid ja carregado " + std::to_string(pid));
    if (imagem.size() > (1u << BITS_ENDERECO)) throw std::length_error("MemoriaPaginada: imagem maior que 64K palavras");

    EspacoProcesso e;
    e.tabela.assign(NUM_BLOCOS_LOGICOS, EntradaTabelaBlocos{});
    e.area_troca.assign(1u << BITS_ENDERECO, 0);
    std::copy(imagem.begin(), imagem.end(), e.area_troca.begin());
    processos_.emplace(pid, std::move(e));
    faltas_por_pid_[pid] = 0;
}

void MemoriaPaginada::liberar_processo(int pid) {
    std::lock_guard<std::mutex> guarda(trava_);
    espaco(pid); // valida o pid
    for (auto& m : molduras_) {
        if (m.ocupada && m.pid == pid) m = Moldura{};
    }
    processos_.erase(pid);
}

MemoriaPaginada::EspacoProcesso& MemoriaPaginada::espaco(int pid) {
    const auto it = processos_.find(pid);
    if (it == processos_.end()) throw std::out_of_range("MemoriaPaginada: pid desconhecido " + std::to_string(pid));
    return it->second;
}

// ---------------------------------------------------------------------------
// Tradução e acesso (#14)
// ---------------------------------------------------------------------------
ResultadoAcesso MemoriaPaginada::resolver(int pid, uint16_t endereco_logico, Ciclo agora, bool escrita) {
    EspacoProcesso& e = espaco(pid);
    const EnderecoLogico end = decompor(endereco_logico);
    ResultadoAcesso r;
    if (!e.tabela[end.bloco].presente) {
        tratar_falta(e, pid, end.bloco, agora);
        r.falta_pagina = true;
    }
    EntradaTabelaBlocos& entrada = e.tabela[end.bloco];
    entrada.ultimo_acesso = agora; // timestamp para o LRU
    if (escrita) entrada.modificado = true;
    r.endereco_fisico = endereco_fisico(entrada.moldura, end.deslocamento);
    return r;
}

ResultadoAcesso MemoriaPaginada::traduzir(int pid, uint16_t endereco_logico, Ciclo agora) {
    std::lock_guard<std::mutex> guarda(trava_);
    return resolver(pid, endereco_logico, agora, false);
}

ResultadoAcesso MemoriaPaginada::ler(int pid, uint16_t endereco_logico, Ciclo agora) {
    std::lock_guard<std::mutex> guarda(trava_);
    ResultadoAcesso r = resolver(pid, endereco_logico, agora, false);
    r.valor = fisica_[r.endereco_fisico];
    return r;
}

ResultadoAcesso MemoriaPaginada::escrever(int pid, uint16_t endereco_logico, uint16_t valor, Ciclo agora) {
    std::lock_guard<std::mutex> guarda(trava_);
    ResultadoAcesso r = resolver(pid, endereco_logico, agora, true);
    fisica_[r.endereco_fisico] = valor;
    r.valor = valor;
    return r;
}

// ---------------------------------------------------------------------------
// Falta de página e substituição (#15, #16, #17). Chamadas com trava_ adquirida.
// ---------------------------------------------------------------------------
void MemoriaPaginada::tratar_falta(EspacoProcesso& e, int pid, uint16_t bloco, Ciclo agora) {
    const uint16_t m = obter_moldura();
    std::copy_n(e.area_troca.begin() + bloco * TAM_BLOCO, TAM_BLOCO, fisica_.begin() + m * TAM_BLOCO);

    EntradaTabelaBlocos& entrada = e.tabela[bloco];
    entrada.presente = true;
    entrada.moldura = m;
    entrada.modificado = false;
    entrada.carregado_em = agora; // timestamp para o FIFO
    entrada.ultimo_acesso = agora;
    molduras_[m] = Moldura{true, pid, bloco};

    ++faltas_total_;
    ++faltas_por_pid_[pid];
}

uint16_t MemoriaPaginada::obter_moldura() {
    // 1. Moldura livre de menor índice.
    for (std::size_t m = 0; m < molduras_.size(); ++m) {
        if (!molduras_[m].ocupada) return static_cast<uint16_t>(m);
    }

    // 2. Memória cheia: a política escolhe a vítima entre todas as molduras.
    std::vector<CandidatoVitima> candidatos;
    candidatos.reserve(molduras_.size());
    for (std::size_t m = 0; m < molduras_.size(); ++m) {
        const EntradaTabelaBlocos& e = processos_.at(molduras_[m].pid).tabela[molduras_[m].bloco];
        candidatos.push_back({static_cast<uint16_t>(m), e.carregado_em, e.ultimo_acesso});
    }
    const uint16_t vitima = politica_->escolher_vitima(candidatos);

    // 3. Despeja a vítima: grava de volta se modificada e zera a presença na tabela do dono.
    Moldura& mv = molduras_.at(vitima);
    EspacoProcesso& dono = processos_.at(mv.pid);
    EntradaTabelaBlocos& ev = dono.tabela[mv.bloco];
    if (ev.modificado) {
        std::copy_n(fisica_.begin() + vitima * TAM_BLOCO, TAM_BLOCO, dono.area_troca.begin() + mv.bloco * TAM_BLOCO);
    }
    ev.presente = false;
    ev.modificado = false;
    mv = Moldura{};
    return vitima;
}

// ---------------------------------------------------------------------------
// Consultas
// ---------------------------------------------------------------------------
uint64_t MemoriaPaginada::faltas_pagina() const {
    std::lock_guard<std::mutex> guarda(trava_);
    return faltas_total_;
}

uint64_t MemoriaPaginada::faltas_pagina(int pid) const {
    std::lock_guard<std::mutex> guarda(trava_);
    const auto it = faltas_por_pid_.find(pid);
    return it == faltas_por_pid_.end() ? 0 : it->second;
}

uint32_t MemoriaPaginada::molduras_livres() const {
    std::lock_guard<std::mutex> guarda(trava_);
    return static_cast<uint32_t>(std::count_if(molduras_.begin(), molduras_.end(),
                                               [](const Moldura& m) { return !m.ocupada; }));
}

bool MemoriaPaginada::consistente() const {
    std::lock_guard<std::mutex> guarda(trava_);
    // Toda moldura ocupada aponta para um bloco presente que aponta de volta para ela...
    for (std::size_t m = 0; m < molduras_.size(); ++m) {
        if (!molduras_[m].ocupada) continue;
        const auto it = processos_.find(molduras_[m].pid);
        if (it == processos_.end()) return false;
        const EntradaTabelaBlocos& e = it->second.tabela[molduras_[m].bloco];
        if (!e.presente || e.moldura != m) return false;
    }
    // ...e todo bloco presente está numa moldura que o reconhece como dono.
    for (const auto& [pid, espaco] : processos_) {
        for (std::size_t b = 0; b < espaco.tabela.size(); ++b) {
            const EntradaTabelaBlocos& e = espaco.tabela[b];
            if (!e.presente) continue;
            if (e.moldura >= molduras_.size()) return false;
            const Moldura& m = molduras_[e.moldura];
            if (!m.ocupada || m.pid != pid || m.bloco != b) return false;
        }
    }
    return true;
}
