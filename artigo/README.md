# Artigo (template IEEE Conference)

Fonte LaTeX do artigo, baseada no
[template oficial IEEE Conference do Overleaf](https://pt.overleaf.com/latex/templates/ieee-conference-template/grfzhhncsfqn)
exigido pelo enunciado.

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
- Não altere margens, fontes nem a classe `IEEEtran`: a formatação conta na nota.
