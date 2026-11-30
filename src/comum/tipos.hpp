#ifndef COMUM_TIPOS_HPP
#define COMUM_TIPOS_HPP

#include <cstdint>
#include <stdexcept>
#include <string>

/// Unidade de tempo da simulação: ciclos do relógio global.
using Ciclo = std::uint64_t;

/**
 * Lançada pelos stubs que ainda não foram implementados.
 * A mensagem indica a issue responsável, ex.: NaoImplementado("#4 carregar_lote").
 */
class NaoImplementado : public std::logic_error {
public:
    explicit NaoImplementado(const std::string& onde)
        : std::logic_error("nao implementado: " + onde) {}
};

#endif // COMUM_TIPOS_HPP
