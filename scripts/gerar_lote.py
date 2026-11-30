#!/usr/bin/env python3
"""
Gera o lote de experimentos (issue #19): programas em programas/experimento/,
o manifesto lotes/experimento.lote e a tabela lotes/experimento.md.

Os programas são montados para a ISA RISC de 16 bits do baseline e gravados no
formato do baseline (hex + .data), para que multicore e baseline executem
EXATAMENTE os mesmos arquivos. O burst de cada programa é MEDIDO executando o
baseline (linha "Instrucoes Executadas"), e não estimado.

Uso (na raiz do repositório, com o baseline compilado: make baseline):
    python3 scripts/gerar_lote.py

Restrições da ISA que moldam os programas:
  - LOAD/STORE endereçam só 0x00..0xFF  -> dados ficam em 0x10..0xFF (blocos 0..3)
  - BEQ usa os bits [7:4] tanto para Rf1 quanto para o alvo -> comparando com R0,
    o alvo fica em 0x00..0x0F; por isso a saída do laço fica no início do código
  - JUMP endereça 0x000..0xFFF (blocos 0..63) -> o corpo dos laços pode se
    espalhar por até 64 blocos, o que gera pressão sobre as 32 molduras
"""
import pathlib
import re
import subprocess
import sys

RAIZ = pathlib.Path(__file__).resolve().parent.parent
DIR_PROGRAMAS = "programas/experimento"
TAM_BLOCO = 64

# Variáveis fixas de todo laço (bloco 0).
ZERO, UM, CONT = 0x10, 0x11, 0x12
INICIO_LACO, SAIDA_LACO = 0x03, 0x05


# --- Montador mínimo ---------------------------------------------------------------
def LOAD(r, a):     return 0x1000 | (r << 8) | a
def STORE(r, a):    return 0x3000 | (r << 8) | a
def ADD(d, a, b):   return 0x2000 | (d << 8) | (a << 4) | b
def SUB(d, a, b):   return 0x4000 | (d << 8) | (a << 4) | b
def AND(d, a, b):   return 0x5000 | (d << 8) | (a << 4) | b
def OR(d, a, b):    return 0x6000 | (d << 8) | (a << 4) | b
def JUMP(a):
    assert 0 <= a < 0x1000, a
    return 0x8000 | a
def BEQ(a, b, alvo):
    assert alvo >> 4 == b, "BEQ: os bits [7:4] do alvo sao o registrador Rf1"
    return 0x7000 | (a << 8) | alvo
HALT = 0xF000


