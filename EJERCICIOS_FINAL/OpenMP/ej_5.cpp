/*
Dado un programa en C++ que resuelve la ecuacion de Laplace 2D mediante un método numérico:
- Determinar las regiones a paralelizar y argumentar su elección.
- Describir qué variables serán compartidas y cuáles privadas.
- Calcular speedup y eficiencia para diferente número de hilos.
*/

#include <iostream>
#include <vector>
#include <cmath>
#include <omp.h>

using namespace std;

// ======================================================
// Función paralela que resuelve Laplace 2D
// ======================================================
double resolver_laplace(int N, int max_iter, double tol) {

    vector<vector<double>> phi(N, vector<double>(N, 0.0)); // matriz actual: estado actual de la solucion
    vector<vector<double>> phi_new(N, vector<double>(N, 0.0)); // matriz siguiente: nueva solucion en cada iteracion

    // Condición de contorno (borde) superior de la grilla 
    for (int j = 0; j < N; j++) {
        phi[0][j] = 100.0; // primera fila (borde) con sus elementos con valor de 100 
        phi_new[0][j] = 100.0;
    }

    double start = omp_get_wtime(); // tomo el tiempo inicial

    int iter = 0; // inicializo el contador de iteraciones (cada do-while es una iteración)
    double error; // variable que mide cuánto cambió la solución entre iteraciones -> fundamental para saber cuando detener el algoritmo

    do {  // uso do-while y no solo while xq quiero ejecutar al menos una iteración
        error = 0.0; // reinicio el error al comenzar cada iteracion ya q voy a buscar el máximo cambio en toda la girlla

        // ===============================
        // Región paralelizada principal
        // ===============================
        #pragma omp parallel for reduction(max:error) 
        for (int i = 1; i < N-1; i++) { // for paralelizado entre varios threads. Cada thread procesa un conjunto de filas
            for (int j = 1; j < N-1; j++) {

                phi_new[i][j] = 0.25 * (
                    phi[i+1][j] +
                    phi[i-1][j] +
                    phi[i][j+1] +
                    phi[i][j-1]
                );

                // fabs : valor absoluto 
                double diff = fabs(phi_new[i][j] - phi[i][j]); // calculo el cambio entre el valor obtenido en la iteración recien calculada (phi_new) y la iteracion anterior (phi)
                if (diff > error)
                    error = diff; 
            }
        }

        // Copia de la solución nueva en la solución actual (también es paralelizable)
        #pragma omp parallel for
        for (int i = 1; i < N-1; i++)
            for (int j = 1; j < N-1; j++)
                phi[i][j] = phi_new[i][j];

        iter++;

    } while (error > tol && iter < max_iter);

    double end = omp_get_wtime(); // obtengo el tiempo actual final

    return end - start; // devuelvo el tiempo que tardó el algoritmoe
}


// ======================================================
// MAIN
// ======================================================
int main() {

    // parámetros para resolver laplace
    int N = 800;        // tamaño de la grilla pequeño para pruebas (mientras mas grande mayor costo computacional)
    int max_iter = 10000;// maximo numero de iteraciones (evita loops infinitos)
    double tol = 1e-6; // 0.000001 tolerancia de convergencia 

    double T1 = 0.0;   // variable para almacenar el tiempo con 1 thread (secuencial)

    for (int threads = 1; threads <= 4; threads++) { //pruebo el algoritmo con 1, 2, 3, y 4 threads

        omp_set_num_threads(threads); // defino que cantidad de threads usar

        double Tp = resolver_laplace(N, max_iter, tol); // ejecuto el algoritmo y obtengo tiempo paralelo

        if (threads == 1) // en el caso de estar en thread = 1, guardo su tiempo total como T1 (tiempo secuencial) para luego calcular speedup
            T1 = Tp;

        // calculo speedup y eficiencia
        double speedup = T1 / Tp;
        double eficiencia = speedup / threads;

        cout << "Threads: " << threads << endl;
        cout << "Tiempo: " << Tp << " s" << endl;
        cout << "Speedup: " << speedup << endl;
        cout << "Eficiencia: " << eficiencia << endl;
        cout << "--------------------------\n";
    }

    return 0;
}
