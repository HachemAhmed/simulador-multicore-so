#!/usr/bin/env python3
"""
Gera os gráficos comparativos (issue #23) a partir de resultados/*.csv.

Para cada figura escreve uma fonte pgfplots em artigo/figuras/fontes/<nome>.tex
(dados embutidos, versionada) e, se houver pdflatex, compila o PDF vetorial em
artigo/figuras/<nome>.pdf, pronto para \\includegraphics no artigo IEEE.
Também gera artigo/figuras/tabela_resumo.tex (os números dos gráficos em tabela).

Só usa a biblioteca padrão. Uso (na raiz, depois de scripts/rodar_experimentos.sh):
    python3 scripts/gerar_graficos.py

Convenções visuais (impressão IEEE, possivelmente em tons de cinza):
  - cores categóricas validadas (azul, laranja, verde-água, amarelo), sempre na mesma
    ordem, e SEMPRE com uma segunda codificação (marcador, tracejado ou hachura);
  - baseline como linha de referência cinza tracejada, não como série colorida;
  - um único eixo y por gráfico; grade discreta; vírgula decimal (pt-BR).
"""
import csv
import os
import pathlib
import shutil
import subprocess

RAIZ = pathlib.Path(__file__).resolve().parent.parent
RESULTADOS = RAIZ / "resultados"
FIGURAS = RAIZ / "artigo" / "figuras"
FONTES = FIGURAS / "fontes"

# Cenário de referência dos gráficos por política.
N_REF, MOLDURAS_REF, SUBST_REF, Q_REF = 4, 32, "lru", 20
NUCLEOS = [1, 2, 4, 8]
QUANTA = [5, 20, 100]
MOLDURAS = [16, 32, 64, 128, 1024]
POLITICAS = [("fcfs", "FCFS"), ("sjn", "SJN"), ("rr", "RR"), ("prioridade", "Prioridade")]

PREAMBULO = r"""\documentclass[border=2pt]{standalone}
\pdftrailerid{}% sem /ID: PDF idêntico em qualquer máquina
\usepackage[T1]{fontenc}
\usepackage{mathptmx}
\usepackage{pgfplots}
\pgfplotsset{compat=1.18}
\usetikzlibrary{patterns}
\definecolor{s1}{HTML}{257DE0}
\definecolor{s2}{HTML}{F47230}
\definecolor{s3}{HTML}{00B894}
\definecolor{s4}{HTML}{F2A600}
\definecolor{ref}{HTML}{666666}
\pgfplotsset{
  every axis/.style={
    width=8.6cm, height=5.2cm, scale only axis=false,
    axis lines*=left, ymajorgrids, grid style={black!12},
    tick style={black!50}, axis line style={black!60},
    tick label style={font=\footnotesize}, label style={font=\footnotesize},
    scaled ticks=false,
    legend style={font=\footnotesize, draw=none, fill=none, at={(0.5,1.02)}, anchor=south,
                  legend columns=-1, /tikz/every even column/.append style={column sep=6pt}},
    legend cell align=left,
    /pgf/number format/.cd, use comma, 1000 sep={.},
  },
}
\begin{document}
"""

ESTILOS_LINHA = [
    "color=s1, mark=*, line width=1pt, mark size=2.2pt",
    "color=s2, mark=square*, line width=1pt, mark size=2.2pt, densely dashed",
    "color=s3, mark=triangle*, line width=1pt, mark size=2.8pt, dashdotted",
    "color=s4, mark=diamond*, line width=1pt, mark size=2.8pt, densely dotted",
]
ESTILOS_BARRA = [
    "fill=s1, draw=black!70",
    "fill=s2, draw=black!70, postaction={pattern=north east lines, pattern color=black!45}",
    "fill=s3, draw=black!70, postaction={pattern=north west lines, pattern color=black!45}",
    "fill=s4, draw=black!70, postaction={pattern=crosshatch, pattern color=black!35}",
]


# --- Dados -----------------------------------------------------------------------------
def ler(nome):
    with open(RESULTADOS / nome, newline="") as f:
        return list(csv.DictReader(f))


RESUMO = ler("resumo.csv")
NUCLEOS_CSV = ler("nucleos.csv")
BASELINE = next(r for r in RESUMO if r["versao"] == "baseline")


