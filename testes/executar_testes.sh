#!/usr/bin/env bash
# Executa os casos de teste T1–T9 nas implementações C++ e Java.
#
# Para cada caso:
#   1. roda as duas implementações com --rastrear (mostra aquisição/liberação);
#   2. compara a saída de cada uma com testes/esperado/Tn.txt;
#   3. compara as duas saídas entre si (devem ser idênticas byte a byte).
#
# Uso (a partir da raiz do repositório, após compilar com `make`):
#   ./testes/executar_testes.sh            # verifica
#   ./testes/executar_testes.sh --gerar    # (re)gera os arquivos esperados a partir do C++

set -u
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
CPP="$RAIZ/cpp/contador"
JAVA_CP="$RAIZ/java/build"
ESPERADO="$RAIZ/testes/esperado"
SAIDAS="$RAIZ/testes/saidas"
GERAR=0
[ "${1:-}" = "--gerar" ] && GERAR=1

mkdir -p "$ESPERADO" "$SAIDAS/cpp" "$SAIDAS/java"
cd "$RAIZ/testes/arquivos" || exit 2

declare -A CASOS=(
  [T1]="t1_valido.txt"
  [T2]="t2_a.txt t2_b.txt t2_c.txt"
  [T3]="inexistente.txt"
  [T4]="t4_marcador.txt"
  [T5]="t2_a.txt t4_marcador.txt inexistente.txt t2_b.txt"
  [T6]="t6_vazio.txt"
  [T7]="t7_utf8_invalido.txt"
  [T8]="t8_diretorio"
  [T9]="t9_crlf_acentos.txt"
)
declare -A DESCRICAO=(
  [T1]="Um arquivo válido"
  [T2]="Múltiplos arquivos válidos"
  [T3]="Arquivo inexistente"
  [T4]="Arquivo contendo #ERRO#"
  [T5]="Erro em arquivo intermediário"
  [T6]="Arquivo vazio"
  [T7]="(extra) Erro de leitura: UTF-8 inválido"
  [T8]="(extra) Diretório no lugar de arquivo"
  [T9]="(extra) CRLF, acentos, linha em branco"
)

falhas=0
for t in T1 T2 T3 T4 T5 T6 T7 T8 T9; do
  # shellcheck disable=SC2086
  "$CPP" --rastrear ${CASOS[$t]} > "$SAIDAS/cpp/$t.txt"; ec_cpp=$?
  # shellcheck disable=SC2086
  java -cp "$JAVA_CP" ContadorArquivos --rastrear ${CASOS[$t]} > "$SAIDAS/java/$t.txt" 2>/dev/null; ec_java=$?

  if [ $GERAR -eq 1 ]; then
    cp "$SAIDAS/cpp/$t.txt" "$ESPERADO/$t.txt"
  fi

  status="OK"
  cmp -s "$SAIDAS/cpp/$t.txt"  "$ESPERADO/$t.txt" || status="FALHOU (C++ difere do esperado)"
  cmp -s "$SAIDAS/java/$t.txt" "$ESPERADO/$t.txt" || status="FALHOU (Java difere do esperado)"
  cmp -s "$SAIDAS/cpp/$t.txt"  "$SAIDAS/java/$t.txt" || status="FALHOU (C++ e Java diferem)"
  [ $ec_cpp -eq $ec_java ] || status="FALHOU (códigos de saída diferem: $ec_cpp x $ec_java)"
  [ "$status" = "OK" ] || falhas=$((falhas + 1))

  printf '%-3s %-42s saída=%d  %s\n' "$t" "${DESCRICAO[$t]}" "$ec_cpp" "$status"
done

echo
if [ $falhas -eq 0 ]; then
  echo "Todos os casos passaram nas duas implementações."
else
  echo "$falhas caso(s) falharam."; exit 1
fi
