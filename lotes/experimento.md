# Lote de experimentos

Gerado por `scripts/gerar_lote.py`. Burst medido no baseline single-core.

| Programa | Tipo | Prioridade | Burst (instr.) | Blocos lógicos |
|---|---|---:|---:|---:|
| job1_soma | curto (baseline) | 2 | 5 | 1 |
| job2_vetor | curto (baseline) | 1 | 6 | 1 |
| job3_loop | curto (baseline) | 0 | 17 | 1 |
| cpu_a | CPU-bound | 2 | 525 | 2 |
| cpu_b | CPU-bound | 1 | 885 | 2 |
| cpu_c | CPU-bound | 3 | 2255 | 2 |
| local_a | localidade | 1 | 665 | 2 |
| local_b | localidade | 2 | 1325 | 2 |
| local_c | localidade | 3 | 2205 | 2 |
| espalhado_a | sem localidade | 0 | 1085 | 12 |
| espalhado_b | sem localidade | 1 | 1765 | 14 |
| espalhado_c | sem localidade | 2 | 1505 | 18 |
| espalhado_d | sem localidade | 3 | 2605 | 16 |
| misto_a | misto | 0 | 1305 | 4 |
| misto_b | misto | 2 | 915 | 4 |

Total: 15 programas, 17068 instruções, 83 blocos lógicos (a memória física tem 32 molduras).
