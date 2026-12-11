#!/usr/bin/env python3
"""Cálculo independente dos resultados esperados (terceira implementação).

Recalcula, em Python e sem reaproveitar nada do código C++ ou Java, a saída
de cada caso de teste T1–T9 a partir dos critérios de contagem do README, e a
compara com testes/esperado/Tn.txt (desconsiderando as linhas de
rastreamento "[recurso] ...", que dependem do mecanismo de cada linguagem).

Uso (a partir da raiz do repositório):  python3 testes/contagem_independente.py
"""

import os
import re
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ARQUIVOS = os.path.join(RAIZ, "testes", "arquivos")
ESPERADO = os.path.join(RAIZ, "testes", "esperado")

CASOS = {
    "T1": ["t1_valido.txt"],
    "T2": ["t2_a.txt", "t2_b.txt", "t2_c.txt"],
    "T3": ["inexistente.txt"],
    "T4": ["t4_marcador.txt"],
    "T5": ["t2_a.txt", "t4_marcador.txt", "inexistente.txt", "t2_b.txt"],
    "T6": ["t6_vazio.txt"],
    "T7": ["t7_utf8_invalido.txt"],
    "T8": ["t8_diretorio"],
    "T9": ["t9_crlf_acentos.txt"],
}

# Palavra: sequência máxima sem os seis espaços ASCII de isspace() no locale "C".
# (str.split() sem argumentos não serve: ele também separa em espaços Unicode.)
PALAVRA = re.compile(r"[^ \t\n\x0b\x0c\r]+")


class Erro(Exception):
    def __init__(self, tipo, detalhe):
        super().__init__(detalhe)
        self.tipo = tipo


def contar(caminho):
    """Retorna (linhas, palavras, caracteres) ou lança Erro."""
    if os.path.isdir(caminho):
        raise Erro("abertura", "não é um arquivo regular (diretório)")
    if not os.path.exists(caminho):
        raise Erro("abertura", "arquivo não encontrado")
    with open(caminho, "rb") as f:
        dados = f.read()
    linhas = dados.split(b"\n")
    if linhas and linhas[-1] == b"":  # "\n" final não cria linha extra
        linhas.pop()
    total = [0, 0, 0]
    for numero, bruta in enumerate(linhas, start=1):
        if bruta.endswith(b"\r"):  # CRLF
            bruta = bruta[:-1]
        if b"#ERRO#" in bruta:
            raise Erro("marcador", "sequência #ERRO# encontrada na linha %d; "
                       "processamento do arquivo interrompido" % numero)
        try:
            texto = bruta.decode("utf-8", errors="strict")
        except UnicodeDecodeError:
            raise Erro("leitura", "conteúdo não é UTF-8 válido") from None
        total[0] += 1
        total[1] += len(PALAVRA.findall(texto))
        total[2] += len(texto)  # pontos de código
    return tuple(total)


def bloco(rotulo, c):
    return [rotulo, "  Linhas:     %d" % c[0], "  Palavras:   %d" % c[1],
            "  Caracteres: %d" % c[2]]


def saida_do_caso(nomes):
    saida, soma, sucesso, falhas = [], [0, 0, 0], 0, 0
    for nome in nomes:
        try:
            c = contar(os.path.join(ARQUIVOS, nome))
        except Erro as e:
            saida.append("ERRO [%s] %s: %s" % (e.tipo, nome, e))
            falhas += 1
            continue
        saida += bloco("Arquivo: " + nome, c)
        soma = [a + b for a, b in zip(soma, c)]
        sucesso += 1
    saida.append("-" * 40)
    saida += bloco("Totais (%d arquivo(s) processado(s) com sucesso, %d com erro)"
                   % (sucesso, falhas), soma)
    return saida


def main():
    falhas = 0
    for caso, nomes in CASOS.items():
        with open(os.path.join(ESPERADO, caso + ".txt"), encoding="utf-8", newline="") as f:
            esperado = [l for l in f.read().split("\n")
                        if l and not l.startswith("  [recurso]")]
        obtido = saida_do_caso(nomes)
        ok = obtido == esperado
        falhas += not ok
        print("%-3s %s" % (caso, "OK" if ok else "DIFERE do esperado"))
        if not ok:
            for linha in obtido:
                print("    " + linha)
    print()
    if falhas:
        print("%d caso(s) diferem do cálculo independente." % falhas)
        return 1
    print("O cálculo independente em Python confirma os nove arquivos esperados.")
    return 0


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    sys.exit(main())
