// falha_liberacao.cpp — o que acontece quando a LIBERAÇÃO do recurso falha.
//
// Contraparte em C++ de FalhaLiberacao.java. O recurso é simulado: sua
// liberação sempre falha. Em C++ a liberação fica no destrutor, que é
// implicitamente noexcept desde C++11; portanto a falha NÃO pode ser
// propagada como exceção. Se um destrutor lançasse durante o desempilhamento
// causado por outra exceção, o programa terminaria com std::terminate.
// A única opção é tratar a falha dentro do próprio destrutor (aqui: registrar).

#include <iostream>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace {

class RecursoQueFalha {
public:
    explicit RecursoQueFalha(const std::string& nome) : nome_(nome) {
        std::cout << "  [recurso] adquirido: " << nome_ << '\n';
    }

    ~RecursoQueFalha() {  // implicitamente noexcept
        std::cout << "  [recurso] destrutor chamado: " << nome_ << '\n';
        const bool liberou = false;  // falha simulada
        if (!liberou) {
            // Não é possível lançar daqui: a falha só pode ser registrada.
            std::cout << "  falha ao liberar " << nome_
                      << " registrada no destrutor (não pode ser propagada)\n";
        }
    }

    void usar() const { std::cout << "  corpo usa " << nome_ << " sem erro\n"; }

    RecursoQueFalha(const RecursoQueFalha&) = delete;
    RecursoQueFalha& operator=(const RecursoQueFalha&) = delete;

private:
    std::string nome_;
};

static_assert(std::is_nothrow_destructible<RecursoQueFalha>::value,
              "destrutores são noexcept por padrão");

}  // namespace

int main() {
    std::cout << "Cenário 1: corpo termina normalmente, liberação falha\n";
    try {
        RecursoQueFalha r("R1");
        r.usar();
    } catch (const std::exception& e) {
        std::cout << "  capturada: " << e.what() << '\n';
    }
    std::cout << "  nenhuma exceção chegou ao chamador\n";

    std::cout << "Cenário 2: corpo lança exceção, liberação também falha\n";
    try {
        RecursoQueFalha r("R2");
        r.usar();
        std::cout << "  corpo lança std::logic_error\n";
        throw std::logic_error("erro no corpo do bloco");
    } catch (const std::exception& e) {
        std::cout << "  capturada: " << e.what() << '\n';
        std::cout << "  (não existe equivalente a exceções suprimidas)\n";
    }
    return 0;
}
