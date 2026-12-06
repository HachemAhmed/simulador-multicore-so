# Artigo (template IEEE Conference)

Fonte LaTeX do artigo, baseada no
[template oficial IEEE Conference do Overleaf](https://pt.overleaf.com/latex/templates/ieee-conference-template/grfzhhncsfqn)
exigido pelo enunciado.

## Compilar

`make artigo` (na raiz) gera `artigo/main.pdf`, que é o PDF de entrega. É
preciso ter `texlive-publishers`, `texlive-science` e
`texlive-lang-portuguese` instalados: eles trazem a classe e o estilo IEEEtran,
o pacote `algorithmic` e os padrões de hifenização do português. O mesmo fonte
compila no Overleaf.

## Onde editar

O texto é escrito **no Overleaf** (link na issue #2). Esta pasta guarda o
esqueleto inicial e, na entrega, uma cópia final do fonte (Overleaf → Menu →
Download → Source).

Para montar o projeto no Overleaf:

1. Abra o link do template acima e clique em **Abrir como Modelo**.
2. Envie os arquivos desta pasta (`main.tex`, `refs.bib`, `secoes/`, `figuras/`).
3. Em **Menu → Documento principal**, selecione `main.tex` e apague o `.tex` de exemplo do template.
4. Compartilhe o projeto com os 4 membros e cole o link na issue #2.

## Quem escreve o quê

| Arquivo | Seção | Responsável | Issue |
|---|---|---|---|
| `secoes/introducao.tex` | Introdução (link do repo + compilação) | Ahmed | #27 |
| `secoes/arquitetura.tex` | Arquitetura + fluxograma do núcleo | Lucas | #24 |
| `secoes/escalonamento.tex` | Pseudocódigos + fluxograma do escalonamento | Luiz | #25 |
| `secoes/memoria.tex` | Gerência de memória + fluxograma | Thallys | #26 |
| `secoes/metodologia.tex` | Metodologia | Ahmed | #21 |
| `secoes/resultados.tex` | Resultados e Discussão | Ahmed | #28 |
| `secoes/conclusao.tex` | Conclusão | Ahmed | #29 |

## Figuras geradas

`make experimentos && make graficos` (na raiz) regenera `resultados/*.csv`, os
gráficos `figuras/fig_*.pdf` (com as fontes pgfplots em `figuras/fontes/`) e
`figuras/tabela_resumo.tex`. Nada disso deve ser editado à mão. Para mudar um
gráfico, altere `scripts/gerar_graficos.py`.

| Figura | O que mostra |
|---|---|
| `fig_espera_politicas`, `fig_retorno_politicas` | espera e retorno por política, NP × preemptivo, com o baseline de referência |
| `fig_speedup_nucleos` | speedup sobre o baseline × núcleos (1024 × 32 molduras) |
| `fig_utilizacao_nucleos`, `fig_throughput_nucleos` | utilização útil e throughput × núcleos |
| `fig_eficiencia_nucleos` | eficiência de cada núcleo por política (4 núcleos) |
| `fig_quantum_espera`, `fig_quantum_trocas` | efeito do quantum no RR e na Prioridade |
| `fig_faltas_politicas` | faltas de página FIFO × LRU por política |
| `fig_faltas_molduras`, `fig_makespan_molduras` | sensibilidade ao número de molduras (thrashing) |

Os diagramas e fluxogramas (`figuras/diag_*.pdf`, já usados nas seções) são
TikZ, com as fontes em `figuras/fontes/diag_*.tex` e o estilo comum em
`estilo_diagramas.tex`. Para recompilar, use `make diagramas`.

| Diagrama | Seção |
|---|---|
| `diag_arquitetura` | Arquitetura (visão geral) |
| `diag_nucleo` | Arquitetura (ciclo de execução do núcleo) |
| `diag_escalonamento` | Escalonamento |
| `diag_endereco`, `diag_memoria` | Gerência de memória |

## Convenções

- **Pendências:** use `\pendente{...}`, que aparece em vermelho no PDF. Antes da
  entrega não pode sobrar nenhum (`grep -rn pendente artigo/secoes artigo/main.tex`).
- **Rótulos:** `sec:`, `fig:`, `tab:`, `alg:`, `eq:`. Toda figura, tabela e
  algoritmo precisa ser citado no texto com `\ref{}`.
- **Figuras:** em `figuras/`, PDF vetorial, largura `\columnwidth`. Fluxogramas
  feitos todos na mesma ferramenta e no mesmo estilo (sugestão: draw.io exportado para PDF).
- **Tabelas:** `booktabs` (`\toprule`, `\midrule`, `\bottomrule`). No IEEEtran a
  legenda da tabela vem **antes** do `tabular`, e a da figura vem **depois**.
- **Pseudocódigos:** `algorithm` + `algorithmic`, com as palavras-chave já
  traduzidas no `main.tex`. Há um modelo comentado em `secoes/escalonamento.tex`.
- **Referências:** em `refs.bib`, com Tanenbaum (`tanenbaum2016`) como base.
  Cite com `\cite{chave}`.
- **Estrangeirismos** em itálico no texto corrido (`\emph{baseline}`,
  `\emph{makespan}`, `\emph{quantum}`...), exceto nas palavras-chave.
- **Siglas** expandidas na primeira ocorrência do corpo do texto, mesmo que
  já apareçam no resumo.
- Não altere margens, fontes nem a classe `IEEEtran`: a formatação conta na nota.
