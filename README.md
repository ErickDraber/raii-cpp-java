# RAII em C++ × try-with-resources em Java

[![Testes e relatório](https://github.com/ErickDraber/raii-cpp-java/actions/workflows/testes.yml/badge.svg)](https://github.com/ErickDraber/raii-cpp-java/actions/workflows/testes.yml)

Trabalho de implementação de **Conceitos de Linguagens de Programação** (UFPel) — *Gerenciamento determinístico de recursos*.

**Integrantes:** Erick Draber · Gabriel Madureira · Tiago Duarte Mackedanz · Yuri Rosa

O relatório completo está em [`relatorio/relatorio.pdf`](relatorio/relatorio.pdf).

## O que o programa faz

Recebe uma lista de arquivos de texto pela linha de comando, processa um por vez e informa, para cada um, **linhas, palavras e caracteres**; ao final, mostra os **totais dos arquivos processados com sucesso**. Erros de abertura, de leitura e a presença da sequência `#ERRO#` interrompem apenas o arquivo atual; os demais continuam sendo processados.

As duas implementações produzem saída **idêntica byte a byte** e o mesmo código de saída.

| Implementação | Mecanismo de liberação | Arquivos |
|---|---|---|
| C++17 | RAII: classe `ArquivoTexto` com `std::ifstream` como membro; o arquivo é fechado pelo destrutor, ao fim do escopo | `cpp/contador.cpp` |
| Java 17+ | `ArquivoTexto implements AutoCloseable`, declarado em `try-with-resources` | `java/src/*.java` |

Nenhuma das duas chama `close()` explicitamente nos caminhos de execução.

## Requisitos

- `g++` com suporte a C++17 (testado com GCC 13.3)
- JDK 17 ou superior (testado com OpenJDK 21)
- `make` e `bash` (para os scripts de teste)
- opcional: `strace` (Linux) para a verificação de fechamento por chamadas de sistema

## Compilação

```bash
make            # compila as duas versões
# ou, manualmente:
g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -o cpp/contador cpp/contador.cpp
mkdir -p java/build && javac -d java/build java/src/*.java
```

## Execução

```bash
./cpp/contador [--rastrear] arquivo1 [arquivo2 ...]
java -cp java/build ContadorArquivos [--rastrear] arquivo1 [arquivo2 ...]
```

A opção `--rastrear` imprime uma linha `[recurso] adquirido` / `[recurso] liberado` sempre que um arquivo é aberto ou liberado, o que torna visível o momento da liberação.

Código de saída: `0` se todos os arquivos foram processados, `1` se algum teve erro, `2` se nenhum arquivo foi informado.

Exemplo:

```text
$ ./cpp/contador --rastrear testes/arquivos/t2_a.txt testes/arquivos/t4_marcador.txt
  [recurso] adquirido: testes/arquivos/t2_a.txt
  [recurso] liberado: testes/arquivos/t2_a.txt
Arquivo: testes/arquivos/t2_a.txt
  Linhas:     3
  Palavras:   6
  Caracteres: 28
  [recurso] adquirido: testes/arquivos/t4_marcador.txt
  [recurso] liberado: testes/arquivos/t4_marcador.txt
ERRO [marcador] testes/arquivos/t4_marcador.txt: sequência #ERRO# encontrada na linha 3; processamento do arquivo interrompido
----------------------------------------
Totais (1 arquivo(s) processado(s) com sucesso, 1 com erro)
  Linhas:     3
  Palavras:   6
  Caracteres: 28
```

## Testes

```bash
make testes                      # compila e roda T1–T9, T10 e o cálculo independente em Python
./testes/verificar_fechamento.sh # (Linux + strace) confere openat/close no nível do SO
```

- `executar_testes.sh` roda cada caso T1–T9 nas duas versões, compara cada saída com `testes/esperado/Tn.txt` e compara as duas saídas entre si.
- `falha_liberacao.sh` (T10) compila e roda `testes/falha_liberacao/`, em que o recurso simulado **sempre falha ao ser liberado**: em Java a falha de `close()` vira exceção principal ou **suprimida**; em C++ o destrutor é `noexcept` e a falha não pode sair dele.
- `contagem_independente.py` recalcula em Python, sem reaproveitar código das implementações, as saídas de T1–T9 e as compara com os arquivos esperados.

Os testes foram feitos para Linux (Ubuntu 24.04, GCC 13.3, OpenJDK 21). O workflow do GitHub Actions (`.github/workflows/testes.yml`) roda **todos** eles — inclusive a verificação com `strace` — a cada push, e também compila o relatório em PDF. No Windows, a saída do Java usa `\r\n` e não bate byte a byte com os arquivos esperados.

| Caso | Situação | Arquivos | Resultado esperado |
|---|---|---|---|
| T1 | Um arquivo válido | `t1_valido.txt` | 3 linhas, 22 palavras, 109 caracteres |
| T2 | Múltiplos arquivos válidos | `t2_a.txt t2_b.txt t2_c.txt` | contagens individuais e totais 8 / 21 / 141 |
| T3 | Arquivo inexistente | `inexistente.txt` | `ERRO [abertura] … arquivo não encontrado` |
| T4 | Arquivo contendo `#ERRO#` | `t4_marcador.txt` | `ERRO [marcador] … linha 3`; arquivo fora dos totais |
| T5 | Erro em arquivo intermediário | `t2_a.txt t4_marcador.txt inexistente.txt t2_b.txt` | os dois válidos são processados; totais 5 / 13 / 83 |
| T6 | Arquivo vazio | `t6_vazio.txt` | 0 / 0 / 0 |
| T7 | *(extra)* erro de leitura | `t7_utf8_invalido.txt` | `ERRO [leitura] … não é UTF-8 válido` |
| T8 | *(extra)* diretório | `t8_diretorio` | `ERRO [abertura] … não é um arquivo regular` |
| T9 | *(extra)* CRLF, acentos, linha vazia | `t9_crlf_acentos.txt` | 4 / 6 / 28 |
| T10 | *(extra)* falha ao liberar o recurso | recurso simulado | Java: exceção de `close()` principal / suprimida; C++: falha tratada no destrutor |

### Observação sobre a mensagem de erro de abertura em C++

`std::ifstream` informa **se** a abertura falhou, mas não o **motivo**. Para distinguir "arquivo não encontrado" de "acesso negado", `cpp/contador.cpp` lê `errno` logo após a abertura. O padrão C++ não garante que `std::basic_filebuf::open` preencha `errno`; isso funciona com a libstdc++ do GCC (que usa `fopen`, e o POSIX exige que `fopen` defina `errno`), mas é comportamento da implementação. Com outra biblioteca, o motivo pode sair impreciso. A detecção da falha e a liberação do recurso não dependem disso.

## Critérios de contagem

Definidos para que as duas linguagens deem exatamente o mesmo resultado:

- **Codificação:** os arquivos são lidos como **UTF-8**. Bytes que não formam UTF-8 válido são tratados como **erro de leitura** (Java usa o decodificador estrito de `Files.newBufferedReader`; C++ valida com as mesmas regras: rejeita sequências truncadas, formas *overlong*, substitutos UTF-16 e valores acima de U+10FFFF).
- **Linha:** sequência de caracteres terminada por `\n` (LF) ou pelo fim do arquivo. Uma última linha sem `\n` conta; um arquivo vazio tem 0 linhas; um `\n` final não cria linha extra. `\r\n` (CRLF) é aceito: o `\r` final é descartado. *Limitação:* `\r` isolado (Mac clássico) não é suportado como terminador — `readLine()` do Java o trataria como quebra, o `getline` do C++ não.
- **Palavra:** sequência máxima de caracteres que não são espaço em branco. Espaço em branco = os seis caracteres ASCII de `isspace()` no locale "C": espaço, `\t`, `\n`, `\v`, `\f`, `\r`. Espaços Unicode (p. ex. U+00A0) **não** separam palavras.
- **Caractere:** **ponto de código Unicode** (não byte, não unidade UTF-16), **sem** contar os terminadores de linha. Assim, `ç` conta 1 e um emoji conta 1 nas duas linguagens.
- **#ERRO#:** se uma linha contém a sequência `#ERRO#` em qualquer posição, o arquivo é interrompido nessa linha e **nada** dele entra nos totais.

## Estrutura

```
.
├── cpp/contador.cpp            implementação C++ (RAII)
├── java/src/                   implementação Java (try-with-resources)
│   ├── ContadorArquivos.java   main e processarArquivo
│   ├── ArquivoTexto.java       recurso AutoCloseable
│   ├── Contagem.java           record + critérios de contagem
│   └── ErroProcessamento.java  hierarquia selada de erros
├── testes/
│   ├── arquivos/               entradas dos testes
│   ├── esperado/               saídas esperadas T1–T9
│   ├── esperado/T10_*.txt      saídas esperadas do T10
│   ├── falha_liberacao/        T10: recurso que falha ao ser liberado (C++ e Java)
│   ├── executar_testes.sh      T1–T9
│   ├── falha_liberacao.sh      T10
│   ├── contagem_independente.py  cálculo independente em Python
│   ├── verificar_fechamento.sh
│   └── resultado_fechamento.txt
├── relatorio/                  relatorio.pdf e fonte LaTeX (XeLaTeX)
├── .github/workflows/          integração contínua (testes + PDF)
└── Makefile
```
