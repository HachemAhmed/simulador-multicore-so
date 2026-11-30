#!/usr/bin/env bash
# Compila os diagramas e fluxogramas TikZ (artigo/figuras/fontes/diag_*.tex)
# para PDF vetorial em artigo/figuras/. Requer pdflatex com TikZ.
set -euo pipefail
# data fixa: PDFs idênticos byte a byte entre execuções (sem diffs espúrios no git)
export SOURCE_DATE_EPOCH=1764460800 FORCE_SOURCE_DATE=1
cd "$(dirname "$0")/../artigo/figuras/fontes"
# Diretório de compilação FIXO (o /ID do PDF depende do caminho de saída).
tmp="$(cd ../../.. && pwd)/build/diagramas"
mkdir -p "$tmp"
for fonte in diag_*.tex; do
  pdflatex -interaction=nonstopmode -halt-on-error -output-directory="$tmp" "$fonte" > "$tmp/log.txt" \
    || { tail -30 "$tmp/log.txt"; echo "falha ao compilar $fonte"; exit 1; }
  cp "$tmp/${fonte%.tex}.pdf" ..
  echo "artigo/figuras/${fonte%.tex}.pdf"
done
