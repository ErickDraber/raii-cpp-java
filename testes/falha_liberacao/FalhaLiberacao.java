import java.io.FileDescriptor;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;

/**
 * Demonstração: o que acontece quando a LIBERAÇÃO do recurso falha.
 *
 * <p>Um arquivo comum dificilmente falha ao fechar, então o recurso aqui é
 * simulado: {@code close()} sempre lança IOException. Dois cenários:
 * <ol>
 *   <li>o corpo do try termina normalmente e close() falha: a exceção de
 *       close() é a exceção principal e se propaga;</li>
 *   <li>o corpo lança e close() também falha: a exceção do corpo prevalece e a
 *       de close() fica anexada a ela como suprimida (JLS §14.20.3).</li>
 * </ol>
 */
public final class FalhaLiberacao {

    private FalhaLiberacao() {
    }

    static final class RecursoQueFalha implements AutoCloseable {
        private final String nome;

        RecursoQueFalha(String nome) {
            this.nome = nome;
            System.out.println("  [recurso] adquirido: " + nome);
        }

        void usar() {
            System.out.println("  corpo usa " + nome + " sem erro");
        }

        @Override
        public void close() throws IOException {
            System.out.println("  [recurso] close() chamado: " + nome);
            throw new IOException("falha simulada ao fechar " + nome);
        }
    }

    static void relatar(Exception e) {
        System.out.println("  capturada: " + e.getClass().getSimpleName() + ": " + e.getMessage());
        Throwable[] suprimidas = e.getSuppressed();
        System.out.println("  suprimidas: " + suprimidas.length);
        for (Throwable s : suprimidas) {
            System.out.println("    - " + s.getClass().getSimpleName() + ": " + s.getMessage());
        }
    }

    public static void main(String[] args) {
        System.setOut(new PrintStream(new FileOutputStream(FileDescriptor.out), true,
                StandardCharsets.UTF_8));

        System.out.println("Cenário 1: corpo termina normalmente, close() falha");
        try (RecursoQueFalha r = new RecursoQueFalha("R1")) {
            r.usar();
        } catch (IOException e) {
            relatar(e);
        }

        System.out.println("Cenário 2: corpo lança exceção, close() também falha");
        try (RecursoQueFalha r = new RecursoQueFalha("R2")) {
            r.usar();
            System.out.println("  corpo lança IllegalStateException");
            throw new IllegalStateException("erro no corpo do try");
        } catch (IllegalStateException | IOException e) {
            relatar(e);
        }
    }
}
