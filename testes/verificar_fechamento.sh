#!/usr/bin/env bash
# Verificação independente da liberação dos arquivos (Linux, requer strace).
#
# Executa o caso T5 (erro em arquivo intermediário) sob strace e mostra, para
# cada implementação, as chamadas de sistema openat/close dos arquivos de
# teste. Cada openat bem-sucedido deve ser seguido de um close do mesmo
# descritor ANTES da abertura do próximo arquivo — inclusive no arquivo cujo
# processamento foi interrompido pela sequência #ERRO#.

set -u
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
cd "$RAIZ/testes/arquivos" || exit 2
ARQS="t2_a.txt t4_marcador.txt inexistente.txt t2_b.txt"

filtrar() {
  # Mantém o openat dos arquivos de teste e o primeiro close do descritor devolvido.
  python3 -c '
import re, sys
linhas = open(sys.argv[1]).read().splitlines()
abertos = {}
for l in linhas:
    m = re.search(r"openat\(AT_FDCWD, \"(t\d_[^\"]*|inexistente[^\"]*)\".*= (-?\d+)", l)
    if m:
        nome, fd = m.group(1), m.group(2)
        print("  open  %-18s -> fd %s" % (nome, fd if fd != "-1" else "-1 (ENOENT)"))
        if fd != "-1":
            abertos[fd] = nome
        continue
    m = re.search(r"close\((\d+)\)", l)
    if m and m.group(1) in abertos:
        print("  close fd %-3s       (%s)" % (m.group(1), abertos.pop(m.group(1))))
if abertos:
    print("  NÃO FECHADOS:", abertos)
else:
    print("  => todo arquivo aberto foi fechado antes do próximo")
' "$1"
}

echo "C++ (RAII):"
# shellcheck disable=SC2086
strace -f -e trace=openat,close -o /tmp/trace_cpp.txt "$RAIZ/cpp/contador" $ARQS > /dev/null
filtrar /tmp/trace_cpp.txt
echo
echo "Java (try-with-resources):"
# shellcheck disable=SC2086
strace -f -e trace=openat,close -o /tmp/trace_java.txt \
  java -cp "$RAIZ/java/build" ContadorArquivos $ARQS > /dev/null 2>&1
filtrar /tmp/trace_java.txt