def execucao(nucleos=N_REF, escalonador="fcfs", quantum=None, substituicao=SUBST_REF, molduras=MOLDURAS_REF):
    """quantum=None: não preemptivo."""
    modo = "nao_preemptivo" if quantum is None else "preemptivo"
    for r in RESUMO:
        if (r["versao"] == "multicore" and int(r["nucleos"]) == nucleos and r["escalonador"] == escalonador
                and r["modo"] == modo and int(r["quantum"]) == (quantum or 0)
                and r["substituicao"] == substituicao and int(r["molduras"]) == molduras):
            return r
    raise KeyError((nucleos, escalonador, quantum, substituicao, molduras))


def valor(r, campo):
    return float(r[campo])


# --- Emissão de figuras -------------------------------------------------------------------
def coords(pares):
    return " ".join(f"({x},{y:.4f})" for x, y in pares)


def linha_referencia(y, rotulo, x):
    """Linha horizontal tracejada (baseline) de ponta a ponta do eixo, com entrada na legenda.
    `x` é qualquer coordenada válida do eixo (só serve para localizar a altura y)."""
    return (f"\\addlegendimage{{line legend, ref, dashed, line width=1pt}}\\addlegendentry{{{rotulo}}}\n"
            f"\\draw[ref, dashed, line width=1pt] ({{rel axis cs:0,0}}|-{{axis cs:{x},{y:.4f}}}) -- "
            f"({{rel axis cs:1,0}}|-{{axis cs:{x},{y:.4f}}});\n")


def figura(nome, opcoes_eixo, corpo):
    FONTES.mkdir(parents=True, exist_ok=True)
    tex = PREAMBULO + f"\\begin{{tikzpicture}}\n\\begin{{axis}}[{opcoes_eixo}]\n{corpo}\\end{{axis}}\n\\end{{tikzpicture}}\n\\end{{document}}\n"
    (FONTES / f"{nome}.tex").write_text(tex)
    return nome


def barras_por_politica(nome, campo, rotulo_y, series, baseline=None, rotulos_x=None):
    """series: [(legenda, função(politica) -> registro)]"""
    corpo = ""
    maximo = 0.0
    for i, (legenda, f) in enumerate(series):
        pares = [(rot, valor(f(p), campo)) for p, rot in POLITICAS]
        maximo = max([maximo] + [y for _, y in pares])
        corpo += f"\\addplot[{ESTILOS_BARRA[i]}] coordinates {{{coords(pares)}}};\n\\addlegendentry{{{legenda}}}\n"
    if baseline is not None:
        corpo += linha_referencia(baseline, "baseline (1 núcleo)", POLITICAS[0][1])
        maximo = max(maximo, baseline)
    # ymax explícito: a linha de referência não entra no cálculo automático dos limites.
    eixo = (f"ybar, bar width=9pt, symbolic x coords={{{','.join(r for _, r in POLITICAS)}}}, xtick=data, "
            f"enlarge x limits=0.18, ymin=0, ymax={maximo * 1.1:.1f}, ylabel={{{rotulo_y}}}")
    if rotulos_x:
        eixo += ", xticklabels={" + ",".join("{" + r + "}" for r in rotulos_x) + "}"
    return figura(nome, eixo, corpo)


def linhas(nome, eixo, series, referencias=()):
    """series: [(legenda, [(x, y)])]; referencias: [(y, legenda)]"""
    corpo = ""
    for i, (legenda, pares) in enumerate(series):
        corpo += f"\\addplot[{ESTILOS_LINHA[i]}] coordinates {{{coords(pares)}}};\n\\addlegendentry{{{legenda}}}\n"
    for y, legenda in referencias:
        x0 = series[0][1][0][0]
        corpo += linha_referencia(y, legenda, x0)
        corpo += f"\\addplot[draw=none, forget plot] coordinates {{({x0},{y:.4f})}};\n"  # inclui y nos limites
    return figura(nome, eixo, corpo)


