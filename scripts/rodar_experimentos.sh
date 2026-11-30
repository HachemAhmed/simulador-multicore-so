#!/usr/bin/env bash
# Executa a matriz de cenários dos experimentos (issue #22) e grava os CSVs em resultados/.
#
#   baseline (1 núcleo, FCFS em lote, sem paginação)
#   multicore: núcleos {1,2,4,8} x {fcfs,sjn,rr,prioridade} x {fifo,lru}
#              x {não preemptivo, preemptivo com quantum 5, 20 e 100 ciclos}       (32 molduras)
#   sensibilidade à memória: núcleos {1,2,4,8} x molduras {16,64,128,1024}
#              x {fcfs e sjn não preemptivos, rr preemptivo q=20} x {fifo,lru}
#   (1024 molduras = 64K palavras, a RAM do baseline: isola o efeito do paralelismo)
#
# A simulação é determinística: uma execução por cenário basta (repetir dá CSVs idênticos).
# Uso (na raiz do repositório): ./scripts/rodar_experimentos.sh
set -euo pipefail
cd "$(dirname "$0")/.."

LOTE=lotes/experimento.lote
SAIDA=resultados
NUCLEOS="1 2 4 8"
POLITICAS="fcfs sjn rr prioridade"
SUBSTITUICOES="fifo lru"
QUANTA="5 20 100"
MOLDURAS_SENSIBILIDADE="16 64 128 1024"

make -s
make -s baseline

rm -rf "$SAIDA"
mkdir -p "$SAIDA"

baseline/simulador "$LOTE" "$SAIDA" > /dev/null
rm -f output.dat

for n in $NUCLEOS; do
  for e in $POLITICAS; do
    for s in $SUBSTITUICOES; do
      ./simulador lote="$LOTE" dir_saida="$SAIDA" nucleos="$n" escalonador="$e" substituicao="$s" \
                  preemptivo=nao > /dev/null
      for q in $QUANTA; do
        ./simulador lote="$LOTE" dir_saida="$SAIDA" nucleos="$n" escalonador="$e" substituicao="$s" \
                    preemptivo=sim quantum="$q" > /dev/null
      done
    done
  done
done

for n in $NUCLEOS; do
  for m in $MOLDURAS_SENSIBILIDADE; do
    for s in $SUBSTITUICOES; do
      for cenario in "fcfs nao" "sjn nao" "rr sim"; do
        set -- $cenario
        ./simulador lote="$LOTE" dir_saida="$SAIDA" nucleos="$n" escalonador="$1" substituicao="$s" \
                    preemptivo="$2" quantum=20 molduras="$m" > /dev/null
      done
    done
  done
done

echo "execucoes registradas: $(($(wc -l < "$SAIDA/resumo.csv") - 1)) (resultados/resumo.csv)"
