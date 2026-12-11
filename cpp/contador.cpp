// contador.cpp — Processamento de arquivos textuais com RAII (C++17)
//
// Uso: ./contador [--rastrear] arquivo1 [arquivo2 ...]
//
// Para cada arquivo, informa linhas, palavras e caracteres. Ao final,
// apresenta os totais dos arquivos processados com sucesso.
// Critérios de contagem: ver README.md (seção "Critérios de contagem").
//
// Toda a liberação de recursos decorre do fim do tempo de vida de objetos:
// não há nenhuma chamada explícita a close() neste programa.

#include <cerrno>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

bool g_rastrear = false;  // ativado por --rastrear: mostra aquisição/liberação

// ---------------------------------------------------------------------------
// Hierarquia de erros recuperáveis (um arquivo falha, os demais prosseguem)
// ---------------------------------------------------------------------------
class ErroProcessamento : public std::runtime_error {
public:
    ErroProcessamento(const std::string& tipo, const std::string& arquivo,
                      const std::string& detalhe)
        : std::runtime_error(detalhe), tipo_(tipo), arquivo_(arquivo) {}
    const std::string& tipo() const noexcept { return tipo_; }
    const std::string& arquivo() const noexcept { return arquivo_; }

private:
    std::string tipo_;
    std::string arquivo_;
};

class ErroAbertura : public ErroProcessamento {
public:
    ErroAbertura(const std::string& arquivo, const std::string& detalhe)
        : ErroProcessamento("abertura", arquivo, detalhe) {}
};

class ErroLeitura : public ErroProcessamento {
public:
    ErroLeitura(const std::string& arquivo, const std::string& detalhe)
        : ErroProcessamento("leitura", arquivo, detalhe) {}
};

class ErroMarcador : public ErroProcessamento {
public:
    ErroMarcador(const std::string& arquivo, std::size_t linha)
        : ErroProcessamento("marcador", arquivo,
                            "sequência #ERRO# encontrada na linha " +
                                std::to_string(linha) +
                                "; processamento do arquivo interrompido") {}
};

// ---------------------------------------------------------------------------
// Contagens
// ---------------------------------------------------------------------------
struct Contagem {
    std::size_t linhas = 0;
    std::size_t palavras = 0;
    std::size_t caracteres = 0;

    Contagem& operator+=(const Contagem& outra) {
        linhas += outra.linhas;
        palavras += outra.palavras;
        caracteres += outra.caracteres;
        return *this;
    }
};

// Espaço em branco = os seis caracteres ASCII de isspace() no locale "C".
// Bytes >= 0x80 (partes de caracteres UTF-8) nunca são separadores.
bool ehEspaco(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' ||
           c == '\r';
}

std::size_t contarPalavras(const std::string& linha) {
    std::size_t palavras = 0;
    bool dentro = false;
    for (unsigned char c : linha) {
        if (ehEspaco(c)) {
            dentro = false;
        } else if (!dentro) {
            dentro = true;
            ++palavras;
        }
    }
    return palavras;
}

// Conta pontos de código Unicode de uma linha UTF-8, validando a codificação
// com as mesmas regras do decodificador UTF-8 do Java (rejeita sequências
// truncadas, formas "overlong", substitutos UTF-16 e valores > U+10FFFF).
// Retorna false se a linha não for UTF-8 válido.
bool contarCaracteres(const std::string& linha, std::size_t& total) {
    std::size_t i = 0;
    const std::size_t n = linha.size();
    std::size_t contagem = 0;
    while (i < n) {
        const unsigned char c = static_cast<unsigned char>(linha[i]);
        std::size_t extras;
        unsigned int cp;
        if (c < 0x80) {
            extras = 0; cp = c;
        } else if (c >= 0xC2 && c <= 0xDF) {
            extras = 1; cp = c & 0x1Fu;
        } else if (c >= 0xE0 && c <= 0xEF) {
            extras = 2; cp = c & 0x0Fu;
        } else if (c >= 0xF0 && c <= 0xF4) {
            extras = 3; cp = c & 0x07u;
        } else {
            return false;
        }
        if (i + extras >= n) return false;  // sequência truncada
        for (std::size_t k = 1; k <= extras; ++k) {
            const unsigned char cc = static_cast<unsigned char>(linha[i + k]);
            if ((cc & 0xC0u) != 0x80u) return false;
            cp = (cp << 6) | (cc & 0x3Fu);
        }
        if ((extras == 2 && cp < 0x800) || (extras == 3 && cp < 0x10000) ||
            (cp >= 0xD800 && cp <= 0xDFFF) || cp > 0x10FFFF) {
            return false;
        }
        i += extras + 1;
        ++contagem;
    }
    total = contagem;
    return true;
}

void rastrear(const std::string& evento, const std::string& arquivo) {
    if (g_rastrear) {
        std::cout << "  [recurso] " << evento << ": " << arquivo << '\n';
    }
}

