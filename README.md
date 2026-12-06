# Simulador de Arquitetura Multicore

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue) ![Make](https://img.shields.io/badge/build-make-orange)

Trabalho final de **Sistemas Operacionais** (Prof. Michel Pires da Silva, DECOM-DV / CEFET-MG).

O projeto estende o simulador single-core da turma, uma máquina RISC de
16 bits (em [`baseline/`](baseline/ORIGEM.md)), para uma arquitetura
**multicore**. Ele inclui:

- **n núcleos** com CPUs independentes, que compartilham uma fila de prontos
  global e **uma única memória principal**;
- escalonadores **FCFS, SJN, Round Robin e Prioridade**, nos modos **não
  preemptivo** e **preemptivo com quantum**, com troca de contexto completa;
- **memória paginada** (modelo Tanenbaum) com endereço de 16 bits (**10 bits
  de bloco + 6 de deslocamento**), 32 molduras, tabelas protegidas por lock e
  substituição **FIFO** ou **LRU**;
- **métricas em CSV**, no mesmo formato para o multicore e para o baseline:
  espera média, retorno médio, utilização da CPU, eficiência por núcleo e
  throughput;
- execução **determinística**: a mesma entrada produz sempre a mesma saída.

O artigo (modelo IEEE) está em [`artigo/`](artigo/README.md).

## Equipe

| Nome | GitHub |
|---|---|
| Lucas Roseno Medeiros Araújo | [@Lucas-Roseno](https://github.com/Lucas-Roseno) |
| Luiz Fernando dos Santos Queiroz | [@LuizFernandosq](https://github.com/LuizFernandosq) |
| Thallys Lamounier | [@Thallys-Lamounier](https://github.com/Thallys-Lamounier) |
| Ahmed Amer Hachem | [@HachemAhmed](https://github.com/HachemAhmed) |

## Pré-requisitos

| Para | Precisa de |
|---|---|
| compilar e executar | `g++` com C++17 (testado com g++ 15.2) e GNU Make |
| reproduzir experimentos e gráficos | Python 3 (só biblioteca padrão) e `pdflatex` com TikZ/pgfplots |

## Compilação e execução

```bash
git clone https://github.com/HachemAhmed/simulador-multicore-so.git
cd simulador-multicore-so
make             # compila o simulador (./simulador)
make test        # executa os testes automatizados
make baseline    # compila o baseline single-core (baseline/simulador)
./simulador      # executa com config/padrao.cfg
```

Cada execução **acrescenta** uma linha às métricas em `resultados/`
(`resumo.csv`, `processos.csv` e `nucleos.csv`).

### Configuração

A configuração padrão está em [`config/padrao.cfg`](config/padrao.cfg).
Qualquer chave pode ser sobrescrita na linha de comando, no formato
`chave=valor`:

```bash
./simulador escalonador=rr preemptivo=sim quantum=20 nucleos=4
./simulador escalonador=sjn substituicao=fifo molduras=64 lote=lotes/experimento.lote
./simulador --config outro.cfg nucleos=8
```

| Chave | Valores | Padrão |
|---|---|---|
| `nucleos` | número de núcleos (≥ 1) | `4` |
| `escalonador` | `fcfs`, `sjn`, `rr`, `prioridade` | `fcfs` |
| `preemptivo` | `nao` (executa até o fim) ou `sim` (respeita o quantum) | `nao` |
| `quantum` | ciclos (≥ 1); usado só se `preemptivo=sim` | `20` |
| `substituicao` | `fifo`, `lru` | `lru` |
| `molduras` | molduras físicas de 64 palavras (1 a 1024) | `32` |
| `custo_acesso_ram` / `custo_acesso_disco` / `custo_troca_contexto` | ciclos | `1` / `50` / `1` |
| `lote` | manifesto do lote | `lotes/exemplo.lote` |
| `dir_saida` | diretório dos CSVs | `resultados` |
| `rotulo` | identificador da execução nos CSVs | gerado a partir da configuração |

### Lote de programas

O simulador lê o lote do disco **antes** de começar. Nenhum processo entra
durante a execução. O manifesto (`lotes/*.lote`) tem uma linha por programa:

```
# programa                          prioridade  burst (instruções)
programas/job1_soma.txt             2           5
programas/experimento/cpu_a.txt     2           525
```

Os programas usam o formato do baseline: instruções em hexadecimal e uma seção
`.data` com `endereço valor`. Os números de prioridade menores indicam
prioridade maior. O lote dos experimentos (`lotes/experimento.lote`, descrito
em [`lotes/experimento.md`](lotes/experimento.md)) é gerado por `make lote`,
que mede o burst de cada programa executando o baseline.

### Baseline single-core

```bash
baseline/simulador lotes/experimento.lote resultados   # mesmo lote, mesmo formato de CSV
cd baseline && ./simulador && cd ..                    # comportamento original (jobs de teste do baseline)
```

## Reproduzir os experimentos e as figuras do artigo

```bash
make experimentos   # 225 cenários -> resultados/*.csv (cerca de 10 s)
make graficos       # 11 gráficos -> artigo/figuras/fig_*.pdf e tabela_resumo.tex
make diagramas      # fluxogramas TikZ -> artigo/figuras/diag_*.pdf
make artigo         # PDF final do artigo -> artigo/main.pdf
```

Para compilar o artigo localmente, são necessários os pacotes LaTeX do IEEE e o
de algoritmos (no Ubuntu/Debian: `sudo apt install texlive-publishers
texlive-science texlive-lang-portuguese`). Outra opção é enviar a pasta
`artigo/` para o Overleaf.

A simulação é determinística: os CSVs gerados são idênticos aos versionados
no repositório. Os PDFs também são, desde que compilados com a mesma versão do
TeX Live.

## Estrutura

```
src/
  main.cpp              leitura da configuração e orquestração de uma execução
  comum/                configuração (chave = valor) e tipos comuns
  cpu/                  CPU RISC de 16 bits do baseline (UC, ULA, registradores) + barramento lógico
  processo/pcb.hpp      PCB: estado, contexto, prioridade, burst, tempos
  loader/               manifesto do lote e leitura dos programas
  nucleo/               simulador multicore: núcleos, despacho, preempção, troca de contexto
  escalonador/          FCFS, SJN, RR, Prioridade e a fila global entre núcleos
  memoria/              memória paginada, tabelas com lock, FIFO e LRU
  metricas/             cálculo das métricas e formato CSV (compartilhado com o baseline)
baseline/               simulador single-core da turma (referência da comparação)
tests/                  testes automatizados (make test)
config/  lotes/  programas/   configuração, manifestos e programas
scripts/                geração do lote, experimentos, gráficos e diagramas
resultados/             CSVs dos experimentos
artigo/                 artigo IEEE (LaTeX), figuras e fontes das figuras
docs/interfaces.md      contrato entre os módulos e decisões de projeto
```

## Documentação

- [`docs/interfaces.md`](docs/interfaces.md): interfaces, decisões de
  projeto, definição das métricas e formato dos logs.
- [`artigo/`](artigo/README.md): o artigo e como compilá-lo no Overleaf.
- [`CONTRIBUTING.md`](CONTRIBUTING.md): fluxo de trabalho (branches, PRs,
  revisão).
