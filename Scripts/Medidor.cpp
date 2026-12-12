
#include <iostream>
#include <cstdlib>
#include <ctime>

using namespace std;

// Nomes completos e matriculas dos membros:

// Metodo de troca
void troca(int v[], int i, int j) {
    int aux = v[i];
    v[i] = v[j];
    v[j] = aux;
}

// 1. Metodo Bolha
void bolha(int vetor[], int tamanho) {
    for (int i = 0; i < tamanho - 1; i++) {
        bool trocou = false;

        for (int j = 0; j < tamanho - 1 - i; j++) {
            if (vetor[j] > vetor[j + 1]) {
                troca(vetor, j, j + 1);
                trocou = true;
            }
        }

        if (!trocou) {
            break;
        }
    }
}

// 2. Ordenacao por Insercao
void insercao(int vetor[], int tamanho) {
    for (int i = 1; i < tamanho; i++) {
        int chave = vetor[i];
        int j = i - 1;

        while (j >= 0 && vetor[j] > chave) {
            vetor[j + 1] = vetor[j];
            j--;
        }

        vetor[j + 1] = chave;
    }
}

// 3. Gerar vetor
void gerarVetor(int v[], int n, int cenario) {
    for (int i = 0; i < n; i++) {
        if (cenario == 0) {
            v[i] = rand();
        } else if (cenario == 1) {
            v[i] = i + 1;
        } else {
            v[i] = n - i;
        }
    }
}

// 4. Copiar vetor
void copiarVetor(int origem[], int destino[], int n) {
    for (int i = 0; i < n; i++) {
        destino[i] = origem[i];
    }
}

// 5. Medir tempo de execucao
double medirTempo(int original[], int n, int metodo) {
    int copia[80000];
    double total = 0;

    for (int r = 0; r < 3; r++) {
        copiarVetor(original, copia, n);

        clock_t inicio = clock();

        if (metodo == 0) {
            bolha(copia, n);
        } else {
            insercao(copia, n);
        }

        clock_t fim = clock();

        total += double(fim - inicio) / CLOCKS_PER_SEC;

        // Confere a ordem fora do intervalo medido.
        for (int i = 1; i < n; i++) {
            if (copia[i - 1] > copia[i]) {
                cout << "Erro na ordenacao!" << endl;
                return -1;
            }
        }
    }

    return total / 3.0;
}

// 6. Funcao principal
int main() {
    srand(42);

    int original[80000];

    int tamanhos[] = {10000, 20000, 40000, 80000};

    cout << "Metodo | Cenario | N | Tempo medio (s)" << endl;

    for (int c = 0; c < 3; c++) {
        for (int t = 0; t < 4; t++) {
            int n = tamanhos[t];

            gerarVetor(original, n, c);

            for (int m = 0; m < 2; m++) {
                double media = medirTempo(original, n, m);

                if (m == 0)
                    cout << "Bolha";
                else
                    cout << "Insercao";

                cout << " | ";

                if (c == 0)
                    cout << "Aleatorio";
                else if (c == 1)
                    cout << "Ordenado";
                else
                    cout << "Inverso";

                cout << " | " << n << " | " << media << endl;
            }
        }
    }

    return 0;
}