def gerar():
    nomes = []
    base_ms = valor(BASELINE, "makespan")
    eixo_nucleos = "xmode=log, log basis x=2, xtick={1,2,4,8}, xticklabels={1,2,4,8}, xlabel={núcleos}"
    eixo_molduras = ("xmode=log, log basis x=2, xtick={16,32,64,128,1024}, xticklabels={16,32,64,128,1024}, "
                     "xlabel={molduras físicas (64 palavras cada)}")

    # 1-2. Espera e retorno por política: não preemptivo x preemptivo, com o baseline de referência.
    for campo, nome, rotulo in [("espera_media", "fig_espera_politicas", "tempo médio de espera (ciclos)"),
                                ("retorno_medio", "fig_retorno_politicas", "tempo médio de retorno (ciclos)")]:
        nomes.append(barras_por_politica(nome, campo, rotulo, [
            ("não preemptivo", lambda p: execucao(escalonador=p)),
            (f"preemptivo (q={Q_REF})", lambda p: execucao(escalonador=p, quantum=Q_REF)),
        ], baseline=valor(BASELINE, campo)))

    # 3. Speedup sobre o baseline em função do número de núcleos (memória folgada x apertada).
    def speedup(m, s):
        return [(n, base_ms / valor(execucao(nucleos=n, molduras=m, substituicao=s), "makespan")) for n in NUCLEOS]
    nomes.append(linhas("fig_speedup_nucleos",
                        eixo_nucleos + ", ymin=0, ylabel={speedup sobre o baseline}",
                        [("1024 molduras", speedup(1024, "lru")), ("32 molduras, LRU", speedup(32, "lru")),
                         ("32 molduras, FIFO", speedup(32, "fifo"))],
                        [(1.0, "baseline")]))

    # 4-5. Utilização média e throughput por número de núcleos (FCFS não preemptivo).
    for campo, nome, rotulo, ref in [("utilizacao_cpu", "fig_utilizacao_nucleos", "utilização média da CPU",
                                      valor(BASELINE, "utilizacao_cpu")),
                                     ("throughput", "fig_throughput_nucleos", "throughput (processos/1000 ciclos)",
                                      valor(BASELINE, "throughput"))]:
        series = [(leg, [(n, valor(execucao(nucleos=n, molduras=m, substituicao=s), campo)) for n in NUCLEOS])
                  for leg, m, s in [("1024 molduras", 1024, "lru"), ("32 molduras, LRU", 32, "lru"),
                                    ("32 molduras, FIFO", 32, "fifo")]]
        extra = ", ymax=1.05" if campo == "utilizacao_cpu" else ""
        nomes.append(linhas(nome, eixo_nucleos + f", ymin=0{extra}, ylabel={{{rotulo}}}", series,
                            [(ref, "baseline")] if ref is not None else []))

    # 6. Eficiência por núcleo (n = 4, 32 molduras, LRU).
    rotulos_politica = [("fcfs", None, "FCFS"), ("sjn", None, "SJN"), ("prioridade", None, "Prioridade"),
                        ("rr", Q_REF, f"RR (q={Q_REF})")]
    corpo = ""
    for i, (p, q, legenda) in enumerate(rotulos_politica):
        rot = execucao(escalonador=p, quantum=q)["rotulo"]
        pares = [(f"N{int(l['nucleo'])}", float(l["eficiencia"])) for l in NUCLEOS_CSV if l["rotulo"] == rot]
        corpo += f"\\addplot[{ESTILOS_BARRA[i]}] coordinates {{{coords(pares)}}};\n\\addlegendentry{{{legenda}}}\n"
    nomes.append(figura("fig_eficiencia_nucleos",
                        "ybar, bar width=6pt, symbolic x coords={N0,N1,N2,N3}, xtick=data, xticklabels={núcleo 0,"
                        "núcleo 1,núcleo 2,núcleo 3}, enlarge x limits=0.18, ymin=0, ymax=1.05, "
                        "ylabel={eficiência (ocupado / makespan)}", corpo))

    # 7-8. Efeito do quantum (n = 4, 32 molduras, LRU) para as políticas que de fato preemptam.
    xs = [f"q={q}" for q in QUANTA] + ["sem quantum"]
    for campo, nome, rotulo, extra in [("espera_media", "fig_quantum_espera", "tempo médio de espera (ciclos)", "ymin=0"),
                                       ("trocas_contexto", "fig_quantum_trocas", "trocas de contexto",
                                        "ymode=log, log basis y=10")]:
        series = []
        for p, leg in [("rr", "RR"), ("prioridade", "Prioridade")]:
            pares = [(f"q={q}", valor(execucao(escalonador=p, quantum=q), campo)) for q in QUANTA]
            pares.append(("sem quantum", valor(execucao(escalonador=p), campo)))
            series.append((leg, pares))
        nomes.append(linhas(nome, f"symbolic x coords={{{','.join(xs)}}}, xtick=data, enlarge x limits=0.12, "
                                  f"{extra}, xlabel={{quantum (ciclos)}}, ylabel={{{rotulo}}}", series))

    # 9. Faltas de página FIFO x LRU por política (n = 4, 32 molduras).
    nomes.append(barras_por_politica("fig_faltas_politicas", "faltas_pagina", "faltas de página", [
        ("FIFO", lambda p: execucao(escalonador=p, quantum=Q_REF if p == "rr" else None, substituicao="fifo")),
        ("LRU", lambda p: execucao(escalonador=p, quantum=Q_REF if p == "rr" else None, substituicao="lru")),
    ], rotulos_x=["FCFS", "SJN", f"RR (q={Q_REF})", "Prioridade"]))

    # 10-11. Sensibilidade ao número de molduras (FCFS não preemptivo, LRU): faltas e makespan.
    for campo, nome, rotulo, extra, refs in [
            ("faltas_pagina", "fig_faltas_molduras", "faltas de página", "ymode=log, log basis y=10", []),
            ("makespan", "fig_makespan_molduras", "makespan (ciclos)", "ymin=0", [(base_ms, "baseline")])]:
        series = [(f"{n} núcleo{'s' if n > 1 else ''}",
                   [(m, valor(execucao(nucleos=n, molduras=m), campo)) for m in MOLDURAS]) for n in NUCLEOS]
        nomes.append(linhas(nome, eixo_molduras + f", {extra}, ylabel={{{rotulo}}}", series, refs))

    return nomes


