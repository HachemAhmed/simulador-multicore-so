# Simulador multicore (C++17). Use: make | make test | make run | make baseline | make clean

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2 -pthread -Isrc -MMD -MP
BUILD    := build
TARGET   := simulador

FONTES   := $(shell find src -name '*.cpp' ! -name main.cpp)
OBJETOS  := $(FONTES:%.cpp=$(BUILD)/%.o)
TESTES   := $(wildcard tests/*.cpp)
BIN_TESTES := $(TESTES:tests/%.cpp=$(BUILD)/tests/%)

.PHONY: all run test baseline lote experimentos graficos diagramas clean help

all: $(TARGET)

$(TARGET): $(BUILD)/src/main.o $(OBJETOS)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Cada arquivo em tests/ vira um executável ligado a todos os módulos.
$(BUILD)/tests/%: $(BUILD)/tests/%.o $(OBJETOS)
	$(CXX) $(CXXFLAGS) $^ -o $@

run: $(TARGET)
	./$(TARGET)

test: $(BIN_TESTES)
	@for t in $(BIN_TESTES); do ./$$t || exit 1; done

# Simulador single-core de referência (comparação do artigo)
baseline:
	$(MAKE) -C baseline

# Regenera o lote de experimentos (programas + manifesto com bursts medidos no baseline)
lote: baseline
	python3 scripts/gerar_lote.py

# Matriz de cenários do artigo (#22): grava resultados/*.csv
experimentos:
	./scripts/rodar_experimentos.sh

# Gráficos do artigo (#23): artigo/figuras/*.pdf a partir de resultados/
graficos:
	python3 scripts/gerar_graficos.py

# Fluxogramas e diagramas TikZ do artigo: artigo/figuras/diag_*.pdf
diagramas:
	./scripts/compilar_diagramas.sh

clean:
	rm -rf $(BUILD) $(TARGET)
	$(MAKE) -C baseline clean

help:
	@echo "make           compila o simulador multicore (./simulador)"
	@echo "make test      compila e roda os testes de tests/"
	@echo "make run       roda com config/padrao.cfg"
	@echo "make baseline  compila o baseline single-core (baseline/simulador)"
	@echo "make lote      regenera lotes/experimento.lote (requer python3)"
	@echo "make experimentos  roda a matriz de cenarios -> resultados/*.csv"
	@echo "make graficos  gera artigo/figuras/fig_*.pdf a partir de resultados/ (python3 + pdflatex)"
	@echo "make diagramas compila os fluxogramas TikZ em artigo/figuras/diag_*.pdf (pdflatex)"
	@echo "make clean     remove binarios e build/"

-include $(OBJETOS:.o=.d) $(BUILD)/src/main.d
