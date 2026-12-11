CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2

all: cpp java

cpp: cpp/contador

cpp/contador: cpp/contador.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

java: java/build/ContadorArquivos.class

java/build/ContadorArquivos.class: $(wildcard java/src/*.java)
	mkdir -p java/build
	javac -d java/build java/src/*.java

testes: all
	bash testes/executar_testes.sh
	bash testes/falha_liberacao.sh
	python3 testes/contagem_independente.py

clean:
	rm -rf cpp/contador java/build testes/saidas

.PHONY: all cpp java testes clean
