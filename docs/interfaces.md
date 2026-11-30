# Interfaces entre módulos (issue #1)

Contrato entre as partes do simulador. Com os headers e os mocks daqui, cada
pessoa desenvolve o seu módulo sem esperar as outras. **Mudou uma interface?
Avise no PR e atualize este documento.**

## Mapa dos módulos

| Módulo | Arquivos | Issues | Responsável |
|---|---|---|---|
| Configuração | `src/comum/config.*`, `config/padrao.cfg` | #1 (pronto) | — |
| CPU (portada do baseline) | `src/cpu/` | #1 (pronto) | — |
| PCB | `src/processo/pcb.hpp` | #1, #5 | Lucas |
| Lote e programas | `src/loader/lote.*`, `lotes/`, `programas/` | #4, #19 | Lucas, Ahmed |
| Núcleos e simulador | `src/nucleo/simulador.*` | #3, #5 | Lucas |
| Métricas e CSV | `src/metricas/` | #6 | Lucas |
| Escalonadores | `src/escalonador/` | #7–#13 | Luiz |
| Memória paginada | `src/memoria/` | #14–#17 | Thallys |
| Baseline | `baseline/` | #18 | Ahmed |

Stubs ainda não implementados lançam `NaoImplementado("#N ...")`, com o número
da issue responsável. Para encontrá-los: `grep -rn NaoImplementado src`.

## Decisões de projeto

- **Linguagem e build:** C++17 + Make, como o baseline. `make`, `make test`,
  `make baseline`.
- **CPU:** a ISA e a CPU são as do baseline (palavra de 16 bits, R0–R7, PC, IR).
  Única mudança: a `ControlUnit` acessa a memória por um `BarramentoMemoria`
  (`src/cpu/barramento.hpp`) com **endereços lógicos**, sem a base física 0x0200
  e sem contadores globais. Validado no teste: o job3 dá 17 instruções e
  23 acessos, iguais ao baseline.
- **Memória: paginação** (modelo Tanenbaum). O endereço lógico de 16 bits se
  divide em **10 bits de bloco + 6 de deslocamento** (blocos de 64 palavras).
  A memória física tem **32 molduras** (2048 palavras), menor que o espaço
  lógico. Há uma tabela de blocos por processo e uma tabela de molduras
  compartilhada protegida por mutex. A paginação é por demanda, com área de
  troca por processo. A substituição é **global**: a vítima pode ser de
  qualquer processo, e um bloco modificado é gravado de volta na área de
  troca do dono. Os empates no FIFO e no LRU vão para a menor moldura.
  Validação: a sequência clássica de Silberschatz com 3 molduras dá
  FIFO = 15 faltas e LRU = 12; a anomalia de Belady aparece no FIFO
  (9 → 10 faltas ao passar de 3 para 4 molduras) e não aparece no LRU.
  O número de molduras é configurável (`molduras`, padrão 32) para a
  análise de sensibilidade dos experimentos.
  O enunciado fala em "memória segmentada", mas a rubrica descreve
  paginação. O artigo justifica a escolha e cita segmentação como
  trabalho futuro.
- **Modelo de custo** (o mesmo do baseline, para a comparação ser justa):
  - 1 ciclo por acesso à RAM, inclusive a busca da instrução;
  - 50 ciclos por falta de página. No baseline, os 50 ciclos são cobrados na
    carga do job; aqui a carga acontece pelas próprias faltas, então não há
    custo extra de carga;
  - 1 ciclo por troca de contexto.

  Todos os valores são configuráveis.
- **Lote:** todo o lote entra no ciclo 0 (`chegada = 0`).
  `Simulador::carregar_lote` lança exceção se chamado depois de `executar()`.
- **Prioridade:** menor valor = maior prioridade.
- **Burst (SJN):** é declarado no manifesto do lote, em instruções. O valor
  exato sai do baseline ("Instrucoes Executadas").
- **Determinismo:** o relógio é global e, a cada passo, os núcleos avançam em
  ordem fixa de id. Empates se resolvem por menor pid, e o FIFO/LRU desempata
  por menor moldura. Mesma entrada e mesma config produzem CSVs idênticos.
