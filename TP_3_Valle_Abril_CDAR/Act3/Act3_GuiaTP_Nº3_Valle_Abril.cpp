#include <iostream>
#include <omp.h>

using namespace std;

int main() {
    for (int size = 100; size <= 1000; size += 200) {
        double start_time = 0.0, end_time = 0.0, h1_end_time = 0.0;
        int i, j, k;

        // dimensiones de las matrices
        int n = size, m = size, l = size;

        // declaraciones de puntero a puntero para las matrices
        int **A = new int *[n];
        int **B = new int *[m];
        int **C = new int *[n];

        for (int i = 0; i < n; i++) {
            A[i] = new int[m]; // filas matriz A
            C[i] = new int[l]; // filas matriz C
        }

        for (int i = 0; i < m; i++) {
            B[i] = new int[l]; // filas matriz B
        }

        // inicializo la matriz A con 1
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < m; j++) {
                A[i][j] = 1;
            }
        }

        // inicializo matriz B con 1
        for (int i = 0; i < m; i++) {
            for (int j = 0; j < l; j++) {
                B[i][j] = 1;
            }
        }

        // multiplicación de matrices con distinta cantidad de hilos
        for (int num_threads = 1; num_threads <= 4; num_threads++) {
            omp_set_num_threads(num_threads);
            start_time = omp_get_wtime();

            #pragma omp parallel for shared(A,B,C,n,m,l) private(i,j,k)
            for (i = 0; i < n; i++) {
                for (j = 0; j < l; j++) {
                    for (k = 0; k < m; k++) {
                        C[i][j] += A[i][k] * B[k][j];
                    }
                }
            }

            end_time = omp_get_wtime();
            double parallel_time = end_time - start_time; // tiempo con el n° de hilos actual

            if (num_threads == 1) {
                h1_end_time = parallel_time;
            }

            cout << "Tamaño de matriz: " << n << " x " << m << endl;
            cout << "Tiempo con " << num_threads << " hilos: " << parallel_time << " segundos" << endl;

            double speedup = h1_end_time / parallel_time;
            double eficiencia = speedup / num_threads;

            cout << "Speedup para " << num_threads << " hilos: " << speedup << endl;
            cout << "Eficiencia para " << num_threads << " hilos: " << eficiencia << endl << endl;
        }

        // libero memoria
        for (int i = 0; i < n; i++) {
            delete[] A[i];
            delete[] C[i];
        }

        for (int i = 0; i < m; i++) {
            delete[] B[i];
        }
        delete[] A;
        delete[] B;
        delete[] C;
    }

    return 0;
}
