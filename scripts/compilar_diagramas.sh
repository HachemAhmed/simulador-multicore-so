#!/usr/bin/env bash
# Compila os diagramas e fluxogramas TikZ (artigo/figuras/fontes/diag_*.tex)
# para PDF vetorial em artigo/figuras/. Requer pdflatex com TikZ.
set -euo pipefail
cd "$(dirname "$0")/../artigo/figuras/fontes"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for fonte in diag_*.tex; do
  pdflatex -interaction=nonstopmode -halt-on-error -output-directory="$tmp" "$fonte" > "$tmp/log.txt" \
    || { tail -30 "$tmp/log.txt"; echo "falha ao compilar $fonte"; exit 1; }
  cp "$tmp/${fonte%.tex}.pdf" ..
  echo "artigo/figuras/${fonte%.tex}.pdf"
done
