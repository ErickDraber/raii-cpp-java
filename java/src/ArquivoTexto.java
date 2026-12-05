import java.io.BufferedReader;
import java.io.IOException;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.StandardCharsets;
import java.nio.file.AccessDeniedException;
import java.nio.file.Files;
import java.nio.file.NoSuchFileException;
import java.nio.file.Path;

/**
 * Recurso gerenciado: um arquivo texto aberto para leitura.
 *
 * <p>Implementa {@link AutoCloseable} para poder ser declarado no cabeçalho de
 * um try-with-resources. A aquisição ocorre em {@link #abrir(String)}; a
 * liberação ocorre em {@link #close()}, que é chamado <em>pelo compilador</em>
 * (código gerado pelo try-with-resources) ao sair do bloco, por qualquer
 * caminho. O programa nunca chama close() explicitamente.
 */
final class ArquivoTexto implements AutoCloseable {

    private final String nome;
    private final BufferedReader leitor;

    private ArquivoTexto(String nome, BufferedReader leitor) {
        this.nome = nome;
        this.leitor = leitor;
        ContadorArquivos.rastrear("adquirido", nome);
    }

    /** Abre o arquivo ou lança {@link ErroProcessamento.Abertura}. */
    static ArquivoTexto abrir(String nome) throws ErroProcessamento.Abertura {
        Path caminho = Path.of(nome);
        if (Files.isDirectory(caminho)) {
            throw new ErroProcessamento.Abertura(nome, "não é um arquivo regular (diretório)");
        }
        try {
            // Decodificador UTF-8 estrito: bytes inválidos geram exceção na leitura.
            BufferedReader leitor = Files.newBufferedReader(caminho, StandardCharsets.UTF_8);
            return new ArquivoTexto(nome, leitor);
        } catch (NoSuchFileException e) {
            throw new ErroProcessamento.Abertura(nome, "arquivo não encontrado");
        } catch (AccessDeniedException e) {
            throw new ErroProcessamento.Abertura(nome, "acesso negado");
        } catch (IOException e) {
            throw new ErroProcessamento.Abertura(nome, "falha ao abrir o arquivo");
        }
    }

    /**
     * Lê a próxima linha, sem terminador, ou {@code null} no fim do arquivo.
     * Falhas de E/S são convertidas em {@link ErroProcessamento.Leitura}.
     */
    String lerLinha() throws ErroProcessamento.Leitura {
        try {
            return leitor.readLine();
        } catch (CharacterCodingException e) {
            // Sem número de linha: o BufferedReader decodifica blocos inteiros
            // antecipadamente, então a falha pode surgir antes da linha culpada.
            throw new ErroProcessamento.Leitura(nome, "conteúdo não é UTF-8 válido");
        } catch (IOException e) {
            throw new ErroProcessamento.Leitura(nome, "falha de E/S durante a leitura");
        }
    }

    String nome() {
        return nome;
    }

    /** Libera o recurso. Invocado automaticamente pelo try-with-resources. */
    @Override
    public void close() throws ErroProcessamento.Leitura {
        try {
            leitor.close();
        } catch (IOException e) {
            throw new ErroProcessamento.Leitura(nome, "falha ao fechar o arquivo");
        } finally {
            ContadorArquivos.rastrear("liberado", nome);
        }
    }
}
