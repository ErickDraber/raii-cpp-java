#!/usr/bin/env bash
# Teste complementar T10: falha durante a LIBERAÇÃO do recurso.
#
# Compila e executa testes/falha_liberacao/{falha_liberacao.cpp,FalhaLiberacao.java},
# em que o recurso simulado sempre falha ao ser liberado, e compara a saída de
# cada um com testes/esperado/T10_cpp.txt e testes/esperado/T10_java.txt.
#
# O que se espera observar:
#   Java — a falha de close() vira a exceção principal (cenário 1) ou fica
#          anexada como exceção suprimida à exceção do corpo (cenário 2);
#   C++  — o destrutor é noexcept: a falha só pode ser tratada dentro dele e
#          nunca chega ao chamador; não há equivalente a exceções suprimidas.
#
# Uso (a partir da raiz do repositório):
#   ./testes/falha_liberacao.sh            # verifica
#   ./testes/falha_liberacao.sh --gerar    # (re)gera os arquivos esperados

set -u
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
FONTES="$RAIZ/testes/falha_liberacao"
SAIDAS="$RAIZ/testes/saidas/falha_liberacao"
ESPERADO="$RAIZ/testes/esperado"
CXX="${CXX:-g++}"
GERAR=0
[ "${1:-}" = "--gerar" ] && GERAR=1

mkdir -p "$SAIDAS/java"
"$CXX" -std=c++17 -Wall -Wextra -Wpedantic -O2 -o "$SAIDAS/falha_liberacao" \
  "$FONTES/falha_liberacao.cpp" || exit 2
javac -Xlint:all -Werror -d "$SAIDAS/java" "$FONTES/FalhaLiberacao.java" || exit 2

"$SAIDAS/falha_liberacao" > "$SAIDAS/T10_cpp.txt"; ec_cpp=$?
java -cp "$SAIDAS/java" FalhaLiberacao > "$SAIDAS/T10_java.txt"; ec_java=$?

if [ $GERAR -eq 1 ]; then
  cp "$SAIDAS/T10_cpp.txt" "$ESPERADO/T10_cpp.txt"
  cp "$SAIDAS/T10_java.txt" "$ESPERADO/T10_java.txt"
fi

falhas=0
for ling in cpp java; do
  status="OK"
  cmp -s "$SAIDAS/T10_$ling.txt" "$ESPERADO/T10_$ling.txt" || status="FALHOU (difere do esperado)"
  [ "$status" = "OK" ] || falhas=$((falhas + 1))
  printf 'T10 %-4s Falha durante a liberação do recurso          %s\n' "$ling" "$status"
done
[ $ec_cpp -eq 0 ] && [ $ec_java -eq 0 ] || { echo "código de saída inesperado: $ec_cpp x $ec_java"; falhas=$((falhas + 1)); }

[ $falhas -eq 0 ] || exit 1