class Programa:
    def __init__(self, descricao):
        self.descricao = descricao
        self.codigo = {}   # endereço lógico -> instrução
        self.dados = {}    # endereço lógico -> valor

    def emitir(self, endereco, instrucoes):
        for i, ins in enumerate(instrucoes):
            e = endereco + i
            assert e not in self.codigo, f"colisao de codigo em {e:#x}"
            assert not 0x10 <= e <= 0xFF, f"codigo invadindo a area de dados em {e:#x}"
            self.codigo[e] = ins

    def blocos(self):
        return sorted({e // TAM_BLOCO for e in list(self.codigo) + list(self.dados)})

    def texto(self):
        linhas = [f"// {self.descricao}",
                  "// Gerado por scripts/gerar_lote.py: nao editar a mao.",
                  f"// Blocos logicos usados: {len(self.blocos())} ({', '.join(map(str, self.blocos()))})"]
        fim = max(self.codigo)
        for e in range(fim + 1):
            linhas.append(f"{self.codigo.get(e, 0):04X}" + ("" if e in self.codigo else " // vazio"))
        linhas.append("")
        linhas.append(".data")
        for e in sorted(self.dados):
            linhas.append(f"{e:02X} {self.dados[e]:04X}")
        return "\n".join(linhas) + "\n"


def laco(descricao, iteracoes, trechos, dados_extra=None):
    """
    Laço contado: R0 = 0, R1 = 1, R3 = contador.
      0x00-0x02  carrega constantes e contador
      0x03       BEQ R3, R0, 0x05  (fim do laço)
      0x04       JUMP primeiro trecho
      0x05       HALT
    Cada trecho do corpo termina com JUMP para o próximo; o último decrementa o
    contador e volta para 0x03.
    """
    p = Programa(descricao)
    p.dados.update({ZERO: 0, UM: 1, CONT: iteracoes})
    p.dados.update(dados_extra or {})
    p.emitir(0x00, [LOAD(0, ZERO), LOAD(1, UM), LOAD(3, CONT),
                    BEQ(3, 0, SAIDA_LACO), JUMP(trechos[0][0]), HALT])
    for i, (endereco, corpo) in enumerate(trechos):
        if i + 1 < len(trechos):
            fim = [JUMP(trechos[i + 1][0])]
        else:
            fim = [SUB(3, 3, 1), STORE(3, CONT), JUMP(INICIO_LACO)]
        p.emitir(endereco, corpo + fim)
    return p


# --- Tipos de programa --------------------------------------------------------------
def cpu_bound(iteracoes, operacoes):
    """Muitas operações na ULA, quase nenhum acesso a dados: 2 blocos (0 e 4)."""
    ops = [ADD(2, 2, 1), OR(4, 2, 1), AND(5, 4, 2), SUB(6, 2, 1)]
    corpo = [ops[i % len(ops)] for i in range(operacoes)]
    return laco(f"CPU-bound: {iteracoes} iteracoes x {operacoes} operacoes na ULA", iteracoes, [(0x100, corpo)])


def localidade(iteracoes):
    """Lê e escreve sempre as mesmas variáveis do bloco 0: alta localidade, 2 blocos."""
    corpo = [LOAD(4, 0x13), ADD(4, 4, 1), STORE(4, 0x13),
             LOAD(5, 0x14), ADD(5, 5, 4), STORE(5, 0x14)]
    return laco(f"Localidade: {iteracoes} iteracoes sobre 2 variaveis do bloco 0", iteracoes,
                [(0x100, corpo)], {0x13: 0, 0x14: 0})


def espalhado(iteracoes, blocos_codigo):
    """
    Sem localidade: o corpo salta por `blocos_codigo` blocos distantes e acessa
    dados nos blocos 1, 2 e 3. Cada iteração toca todos esses blocos em ciclo,
    enquanto o bloco 0 (teste do laço) é usado a toda iteração: é o padrão em
    que LRU (mantém o bloco quente) e FIFO (expulsa o mais antigo, que é o
    quente) se diferenciam.
    """
    dados = [0x50, 0x90, 0xD0]  # blocos 1, 2, 3
    trechos = []
    for i, b in enumerate(blocos_codigo):
        d = dados[i % len(dados)]
        trechos.append((b * TAM_BLOCO, [LOAD(4, d), ADD(4, 4, 1), STORE(4, d)]))
    return laco(f"Sem localidade: {iteracoes} iteracoes saltando por {len(blocos_codigo)} blocos de codigo",
                iteracoes, trechos, {d: 0 for d in dados})


def misto(iteracoes):
    """Trecho CPU-bound perto do início e trecho com dados num bloco distante."""
    trechos = [(0x100, [ADD(2, 2, 1), ADD(2, 2, 1), OR(4, 2, 1), AND(5, 4, 2)]),
               (30 * TAM_BLOCO, [LOAD(4, 0x60), ADD(4, 4, 2), STORE(4, 0x60)])]
    return laco(f"Misto: {iteracoes} iteracoes, CPU + dados em bloco distante", iteracoes, trechos, {0x60: 0})


def blocos_distribuidos(n, primeiro, passo):
    return [primeiro + i * passo for i in range(n)]


# nome, programa (None = job original do baseline), tipo, prioridade (menor = maior)
LOTE = [
    ("job1_soma",     None,                                         "curto (baseline)", 2),
    ("job2_vetor",    None,                                         "curto (baseline)", 1),
    ("job3_loop",     None,                                         "curto (baseline)", 0),
    ("cpu_a",         cpu_bound(40, 8),                             "CPU-bound", 2),
    ("cpu_b",         cpu_bound(80, 6),                             "CPU-bound", 1),
    ("cpu_c",         cpu_bound(150, 10),                           "CPU-bound", 3),
    ("local_a",       localidade(60),                               "localidade", 1),
    ("local_b",       localidade(120),                              "localidade", 2),
    ("local_c",       localidade(200),                              "localidade", 3),
    ("espalhado_a",   espalhado(30, blocos_distribuidos(8, 4, 7)),  "sem localidade", 0),
    ("espalhado_b",   espalhado(40, blocos_distribuidos(10, 5, 6)), "sem localidade", 1),
    ("espalhado_c",   espalhado(25, blocos_distribuidos(14, 6, 4)), "sem localidade", 2),
    ("espalhado_d",   espalhado(50, blocos_distribuidos(12, 7, 5)), "sem localidade", 3),
    ("misto_a",       misto(100),                                   "misto", 0),
    ("misto_b",       misto(70),                                    "misto", 2),
]


def medir_bursts(caminhos):
    """Executa o baseline com todos os programas e lê 'Instrucoes Executadas' de cada job."""
    binario = RAIZ / "baseline" / "simulador"
    if not binario.exists():
        sys.exit("compile o baseline antes: make baseline")
    saida = subprocess.run([str(binario), *caminhos], cwd=RAIZ, capture_output=True, text=True, check=True).stdout
    if re.search(r"INTERRUPCAO|excedeu|Falha|ERRO", saida):
        sys.exit("o baseline abortou algum programa:\n" + saida)
    bursts = [int(x) for x in re.findall(r"Instrucoes Executadas: (\d+)", saida)]
    if len(bursts) != len(caminhos):
        sys.exit("nao foi possivel medir o burst de todos os programas")
    return bursts


def main():
    destino = RAIZ / DIR_PROGRAMAS
    destino.mkdir(parents=True, exist_ok=True)
    caminhos, blocos = [], []
    for nome, programa, _, _ in LOTE:
        if programa is None:
            caminho = f"programas/{nome}.txt"
            blocos.append(1)
        else:
            caminho = f"{DIR_PROGRAMAS}/{nome}.txt"
            (RAIZ / caminho).write_text(programa.texto())
            blocos.append(len(programa.blocos()))
        caminhos.append(caminho)

    bursts = medir_bursts(caminhos)

    largura = max(map(len, caminhos))
    manifesto = ["# Lote dos experimentos (#19). Gerado por scripts/gerar_lote.py: nao editar a mao.",
                 "# programa  prioridade (menor = maior)  burst (instrucoes, medido no baseline)"]
    tabela = ["# Lote de experimentos", "",
              "Gerado por `scripts/gerar_lote.py`. Burst medido no baseline single-core.", "",
              "| Programa | Tipo | Prioridade | Burst (instr.) | Blocos lógicos |",
              "|---|---|---:|---:|---:|"]
    for (nome, _, tipo, prioridade), caminho, burst, nb in zip(LOTE, caminhos, bursts, blocos):
        manifesto.append(f"{caminho:<{largura}}  {prioridade}  {burst}")
        tabela.append(f"| {nome} | {tipo} | {prioridade} | {burst} | {nb} |")
    total_blocos = sum(blocos)
    tabela += ["", f"Total: {len(LOTE)} programas, {sum(bursts)} instruções, {total_blocos} blocos lógicos "
               f"(a memória física tem 32 molduras)."]

    (RAIZ / "lotes" / "experimento.lote").write_text("\n".join(manifesto) + "\n")
    (RAIZ / "lotes" / "experimento.md").write_text("\n".join(tabela) + "\n")
    print("\n".join(tabela))


if __name__ == "__main__":
    main()
