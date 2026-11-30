#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define TAM_PALAVRA 50
#define TAM_CLASSE  20
#define TAM_PT      200
#define TAM_LINHA   512
#define MAX_TOKENS  100

// Cada linha válida do dicionário vira uma struct Tradutor.
struct Tradutor
{
    char palavra_ingles[TAM_PALAVRA];
    char classe[TAM_CLASSE];
    char palavra_pt[TAM_PT];
};

// "Dicionário" na memória: um vetor de structs que cresce conforme necessário.
struct Dicionario
{
    struct Tradutor *itens;
    int quantidade;
    int capacidade;
    int max_palavras; // maior nº de palavras de uma entrada (ex.: "according to" = 2)
};

/* ---------- funções auxiliares ---------- */

// Remove espaços e quebras de linha do início e do fim (altera a string).
static char *aparar(char *s)
{
    while (isspace((unsigned char)*s)) s++;
    char *fim = s + strlen(s);
    while (fim > s && isspace((unsigned char)fim[-1])) fim--;
    *fim = '\0';
    return s;
}

static void minusculas(char *s)
{
    for (; *s; s++) *s = (char)tolower((unsigned char)*s);
}

static int contar_palavras(const char *s)
{
    int n = 0, dentro = 0;
    for (; *s; s++) {
        if (isspace((unsigned char)*s)) dentro = 0;
        else if (!dentro) { dentro = 1; n++; }
    }
    return n;
}

// Copia no máximo (tam - 1) caracteres e sempre termina com '\0'.
static void copiar(char *destino, const char *origem, size_t tam)
{
    strncpy(destino, origem, tam - 1);
    destino[tam - 1] = '\0';
}

/* ---------- leitura do dicionário ---------- */

// Tenta interpretar uma linha "palavra (classe) - traduções".
// Retorna 1 se deu certo, 0 se a linha deve ser ignorada
// (cabeçalho, linha de traços, letra solta, linha vazia...).
static int interpretar_linha(char *linha, struct Tradutor *t)
{
    char *abre = strchr(linha, '(');
    if (!abre) return 0;
    char *fecha = strchr(abre, ')');
    if (!fecha) return 0;
    char *traco = strchr(fecha, '-');
    if (!traco) return 0;

    *abre = '\0';
    *fecha = '\0';

    char *palavra = aparar(linha);
    char *classe = aparar(abre + 1);
    char *traducoes = aparar(traco + 1);

    if (*palavra == '\0' || *traducoes == '\0') return 0;

    minusculas(palavra);
    copiar(t->palavra_ingles, palavra, TAM_PALAVRA);
    copiar(t->classe, classe, TAM_CLASSE);
    copiar(t->palavra_pt, traducoes, TAM_PT);
    return 1;
}

static int carregar_dicionario(const char *caminho, struct Dicionario *d)
{
    FILE *arq = fopen(caminho, "r");
    if (arq == NULL) return 0;

    d->itens = NULL;
    d->quantidade = 0;
    d->capacidade = 0;
    d->max_palavras = 1;

    char linha[TAM_LINHA];
    while (fgets(linha, sizeof linha, arq)) {
        struct Tradutor t;
        if (!interpretar_linha(linha, &t)) continue;

        if (d->quantidade == d->capacidade) {
            d->capacidade = d->capacidade ? d->capacidade * 2 : 1024;
            struct Tradutor *novo = realloc(d->itens, d->capacidade * sizeof *novo);
            if (novo == NULL) {
                printf("Erro: sem memória.\n");
                free(d->itens);
                fclose(arq);
                return 0;
            }
            d->itens = novo;
        }
        d->itens[d->quantidade++] = t;

        int n = contar_palavras(t.palavra_ingles);
        if (n > d->max_palavras) d->max_palavras = n;
    }

    fclose(arq);
    return 1;
}

/* ---------- tradução ---------- */

// Procura a partir da posição 'inicio'. Retorna o índice ou -1.
// (Use em loop para pegar todas as entradas de uma mesma palavra.)
static int buscar(const struct Dicionario *d, const char *palavra, int inicio)
{
    for (int i = inicio; i < d->quantidade; i++)
        if (strcmp(d->itens[i].palavra_ingles, palavra) == 0)
            return i;
    return -1;
}

