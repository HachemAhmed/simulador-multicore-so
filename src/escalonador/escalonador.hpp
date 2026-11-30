#ifndef ESCALONADOR_ESCALONADOR_HPP
#define ESCALONADOR_ESCALONADOR_HPP

#include "../comum/config.hpp"
#include "../processo/pcb.hpp"
#include <cstddef>
#include <memory>
#include <string>

/**
 * Interface comum às 4 políticas (FCFS #7, SJN #8, RR #9, Prioridade #10).
 *
 * Ciclo de uso pelo núcleo:
 *   1. Núcleo livre:      p = proximo_processo();  (nullptr = nada a fazer)
 *   2. A cada instrução:  if (preemptar(*p, ciclos_na_fatia)) {
 *                            salva contexto em p (#5); inserir(p);
 *                            p = proximo_processo(); restaura contexto (#5);
 *                         }
 *   3. HALT:              processo finalizado; volta ao passo 1.
 *
 * Determinismo: empates devem ser resolvidos por pid (menor primeiro), nunca
 * por endereço de ponteiro ou ordem de hash.
 *
 * Concorrência: as implementações NÃO são thread-safe. A distribuição entre
 * núcleos (#13) é quem serializa o acesso (ex.: um mutex na fila global).
 */
class Escalonador {
public:
    virtual ~Escalonador() = default;

    /// Coloca o processo na fila de prontos (lote inicial ou volta de preempção).
    virtual void inserir(PCB* processo) = 0;

    /// Retira e devolve o próximo processo a executar; nullptr se a fila estiver vazia.
    virtual PCB* proximo_processo() = 0;

    /**
     * O processo em execução deve perder o núcleo agora?
     * Padrão: só no modo preemptivo, quando a fatia atingiu o quantum e há
     * alguém esperando (sem ninguém na fila, trocar de contexto é desperdício).
     * Políticas podem especializar (ex.: SJN preemptivo compara o burst restante).
     */
    virtual bool preemptar([[maybe_unused]] const PCB& em_execucao, Ciclo ciclos_na_fatia) const {
        return preemptivo_ && ciclos_na_fatia >= quantum_ && !vazio();
    }

    virtual bool vazio() const = 0;
    virtual std::size_t tamanho() const = 0;
    virtual std::string nome() const = 0; ///< "fcfs" | "sjn" | "rr" | "prioridade"

    bool preemptivo() const { return preemptivo_; }
    Ciclo quantum() const { return quantum_; }

protected:
    Escalonador(bool preemptivo, Ciclo quantum) : preemptivo_(preemptivo), quantum_(quantum) {}

    bool preemptivo_;
    Ciclo quantum_;
};

/// Cria o escalonador da política configurada (modo e quantum vêm da Config).
std::unique_ptr<Escalonador> criar_escalonador(const Config& config);

#endif // ESCALONADOR_ESCALONADOR_HPP