// ---------------------------------------------------------------------------
// ArquivoTexto: classe RAII responsável por um arquivo aberto para leitura.
//
// - Aquisição = inicialização: o construtor abre o arquivo; se não conseguir,
//   lança exceção e o objeto nunca passa a existir.
// - Liberação = destruição: quando o objeto sai de escopo (fim normal,
//   return antecipado ou propagação de exceção), o destrutor de std::ifstream
//   (membro fluxo_) fecha o arquivo. O destrutor de ArquivoTexto apenas
//   registra o evento; o fechamento em si é feito pelo membro.
// - Não copiável: um único dono para o recurso.
// ---------------------------------------------------------------------------
class ArquivoTexto {
public:
    explicit ArquivoTexto(const std::string& nome) : nome_(nome), fluxo_(nome) {
        // Neste ponto fluxo_ já foi construído. Se lançarmos exceção daqui,
        // o destrutor de ~ArquivoTexto NÃO roda (o objeto não chegou a
        // existir), mas o membro fluxo_ é destruído automaticamente.
        //
        // std::ifstream informa SE a abertura falhou, não o MOTIVO. O motivo é
        // lido de errno logo após a abertura. O padrão C++ não garante que
        // basic_filebuf::open preencha errno: isso vale na libstdc++ (GCC),
        // que abre o arquivo com fopen(), e o POSIX exige que fopen defina
        // errno. Em outra biblioteca o motivo poderia sair impreciso; a
        // detecção da falha (is_open) e a liberação não dependem disso.
        const int erro = errno;
        std::error_code ec;
        if (std::filesystem::is_directory(nome_, ec)) {
            throw ErroAbertura(nome_, "não é um arquivo regular (diretório)");
        }
        if (!fluxo_.is_open()) {
            if (erro == ENOENT)
                throw ErroAbertura(nome_, "arquivo não encontrado");
            if (erro == EACCES)
                throw ErroAbertura(nome_, "acesso negado");
            throw ErroAbertura(nome_, "falha ao abrir o arquivo");
        }
        rastrear("adquirido", nome_);
    }

    ~ArquivoTexto() { rastrear("liberado", nome_); }

    ArquivoTexto(const ArquivoTexto&) = delete;
    ArquivoTexto& operator=(const ArquivoTexto&) = delete;

    // Lê a próxima linha (sem o terminador). Retorna false no fim do arquivo.
    // Lança ErroLeitura se o fluxo entrar em estado de falha grave.
    bool lerLinha(std::string& linha) {
        if (std::getline(fluxo_, linha)) {
            if (!linha.empty() && linha.back() == '\r') linha.pop_back();  // CRLF
            return true;
        }
        if (fluxo_.bad()) throw ErroLeitura(nome_, "falha de E/S durante a leitura");
        return false;
    }

    const std::string& nome() const noexcept { return nome_; }

private:
    std::string nome_;
    std::ifstream fluxo_;
};

// Processa um arquivo. Qualquer saída desta função — return normal ou exceção
// lançada em qualquer ponto do laço — encerra o escopo de `arquivo` e,
// portanto, libera o recurso.
Contagem processarArquivo(const std::string& nome) {
    ArquivoTexto arquivo(nome);  // aquisição

    Contagem c;
    std::string linha;
    std::size_t numero = 0;
    while (arquivo.lerLinha(linha)) {
        ++numero;
        if (linha.find("#ERRO#") != std::string::npos) {
            throw ErroMarcador(nome, numero);  // saída antecipada por exceção
        }
        std::size_t chars = 0;
        if (!contarCaracteres(linha, chars)) {
            throw ErroLeitura(nome, "conteúdo não é UTF-8 válido");
        }
        ++c.linhas;
        c.palavras += contarPalavras(linha);
        c.caracteres += chars;
    }
    return c;
}  // <- fim do escopo: ~ArquivoTexto() e ~ifstream() executam aqui

void imprimirContagem(const std::string& rotulo, const Contagem& c) {
    std::cout << rotulo << '\n'
              << "  Linhas:     " << c.linhas << '\n'
              << "  Palavras:   " << c.palavras << '\n'
              << "  Caracteres: " << c.caracteres << '\n';
}

}  // namespace

int main(int argc, char* argv[]) {
    std::vector<std::string> arquivos;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--rastrear") g_rastrear = true;
        else arquivos.push_back(arg);
    }
    if (arquivos.empty()) {
        std::cout << "Uso: contador [--rastrear] arquivo1 [arquivo2 ...]\n";
        return 2;
    }

    Contagem total;
    std::size_t sucesso = 0;
    std::size_t falhas = 0;

    for (const auto& nome : arquivos) {
        try {
            const Contagem c = processarArquivo(nome);
            imprimirContagem("Arquivo: " + nome, c);
            total += c;
            ++sucesso;
        } catch (const ErroProcessamento& e) {
            std::cout << "ERRO [" << e.tipo() << "] " << e.arquivo() << ": "
                      << e.what() << '\n';
            ++falhas;
        }
    }

    std::cout << "----------------------------------------\n";
    imprimirContagem("Totais (" + std::to_string(sucesso) +
                         " arquivo(s) processado(s) com sucesso, " +
                         std::to_string(falhas) + " com erro)",
                     total);
    return falhas == 0 ? 0 : 1;
}
