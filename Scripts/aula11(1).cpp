#include <iostream>
using namespace std;

const int NA = 12;
double A[NA] = {
    7.5, 6.0, 8.0, 9.5, 6.0, 7.0,
    4.5, 8.0, 6.0, 10.0, 5.5, 7.0
};

const int NB = 15;
double B[NB] = {
    12, 15, 11, 14, 13, 16, 12, 45,
    14, 13, 15, 12, 17, 14, 13
};

const int MAX = 100;

void copia(const double v[], double s[], int n);
void ordena(double s[], int n);
double mediana(const double v[], int n);

int main(){

    cout << "Mediana de A: "
         << mediana(A, NA) << endl;

    cout << "Mediana de B: "
         << mediana(B, NB) << endl;

    return 0;
}

void copia(const double v[], double s[], int n){
    for(int i = 0; i < n; i++){
        s[i] = v[i];
    }
}

void ordena(double s[], int n){

    for(int i = 0; i < n - 1; i++){

        for(int j = 0; j < n - 1 - i; j++){

            if(s[j] > s[j + 1]){
                double temp = s[j];

                s[j] = s[j + 1];
                s[j + 1] = temp;
            }
        }
    }
}

double mediana(const double v[], int n){

    if(n <= 0 || n > MAX){
        return -1.0;
    }

    double s[MAX];

    copia(v, s, n);

    ordena(s, n);

    if(n % 2 != 0){
        return s[n / 2];
    }

    return (s[n / 2 - 1] + s[n / 2]) / 2.0;
}
