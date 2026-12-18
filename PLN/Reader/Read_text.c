#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include "Extrator_text.h"
#include <ctype.h>

typedef struct {

    char *conteudo;
    char *arquivo;
    int pagina;

} Trecho;

typedef struct {
    char **arquivos;
    size_t quantidade;
    size_t capacidade;
} Biblioteca;

typedef struct {
    char **caminhos;
    size_t quantidade;
    size_t capacidade;
} ListaArquivos;
/*
 * Estrutura que representa um vetor dinamico de palavras.
 * quantidade: numero de palavras armazenadas.
 * capacidade: numero de posicoes atualmente reservadas.
 */
typedef struct {
    char **itens;
    size_t quantidade;
    size_t capacidade;
} VetorPalavras;

int criar_diretorio(){
    return 0;
}
int eh_separador(unsigned char caractere) {
    if (isspace(caractere)) {
        return 1;
    }

    if (caractere < 128 && ispunct(caractere)) {
        return 1;
    }

    return 0;
}

/*
 * Adiciona uma copia da palavra ao vetor.
 * O vetor aumenta de capacidade quando fica cheio.
 */
int adicionar_palavra(VetorPalavras *vetor,
                      const char *inicio,
                      size_t tamanho) {
    if (tamanho == 0) {
        return 0;
    }

    if (vetor->quantidade == vetor->capacidade) {
        size_t nova_capacidade =
            (vetor->capacidade == 0) ? 8 : vetor->capacidade * 2;

        char **novo = realloc(
            vetor->itens,
            nova_capacidade * sizeof(*vetor->itens)
        );

        if (novo == NULL) {
            return -1;
        }

        vetor->itens = novo;
        vetor->capacidade = nova_capacidade;
    }

    char *palavra = malloc(tamanho + 1);

    if (palavra == NULL) {
        return -1;
    }

    memcpy(palavra, inicio, tamanho);
    palavra[tamanho] = '\0';

    vetor->itens[vetor->quantidade] = palavra;
    vetor->quantidade++;

    return 0;
}
/* Inicializa o vetor sem reservar espaço antecipadamente. */
void inicializar_vetor(VetorPalavras *vetor) {
    vetor->itens = NULL;
    vetor->quantidade = 0;
    vetor->capacidade = 0;
}


/* Divide uma linha em palavras e adiciona cada palavra ao vetor. */
int tokenizar_linha(VetorPalavras *vetor, const char linha[]) {
    const char *inicio = NULL; 
    size_t tamanho = 0;

    for (size_t i = 0; ; i++) {
        unsigned char atual = (unsigned char)linha[i];

        if (atual == '\0' || eh_separador(atual)) {
            if (inicio != NULL) {
                if (adicionar_palavra(vetor, inicio, tamanho) != 0) {
                    return -1;
                }

                inicio = NULL;
                tamanho = 0;
            }

            if (atual == '\0') {
                break;
            }
        } else {
            if (inicio == NULL) {
                inicio = &linha[i];
                tamanho = 0;
            }

            tamanho++;
        }
    }

    return 0;
}

/* Le o arquivo linha por linha e cria o vetor de palavras. */
int ler_e_vetorizar(const char nome[], VetorPalavras *vetor) {
    FILE *arquivo = fopen(nome, "r");

    if (arquivo == NULL) {
        perror("Erro ao abrir arquivo");
        return -1;
    }

    char *linha = NULL;
    size_t capacidade_linha = 0;
    ssize_t tamanho_linha;

    while ((tamanho_linha = getline(&linha, &capacidade_linha, arquivo)) != -1) {
        (void)tamanho_linha;

        if (tokenizar_linha(vetor, linha) != 0) {
            free(linha);
            fclose(arquivo);
            return -1;
        }
    }

    free(linha);

    if (ferror(arquivo)) {
        fclose(arquivo);
        return -1;
    }

    fclose(arquivo);
    return 0;
}

/* Libera cada palavra e, depois, o vetor de ponteiros. */
void liberar_vetor(VetorPalavras *vetor) {
    for (size_t i = 0; i < vetor->quantidade; i++) {
        free(vetor->itens[i]);
    }

    free(vetor->itens);

    vetor->itens = NULL;
    vetor->quantidade = 0;
    vetor->capacidade = 0;
}

/* Mostra todas as palavras na ordem em que foram encontradas. */
void mostrar_vetor(const VetorPalavras *vetor) {
    printf("\nPalavras encontradas:\n");

    for (size_t i = 0; i < vetor->quantidade; i++) {
        printf("[%zu] %s\n", i, vetor->itens[i]);
    }

    printf("\nTotal de palavras: %zu\n", vetor->quantidade);
}

/* Mostra cada palavra uma vez e informa sua frequencia. */
void mostrar_frequencias(const VetorPalavras *vetor) {
    printf("\nFrequencia dos termos:\n");

    for (size_t i = 0; i < vetor->quantidade; i++) {
        int ja_mostrada = 0;

        for (size_t anterior = 0; anterior < i; anterior++) {
            if (strcmp(vetor->itens[i], vetor->itens[anterior]) == 0) {
                ja_mostrada = 1;
                break;
            }
        }

        if (ja_mostrada) {
            continue;
        }

        size_t frequencia = 0;

        for (size_t j = 0; j < vetor->quantidade; j++) {
            if (strcmp(vetor->itens[i], vetor->itens[j]) == 0) {
                frequencia++;
            }
        }

        printf("%-20s %zu\n", vetor->itens[i], frequencia);
    }
}

