#ifndef Extrator_text   // guardas de cabeçalho, impedem inclusões cíclicas
#define Extrator_text

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

int subpasta_resultados(const char *saida){
    if (mkdir(saida, 0755) == 0) {
        return 0;
    } else {
        return 1;
    }
}
int extrair_pdf(const char *pdf, const char *saida) {

    pid_t processo = fork();

    if (processo < 0) {
        perror("Erro ao criar processo");
        return -1;
    }

    if (processo == 0) {

        int arquivo = open(
            saida,
            O_WRONLY | O_CREAT | O_TRUNC,
            0644
        );

        if (arquivo == -1) {
            perror("Erro ao criar arquivo");
            _exit(1);
        }

        dup2(arquivo, STDOUT_FILENO);
        close(arquivo);

        execlp(
            "pdftotext",
            "pdftotext",
            "-layout",
            pdf,
            "-",
            (char *)NULL
        );

        perror("Erro ao executar pdftotext");
        _exit(127);
    }

    int status;

    if (waitpid(processo, &status, 0) == -1) {
        perror("Erro ao aguardar processo");
        return -1;
    }

    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        return 0;
    }

    return -1;
}
// Verifica se o arquivo possui uma extensão permitida
int verificar_extensao(const char *nome) {

    const char *extensoes[] = {
        ".pdf",
        ".md",
        ".markdown",
        ".doc",
        ".docx"
    };

    size_t total = sizeof(extensoes) / sizeof(extensoes[0]);

    const char *ponto = strrchr(nome, '.');

    if (ponto == NULL)
        return 0;

    for (size_t i = 0; i < total; i++) {
        if (strcasecmp(ponto, extensoes[i]) == 0)
            return 1;
    }

    return 0;
}

#endif
/*

int main(void) {

    if (extrair_pdf(
        "calculo.pdf",
        "resultado.txt"
    ) == 0) {

        printf("PDF extraido com sucesso!\n");

    } else {

        printf("Erro na extracao.\n");
    }

    return 0;
}*/
