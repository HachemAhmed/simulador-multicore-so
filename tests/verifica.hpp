#ifndef TESTES_VERIFICA_HPP
#define TESTES_VERIFICA_HPP

// Mini-framework de testes: VERIFICA não interrompe, para listar todas as falhas.
#include <cmath>
#include <iostream>

inline int& falhas_de_teste() {
    static int falhas = 0;
    return falhas;
}

#define VERIFICA(cond)                                                              \
    do {                                                                            \
        if (!(cond)) {                                                              \
            std::cerr << "FALHOU " << __FILE__ << ":" << __LINE__ << ": " #cond "\n"; \
            ++falhas_de_teste();                                                    \
        }                                                                           \
    } while (0)

#define VERIFICA_PROXIMO(a, b) VERIFICA(std::fabs((a) - (b)) < 1e-9)

/// Encerra o main de um teste com o código de saída adequado.
inline int resultado_dos_testes(const char* nome) {
    if (falhas_de_teste()) {
        std::cerr << nome << ": " << falhas_de_teste() << " verificacao(oes) falharam\n";
        return 1;
    }
    std::cout << nome << ": todos os testes passaram\n";
    return 0;
}

#endif // TESTES_VERIFICA_HPP