def tabela_resumo():
    """Tabela com os números do cenário de referência: a 'visão em tabela' dos gráficos."""
    linhas_tab = [
        "% Gerado por scripts/gerar_graficos.py: nao editar a mao.",
        f"% Cenario de referencia: {N_REF} nucleos, {MOLDURAS_REF} molduras, {SUBST_REF.upper()}; "
        "envolver num ambiente table com \\caption.",
        "\\begin{tabular}{@{}lrrrrr@{}}",
        "\\toprule",
        "Configuração & Makesp. & Espera & Retorno & Trocas & Faltas \\\\",
        "\\midrule",
        f"Baseline (FCFS, 1 núcleo) & {int(valor(BASELINE, 'makespan'))} & {valor(BASELINE, 'espera_media'):.0f} & "
        f"{valor(BASELINE, 'retorno_medio'):.0f} & {BASELINE['trocas_contexto']} & -- \\\\",
    ]
    for q, modo in [(None, "NP"), (Q_REF, f"P, q={Q_REF}")]:
        linhas_tab.append("\\midrule")
        for p, rot in POLITICAS:
            r = execucao(escalonador=p, quantum=q)
            linhas_tab.append(f"{rot} ({modo}) & {r['makespan']} & {valor(r, 'espera_media'):.0f} & "
                              f"{valor(r, 'retorno_medio'):.0f} & {r['trocas_contexto']} & {r['faltas_pagina']} \\\\")
    linhas_tab += ["\\bottomrule", "\\end{tabular}"]
    (FIGURAS / "tabela_resumo.tex").write_text("\n".join(linhas_tab) + "\n")


def compilar(nomes):
    if not shutil.which("pdflatex"):
        print("pdflatex nao encontrado: fontes geradas em artigo/figuras/fontes/, PDFs nao compilados")
        return
    # Diretório de compilação FIXO (o /ID do PDF depende do caminho de saída).
    tmp = RAIZ / "build" / "figuras"
    tmp.mkdir(parents=True, exist_ok=True)
    if True:
        for nome in nomes:
            r = subprocess.run(["pdflatex", "-interaction=nonstopmode", "-halt-on-error",
                                f"-output-directory={tmp}", str(FONTES / f"{nome}.tex")],
                               capture_output=True, text=True,
                               # data fixa: PDFs idênticos byte a byte entre execuções (sem diffs espúrios no git)
                               env={**os.environ, "SOURCE_DATE_EPOCH": "1764460800", "FORCE_SOURCE_DATE": "1"})
            if r.returncode != 0:
                raise SystemExit(f"falha ao compilar {nome}:\n{r.stdout[-2000:]}")
            shutil.copy(pathlib.Path(tmp) / f"{nome}.pdf", FIGURAS / f"{nome}.pdf")
            print(f"artigo/figuras/{nome}.pdf")


if __name__ == "__main__":
    FIGURAS.mkdir(parents=True, exist_ok=True)
    nomes = gerar()
    tabela_resumo()
    compilar(nomes)
    print("artigo/figuras/tabela_resumo.tex")