// Copia só a primeira tradução, parando em ',' ou ';' fora de parênteses.
static void primeira_traducao(const char *traducoes, char *saida, size_t tam)
{
    int profundidade = 0;
    size_t i = 0;
    for (; traducoes[i] && i < tam - 1; i++) {
        char c = traducoes[i];
        if (c == '(') profundidade++;
        else if (c == ')' && profundidade > 0) profundidade--;
        else if ((c == ',' || c == ';') && profundidade == 0) break;
        saida[i] = c;
    }
    saida[i] = '\0';
    char *limpa = aparar(saida);
    if (limpa != saida) memmove(saida, limpa, strlen(limpa) + 1);
}

// Traduz uma frase procurando primeiro as expressões mais longas
// (ex.: "according to") e depois as palavras soltas.
static void traduzir_texto(const struct Dicionario *d, const char *texto)
{
    char copia[TAM_LINHA];
    copiar(copia, texto, sizeof copia);

    // Separa a frase em palavras (letras, números, ' e -).
    char *tokens[MAX_TOKENS];
    int n = 0;
    char *p = copia;
    while (*p && n < MAX_TOKENS) {
        while (*p && !(isalnum((unsigned char)*p) || *p == '\'' || *p == '-')) p++;
        if (!*p) break;
        tokens[n++] = p;
        while (*p && (isalnum((unsigned char)*p) || *p == '\'' || *p == '-')) p++;
        if (*p) *p++ = '\0';
    }

    printf("Português:");
    int i = 0;
    while (i < n) {
        int achou = 0;
        int max = d->max_palavras < n - i ? d->max_palavras : n - i;

        for (int tamanho = max; tamanho >= 1 && !achou; tamanho--) {
            char trecho[TAM_PALAVRA * 2] = "";
            for (int j = 0; j < tamanho; j++) {
                if (j) strncat(trecho, " ", sizeof trecho - strlen(trecho) - 1);
                strncat(trecho, tokens[i + j], sizeof trecho - strlen(trecho) - 1);
            }
            minusculas(trecho);

            int idx = buscar(d, trecho, 0);
            if (idx >= 0) {
                char primeira[TAM_PT];
                primeira_traducao(d->itens[idx].palavra_pt, primeira, sizeof primeira);
                printf(" %s", primeira);
                i += tamanho;
                achou = 1;
            }
        }
        if (!achou) {
            printf(" [%s]", tokens[i]);
            i++;
        }
    }
    printf("\n");
}


int main(void)
{
    struct Dicionario dic;

    // Tenta o nome com acento e depois sem acento.
    if (!carregar_dicionario("dicionário.txt", &dic) &&
        !carregar_dicionario("dicionario.txt", &dic)) {
        printf("Erro ao abrir o arquivo (dicionário.txt / dicionario.txt).\n");
        return 1;
    }

    printf("%d palavras carregadas.\n", dic.quantidade);
    printf("Digite uma palavra ou frase em inglês. 'sair' encerra.\n\n");

    char entrada[TAM_LINHA];
    while (1) {
        printf("Inglês > ");
        if (!fgets(entrada, sizeof entrada, stdin)) break; // Ctrl+D
        char *texto = aparar(entrada);

        if (*texto == '\0') continue;

        char minuscula[TAM_LINHA];
        copiar(minuscula, texto, sizeof minuscula);
        minusculas(minuscula);
        if (strcmp(minuscula, "sair") == 0) break;

        // Primeiro tenta achar a entrada inteira (palavra ou expressão).
        int idx = buscar(&dic, minuscula, 0);
        if (idx >= 0) {
            while (idx >= 0) {
                printf("Português (%s): %s\n", dic.itens[idx].classe,
                       dic.itens[idx].palavra_pt);
                idx = buscar(&dic, minuscula, idx + 1);
            }
        } else if (contar_palavras(texto) > 1) {
            traduzir_texto(&dic, texto);
        } else {
            printf("Palavra não encontrada no dicionário.\n");
        }
        printf("\n");
    }

    free(dic.itens);
    return 0;
}
