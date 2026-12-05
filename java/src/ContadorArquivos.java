import java.io.FileDescriptor;
import java.io.FileOutputStream;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

/**
 * Processamento de arquivos textuais com try-with-resources (Java 17+).
 *
 * <p>Uso: {@code java -cp build ContadorArquivos [--rastrear] arquivo1 [arquivo2 ...]}
 *
 * <p>Critérios de contagem: ver README.md (seção "Critérios de contagem").
 * O fechamento dos arquivos é feito exclusivamente pelo try-with-resources.
 */
public final class ContadorArquivos {

    private static boolean rastrear = false;

    private ContadorArquivos() {
    }

    static void rastrear(String evento, String arquivo) {
        if (rastrear) {
            System.out.println("  [recurso] " + evento + ": " + arquivo);
        }
    }

    /**
     * Processa um arquivo. Qualquer saída do bloco try — fim normal ou exceção
     * lançada no laço — faz o código gerado pelo compilador chamar
     * {@code arquivo.close()} antes de a exceção seguir adiante.
     */
    static Contagem processarArquivo(String nome) throws ErroProcessamento {
        try (ArquivoTexto arquivo = ArquivoTexto.abrir(nome)) {   // aquisição
            long linhas = 0, palavras = 0, caracteres = 0;
            long numero = 0;
            String linha;
            while ((linha = arquivo.lerLinha()) != null) {
                numero++;
                if (linha.contains("#ERRO#")) {
                    throw new ErroProcessamento.Marcador(nome, numero);  // saída antecipada
                }
                linhas++;
                palavras += Contagem.contarPalavras(linha);
                caracteres += Contagem.contarCaracteres(linha);
            }
            return new Contagem(linhas, palavras, caracteres);
        }   // <- aqui o compilador insere a chamada a arquivo.close()
    }

    private static void imprimirContagem(String rotulo, Contagem c) {
        System.out.println(rotulo);
        System.out.println("  Linhas:     " + c.linhas());
        System.out.println("  Palavras:   " + c.palavras());
        System.out.println("  Caracteres: " + c.caracteres());
    }

    public static void main(String[] args) {
        // Saída sempre em UTF-8, independentemente do locale do terminal,
        // para que a saída seja byte a byte idêntica à da versão C++.
        System.setOut(new PrintStream(new FileOutputStream(FileDescriptor.out), true,
                StandardCharsets.UTF_8));

        List<String> arquivos = new ArrayList<>();
        for (String arg : args) {
            if (arg.equals("--rastrear")) {
                rastrear = true;
            } else {
                arquivos.add(arg);
            }
        }
        if (arquivos.isEmpty()) {
            System.out.println("Uso: contador [--rastrear] arquivo1 [arquivo2 ...]");
            System.exit(2);
        }

        Contagem total = Contagem.ZERO;
        int sucesso = 0;
        int falhas = 0;

        for (String nome : arquivos) {
            try {
                Contagem c = processarArquivo(nome);
                imprimirContagem("Arquivo: " + nome, c);
                total = total.somar(c);
                sucesso++;
            } catch (ErroProcessamento e) {
                System.out.println("ERRO [" + e.tipo() + "] " + e.arquivo() + ": " + e.getMessage());
                for (Throwable suprimida : e.getSuppressed()) {
                    System.out.println("  (exceção suprimida ao fechar: " + suprimida.getMessage() + ")");
                }
                falhas++;
            }
        }

        System.out.println("----------------------------------------");
        imprimirContagem("Totais (" + sucesso + " arquivo(s) processado(s) com sucesso, "
                + falhas + " com erro)", total);
        System.exit(falhas == 0 ? 0 : 1);
    }
}