- **Concorrência:** a `Memoria` é thread-safe. Os escalonadores não são: quem
  serializa o acesso a eles é a distribuição entre núcleos (#13).

## Fluxo de uma execução

```
main: Config (arquivo + chave=valor) -> ler_lote -> Simulador(config, escalonador, memória)
  carregar_lote: para cada programa -> PCB (pid = posição) -> memoria.carregar_processo -> escalonador.inserir
  executar: a cada ciclo, para cada núcleo em ordem de id:
    livre?            p = escalonador.proximo_processo(); restaura contexto
    executando        cpu.step(barramento do processo p) -> custos de RAM e faltas
    HALT              p finalizado; memoria.liberar_processo
    preemptar(p, f)?  salva contexto; escalonador.inserir(p); próximo
  resultado() -> calcular_metricas -> gravar_metricas (CSV)
```

## Escalonamento (decidido em #7–#13)

As 4 políticas têm uma base comum, `EscalonadorOrdenado`. A fila de prontos é
ordenada por (chave da política, ordem de entrada na fila), e o desempate pela
ordem de entrada torna tudo determinístico. **No modo preemptivo, ao fim do
quantum, o processo só cede o núcleo se o melhor da fila deve passar à frente
dele:**

| Política | Chave (menor sai antes) | Cede o núcleo se o melhor da fila tem... | Consequência com o lote no ciclo 0 |
|---|---|---|---|
| FCFS | chegada | chegada estritamente anterior | nunca cede: FCFS é não preemptivo por natureza |
| SJN | burst restante | burst restante estritamente menor (SRTF) | SRTF = SJN, porque os despachados já são os menores |
| Prioridade | prioridade (menor = maior) | prioridade maior **ou igual** | rodízio dentro de cada classe |
| RR | — (só a ordem de entrada) | qualquer um na fila | rodízio clássico; sem quantum, RR = FCFS |

- **Sem aging na Prioridade:** o lote é finito e sem chegadas, então a espera
  é limitada.
- **Distribuição (#13):** uma fila global (`FilaProntosCompartilhada`, com
  mutex) é compartilhada por todos os núcleos. Núcleos livres são atendidos
  em ordem de id, e processos podem migrar de núcleo após uma preempção.

## Métricas (definições)

Todos os tempos estão em ciclos.

| Métrica | Fórmula |
|---|---|
| retorno de *i* | `termino_i − chegada_i` (com `chegada = 0`) |
| execução de *i* | ciclos de *i* num núcleo: instruções e acessos + faltas de página |
| espera de *i* | `retorno_i − execucao_i` (fila de prontos + sobrecarga de troca) |
| tempo médio de espera / retorno | média sobre os processos do lote |
| makespan | `max(termino_i)` |
| utilização média da CPU | `Σ ciclos_ocupado_n / (N × makespan)` (só trabalho útil) |
| eficiência do núcleo *n* | `ciclos_ocupado_n / makespan` |
| throughput global | `processos / makespan × 1000` (processos por mil ciclos) |

Invariante de cada núcleo: `ocupado + disco + troca_contexto + ocioso = makespan`.
Os ciclos parados à espera do disco (faltas de página; no baseline, a carga
de cada job) entram no tempo de execução do processo, mas **não** na
utilização. É assim que o thrashing aparece como queda de utilização útil,
como no modelo de Tanenbaum.

## Formato dos logs (CSV), igual para o multicore e o baseline

Fica em `src/metricas/formato_csv.hpp`, que é header-only. O baseline inclui o
mesmo arquivo (`#include "../src/metricas/formato_csv.hpp"`). O simulador
**acrescenta** linhas a três arquivos em `dir_saida/`, e a coluna `rotulo` liga
as linhas de uma mesma execução.

- **resumo.csv:** `rotulo,versao,lote,nucleos,escalonador,modo,quantum,substituicao,processos,makespan,espera_media,retorno_medio,utilizacao_cpu,throughput,trocas_contexto,faltas_pagina,molduras`
  (`molduras = 0` no baseline, que não pagina)
- **processos.csv:** `rotulo,pid,nome,prioridade,burst_estimado,instrucoes,chegada,inicio,termino,execucao,espera,retorno,preempcoes,faltas_pagina,erro`
- **nucleos.csv:** `rotulo,nucleo,ciclos_ocupado,ciclos_disco,ciclos_troca_contexto,ciclos_ocioso,eficiencia,processos_atendidos,trocas_contexto`

Para preencher o baseline (#18), use `versao=baseline`, `nucleos=1`,
`escalonador=fcfs` (o lote sequencial é um FCFS), `modo=nao_preemptivo`,
`quantum=0` e `substituicao=nenhuma`. Os tempos são acumulados ao longo do
lote: o job *i* começa quando o *i−1* termina. Hoje o baseline zera o relógio
a cada job.

## Configuração

Arquivo `chave = valor` (ver `config/padrao.cfg`). Qualquer chave pode ser
sobrescrita na linha de comando:
`./simulador escalonador=rr preemptivo=sim quantum=10`.

| Chave | Valores | Padrão |
|---|---|---|
| `nucleos` | ≥ 1 | 4 |
| `escalonador` | `fcfs`, `sjn`, `rr`, `prioridade` | `fcfs` |
| `preemptivo` | `sim`, `nao` | `nao` |
| `quantum` | ciclos, ≥ 1 | 20 |
| `substituicao` | `fifo`, `lru` | `lru` |
| `molduras` | 1 a 1024 (molduras de 64 palavras) | 32 |
| `custo_acesso_ram` / `custo_acesso_disco` / `custo_troca_contexto` | ciclos | 1 / 50 / 1 |
| `lote` | caminho do manifesto | `lotes/exemplo.lote` |
| `dir_saida` | diretório dos CSVs | `resultados` |
| `rotulo` | texto, sem vírgula | gerado, ex.: `mc_n4_rr_preemptivo_q20_lru` (com `_m<N>` se `molduras` ≠ 32) |

## Formato do lote

Manifesto (`lotes/*.lote`), uma linha por programa:
`caminho prioridade burst_estimado`. O `#` inicia um comentário. Os programas
continuam no formato do baseline (hex + `.data`), sem alteração, para que o
baseline leia os mesmos arquivos.

## Lote de experimentos e baseline (#18, #19, #20)

- `lotes/experimento.lote`: 15 programas gerados por `scripts/gerar_lote.py`
  (`make lote`). São de 4 tipos: curtos (os jobs originais), CPU-bound, com
  localidade e sem localidade. Somam 83 blocos lógicos para 32 molduras, e a
  tabela está em `lotes/experimento.md`. O burst de cada programa é **medido**
  no baseline.
- Baseline: `baseline/simulador lotes/experimento.lote [dir_saida]` lê o mesmo
  manifesto e grava os mesmos CSVs, com `rotulo=baseline` e os tempos
  acumulados ao longo do lote.
- `tests/test_integracao.cpp` roda as 48 combinações (1, 2 e 4 núcleos ×
  4 políticas × 2 modos × FIFO/LRU) e exige, para cada processo, o mesmo
  número de instruções do baseline e os mesmos registradores finais em todas
  as configurações.

## Como desenvolver com mocks

- **Núcleo e métricas (Lucas):** use `EscalonadorMock`
  (`escalonador_mock.hpp`) e `MemoriaMock` (`memoria_mock.hpp`). O barramento
  do núcleo adapta `Memoria` para a CPU; há um exemplo em
  `tests/test_interfaces.cpp`.
- **Escalonadores (Luiz):** implemente `Escalonador` e teste com PCBs criados
  à mão. Não depende de CPU nem de memória. Troque a linha da política em
  `criar_escalonador`.
- **Memória (Thallys):** implemente `MemoriaPaginada` e as políticas de
  `substituicao.hpp`, que são funções puras sobre `CandidatoVitima` e fáceis
  de testar com as sequências do Tanenbaum. Não depende de núcleo nem de
  escalonador.
- **Testes:** cada `tests/*.cpp` vira um executável rodado por `make test`.

## Modelo de execução (decidido no #3)

- **Lockstep num laço único:** a cada ciclo, os núcleos são visitados em ordem
  de id. Isso garante o determinismo que o enunciado exige. Uma thread por
  núcleo tornaria a ordem dos acessos à memória (e, com ela, o FIFO/LRU)
  dependente do escalonamento do sistema hospedeiro. O mutex da memória
  continua lá, e a `Memoria` é testada com threads reais (#15).
- **Instrução:** custa a soma dos seus acessos (busca + LOAD/STORE) mais 50
  ciclos por falta de página. O núcleo fica ocupado durante esse custo. A
  falta de página paralisa o núcleo (não há fila de bloqueados), o que é uma
  simplificação declarada no artigo.
- **Troca de contexto:** cada despacho de processo num núcleo custa
  `custo_troca_contexto` e conta em `trocas_contexto`, inclusive o primeiro
  despacho. Por isso, `trocas = processos + preempções`.
- **Quantum:** ao fim da fatia, o núcleo pergunta `preemptar()`. Se a resposta
  for não (por exemplo, a fila está vazia), o quantum é renovado.
- **Salto de ciclos:** quando nenhum núcleo pode mudar de estado, o relógio
  salta até o próximo núcleo ficar livre. O resultado é idêntico ao de
  avançar ciclo a ciclo.
- **Processo com erro** (opcode inválido, mais de 1.000.000 de instruções):
  é abortado sem derrubar o lote, como no baseline.
