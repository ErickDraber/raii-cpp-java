/** Contagens de um arquivo (ou totais acumulados). Imutável. */
record Contagem(long linhas, long palavras, long caracteres) {

    static final Contagem ZERO = new Contagem(0, 0, 0);

    Contagem somar(Contagem outra) {
        return new Contagem(linhas + outra.linhas, palavras + outra.palavras,
                caracteres + outra.caracteres);
    }

    /** Espaço em branco = os seis caracteres ASCII de isspace() do C. */
    static boolean ehEspaco(char c) {
        return c == ' ' || c == '\t' || c == '\n' || c == 0x0B || c == '\f' || c == '\r';
    }

    static long contarPalavras(String linha) {
        long palavras = 0;
        boolean dentro = false;
        for (int i = 0; i < linha.length(); i++) {
            if (ehEspaco(linha.charAt(i))) {
                dentro = false;
            } else if (!dentro) {
                dentro = true;
                palavras++;
            }
        }
        return palavras;
    }

    /** Caracteres = pontos de código Unicode (não unidades UTF-16). */
    static long contarCaracteres(String linha) {
        return linha.codePointCount(0, linha.length());
    }
}
