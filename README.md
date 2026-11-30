# simulador-multicore-so

Simulador de arquitetura multicore (Trabalho Final de Sistemas Operacionais,
CEFET-MG). Estende o simulador single-core da turma (em [`baseline/`](baseline/ORIGEM.md))
com n núcleos, memória paginada (FIFO/LRU) e os escalonadores FCFS, SJN, RR e
Prioridade, nos modos preemptivo e não preemptivo.

```bash
make            # compila ./simulador (C++17, g++)
make test       # roda os testes
./simulador escalonador=rr preemptivo=sim quantum=10   # sobrescreve config/padrao.cfg
make baseline   # compila o baseline single-core de referência
```

- Contrato entre os módulos: [docs/interfaces.md](docs/interfaces.md)
- Como contribuir: [CONTRIBUTING.md](CONTRIBUTING.md)

> README completo na issue #30.