// Inicializa a estrutura
void inicializar_lista(ListaArquivos *lista) {
    lista->quantidade = 0;
    lista->capacidade = 2;

    lista->caminhos = malloc(
        lista->capacidade * sizeof(char *)
    );

    if (lista->caminhos == NULL) {
        perror("Erro ao alocar memoria");
        exit(EXIT_FAILURE);
    }
}

// Adiciona um caminho ao vetor
void adicionar_caminho(ListaArquivos *lista, const char *caminho) {

    // Verifica se precisamos aumentar a capacidade
    if (lista->quantidade == lista->capacidade) {

        size_t nova_capacidade = lista->capacidade * 2;

        char **novo_vetor = realloc(
            lista->caminhos,
            nova_capacidade * sizeof(char *)
        );

        if (novo_vetor == NULL) {
            perror("Erro ao expandir vetor");
            exit(EXIT_FAILURE);
        }

        lista->caminhos = novo_vetor;
        lista->capacidade = nova_capacidade;
    }

    // Reserva memória para armazenar a string
    size_t tamanho = strlen(caminho) + 1;

    lista->caminhos[lista->quantidade] = malloc(tamanho);

    if (lista->caminhos[lista->quantidade] == NULL) {
        perror("Erro ao armazenar caminho");
        exit(EXIT_FAILURE);
    }

    strcpy(lista->caminhos[lista->quantidade], caminho);

    lista->quantidade++;
}

// Libera toda a memória
void liberar_lista(ListaArquivos *lista) {

    for (size_t i = 0; i < lista->quantidade; i++) {
        free(lista->caminhos[i]);
    }

    free(lista->caminhos);

    lista->caminhos = NULL;
    lista->quantidade = 0;
    lista->capacidade = 0;
}

// Adiciona um caminho ao vetor dinâmico
int adicionar_arquivo(Biblioteca *bib, const char *caminho) {

    // Aumenta a capacidade quando necessário
    if (bib->quantidade == bib->capacidade) {

        size_t nova_capacidade =
            (bib->capacidade == 0) ? 10 : bib->capacidade * 2;

        char **novo = realloc(
            bib->arquivos,
            nova_capacidade * sizeof(char *)
        );

        if (novo == NULL)
            return 0;

        bib->arquivos = novo;
        bib->capacidade = nova_capacidade;
    }

    // Reserva memória para armazenar o caminho
    bib->arquivos[bib->quantidade] = malloc(strlen(caminho) + 1);

    if (bib->arquivos[bib->quantidade] == NULL)
        return 0;

    strcpy(bib->arquivos[bib->quantidade], caminho);

    bib->quantidade++;

    return 1;
}

// Percorre a pasta e suas subpastas
int listar_arquivos(const char *diretorio, Biblioteca *bib) {

    DIR *pasta = opendir(diretorio);

    if (pasta == NULL) {
        perror("Erro ao abrir diretorio");
        return 0;
    }

    struct dirent *entrada;

    while ((entrada = readdir(pasta)) != NULL) {

        // Ignora os diretórios atual e anterior
        if (strcmp(entrada->d_name, ".") == 0 ||
            strcmp(entrada->d_name, "..") == 0) {
            continue;
        }

        // Monta o caminho completo
        size_t tamanho = strlen(diretorio)
                       + strlen(entrada->d_name) + 2;

        char *caminho = malloc(tamanho);

        if (caminho == NULL) {
            closedir(pasta);
            return 0;
        }

        snprintf(caminho, tamanho, "%s/%s",
                 diretorio, entrada->d_name);

        struct stat info;

        if (lstat(caminho, &info) != 0) {
            free(caminho);
            continue;
        }

        // Se for diretório, entra nele
        if (S_ISDIR(info.st_mode)) {

            if (!listar_arquivos(caminho, bib)) {
                free(caminho);
                closedir(pasta);
                return 0;
            }
        }

        // Se for arquivo, verifica sua extensão
        else if (S_ISREG(info.st_mode)) {

            if (verificar_extensao(entrada->d_name)) {

                if (!adicionar_arquivo(bib, caminho)) {
                    free(caminho);
                    closedir(pasta);
                    return 0;
                }
            }
        }

        free(caminho);
    }

    closedir(pasta);

    return 1;
}

// Libera toda a memória utilizada pelo vetor
void liberar_biblioteca(Biblioteca *bib) {

    for (size_t i = 0; i < bib->quantidade; i++) {
        free(bib->arquivos[i]);
    }

    free(bib->arquivos);

    bib->arquivos = NULL;
    bib->quantidade = 0;
    bib->capacidade = 0;
}

int main(void) {
    Biblioteca bib = {NULL, 0, 0};
    ListaArquivos lista;
    char nome_arquivo[100];
    //int tamanho = strlen(nome_arquivo);

    // Diretório inicial/raiz
    const char *home = getenv("HOME");

    if (home == NULL) {
        printf("Não foi possível localizar HOME.\n");
        return 1;
    }

    char diretorio[1024]; // Raiz do programa

    snprintf(diretorio, sizeof(diretorio),
             "%s/Biblioteca", home);

    // Realiza a busca
    if (!listar_arquivos(diretorio, &bib)) {
        printf("Erro durante a busca.\n");
        liberar_biblioteca(&bib);
        return 1;
    }

    inicializar_lista(&lista);

    for (size_t i = 0; i < bib.quantidade; i++) {
        adicionar_caminho(&lista , bib.arquivos[i]);
        snprintf(nome_arquivo, sizeof(nome_arquivo),
         "resultado%zu.txt", i);
        extrair_pdf(bib.arquivos[i] ,nome_arquivo); // entra os arquivos

    // Extração do texto de arquivos vetorizados para após isso ser usado para ser tokenizado e vetorizado.

    

    
}
    liberar_biblioteca(&bib);
    return 0;
}
