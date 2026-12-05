/**
 * Erros recuperáveis: interrompem o processamento de um arquivo, mas não o
 * dos demais. Hierarquia selada (Java 17+) com os três tipos de erro.
 */
abstract sealed class ErroProcessamento extends Exception
        permits ErroProcessamento.Abertura, ErroProcessamento.Leitura, ErroProcessamento.Marcador {

    private static final long serialVersionUID = 1L;

    private final String tipo;
    private final String arquivo;

    protected ErroProcessamento(String tipo, String arquivo, String detalhe) {
        super(detalhe);
        this.tipo = tipo;
        this.arquivo = arquivo;
    }

    String tipo() {
        return tipo;
    }

    String arquivo() {
        return arquivo;
    }

    static final class Abertura extends ErroProcessamento {
        private static final long serialVersionUID = 1L;

        Abertura(String arquivo, String detalhe) {
            super("abertura", arquivo, detalhe);
        }
    }

    static final class Leitura extends ErroProcessamento {
        private static final long serialVersionUID = 1L;

        Leitura(String arquivo, String detalhe) {
            super("leitura", arquivo, detalhe);
        }
    }

    static final class Marcador extends ErroProcessamento {
        private static final long serialVersionUID = 1L;

        Marcador(String arquivo, long linha) {
            super("marcador", arquivo, "sequência #ERRO# encontrada na linha " + linha
                    + "; processamento do arquivo interrompido");
        }
    }
}
