/* Escribir un programa empleando |, que efectúe las siguientes operaciones matemáticas:
[D] = [A] * [B]
[E] = [D] + [C]
Siendo [A] una matriz densa, [B] es una matriz triangular inferior y [C] es una matriz densa. Todas de (n x n) elementos.
Paralelizar con OpenMP tanto la inicialización (llenado) de las matrices como el resto de las operaciones.
Calcular el speedup y eficiencias para las diferentes operaciones (llenado, multiplicación y suma). Utilizar dos tamaños de matrices y diferentes esquemas de distribución de carga (static y dynamic). Describa qué variables serán compartidas y cuáles privadas
*/

/*
Variables shared:
- A, B, C, D, E (memoria compartida entre hilos)
- N (solo lectura)

Variables private:
- i, j, k (índices de los bucles)
- t0, t1 (variables locales de tiempo)
*/


#include <omp.h>
#include <iostream>

using namespace std;

// defino 2 tamaños de matrices 
#define N1 500
#define N2 1000

// ======================
// Reserva y liberación de memoria 
// ======================

// funcion para la creacion de una matriz dinamica N*N
double** reservar(int N){
    double** M = new double*[N];
    for(int i = 0; i < N; i++)
        M[i] = new double[N];
    return M;
}

// funcion para liberar la memoria guardada para la matriz 
void liberar(double** M, int N){
    for(int i = 0; i < N; i++)
        delete[] M[i];
    delete[] M;
}

// ======================
// Llenado
// ======================

void llenar_secuencial(double** A, double** B, double** C, int N){
    for(int i = 0; i < N; i++){  // recorro todas las filas
        for(int j = 0; j < N; j++){ // para cada fila, recorro todas las columnas
            A[i][j] = 1.0; // matriz densa 
            B[i][j] = (i >= j) ? 1.0 : 0.0;  // triangular inferior. Si condicion = TRUE, entonces llenar la posición con 1.0, sino, con 0.0
            C[i][j] = 1.0; // matriz densa 
        }
    }
}

void llenar_paralelo(double** A, double** B, double** C, int N, omp_sched_t sched){
  
    omp_set_schedule(sched, 0); // se utiliza el tipo de esquema de trabajo que se le indique al pasar los parámetros de la funcion

    #pragma omp parallel for schedule(runtime) // runtime decide como repartir el trabajo en tiempo de ejecución
//    #pragma omp parallel for schedule(runtime) \ default(none) \ shared(A,B,C,N) \ private(i,j)

    for(int i = 0; i < N; i++){
        for(int j = 0; j < N; j++){
            A[i][j] = 1.0;
            B[i][j] = (i >= j) ? 1.0 : 0.0;
            C[i][j] = 1.0;
        }
    }
}

// ======================
// Multiplicación 
// ======================

void mult_secuencial(double** A, double** B, double** D, int N){
    for(int i = 0; i < N; i++){ // recorro filas de D
        for(int j = 0; j < N; j++){ // recorro columnas de D
            D[i][j] = 0.0; // en primer lugar inicializo la matriz D en 0 en todas sus posiciones
            for(int k = j; k < N; k++){ 
                D[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

void mult_paralelo(double** A, double** B, double** D, int N, omp_sched_t sched){
    omp_set_schedule(sched, 0);

    #pragma omp parallel for schedule(runtime)
    //#pragma omp parallel for schedule(runtime) \ default(none) \ shared(A,B,D,N) \ private(i,j,k)

    for(int i = 0; i < N; i++){ // loop i paralelizado
        for(int j = 0; j < N; j++){ // loop j no paralelizado
            D[i][j] = 0.0;
            for(int k = j; k < N; k++){ // loop de k no paralelizado
                D[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

// ======================
// Suma
// ======================

void suma_secuencial(double** C, double** D, double** E, int N){
    for(int i = 0; i < N; i++)
        for(int j = 0; j < N; j++)
            E[i][j] = C[i][j] + D[i][j]; // sumo elemento a elemento 
}

void suma_paralelo(double** C, double** D, double** E, int N, omp_sched_t sched){
    omp_set_schedule(sched, 0);

    #pragma omp parallel for schedule(runtime)
    //#pragma omp parallel for schedule(runtime) \ default(none) \ shared(C,D,E,N) \ private(i,j)

    for(int i = 0; i < N; i++) // loop i paralelizado
        for(int j = 0; j < N; j++) // loop j no paralelizado (secuencial)
            E[i][j] = C[i][j] + D[i][j]; // sumo elemento a elemento
}

// ======================
// MAIN
// ======================

int main(){

    int hilos = 4; // uso 4 threads
    omp_set_num_threads(hilos);

    int tamanios[2] = {N1, N2}; // tamaños de las matrices definidos inicialmente
    omp_sched_t schedules[2] = {omp_sched_static, omp_sched_dynamic}; // esquemas de trabajo a comparar
    string nombres[2] = {"static", "dynamic"}; // nombres de cada esquema para imprimir

    for(int t = 0; t < 2; t++){ // ejecuto todo lo que esta dentro de este loop para cada tamaño de matriz 

        int N = tamanios[t];
        cout << "\n========== TAMANIO " << N << " ==========\n";

        // reservo memoria para las matrices con la funcion reservar 
        double **A = reservar(N);
        double **B = reservar(N);
        double **C = reservar(N);
        double **D = reservar(N);
        double **E = reservar(N);

        double t0, t1; // variables para medicion de tiempo

        // ================= SECUENCIAL =================

        t0 = omp_get_wtime(); // guardo tiempo inicial
        llenar_secuencial(A,B,C,N); // ejecuto funcion
        t1 = omp_get_wtime(); // guardo tiempo final
        double T1_llenado = t1 - t0; // calculo duracion de la ejecucion secuencial para el llenado

        t0 = omp_get_wtime();
        mult_secuencial(A,B,D,N);
        t1 = omp_get_wtime();
        double T1_mult = t1 - t0;

        t0 = omp_get_wtime();
        suma_secuencial(C,D,E,N);
        t1 = omp_get_wtime();
        double T1_suma = t1 - t0;

        // ================= PARALELO =================

        for(int s = 0; s < 2; s++){ // para cada tamaño de matriz, pruebo cada tipo de schedule (static y dynamic)

            cout << "\n--- schedule(" << nombres[s] << ") ---\n";

            t0 = omp_get_wtime();
            llenar_paralelo(A,B,C,N,schedules[s]);
            t1 = omp_get_wtime();
            double Tp_llenado = t1 - t0; // tiempo paralelo del llenado

            t0 = omp_get_wtime();
            mult_paralelo(A,B,D,N,schedules[s]);
            t1 = omp_get_wtime();
            double Tp_mult = t1 - t0; // tiempo paralelo de la multiplicacion

            t0 = omp_get_wtime();
            suma_paralelo(C,D,E,N,schedules[s]);
            t1 = omp_get_wtime();
            double Tp_suma = t1 - t0; // tiempo paralelo de la suma

            // calculo de speedup 
            double S_llenado = T1_llenado / Tp_llenado;
            double S_mult = T1_mult / Tp_mult;
            double S_suma = T1_suma / Tp_suma;

            cout << "Speedup llenado: " << S_llenado << endl;
            cout << "Eficiencia llenado: " << S_llenado / hilos << endl;

            cout << "Speedup multiplicacion: " << S_mult << endl;
            cout << "Eficiencia multiplicacion: " << S_mult / hilos << endl;

            cout << "Speedup suma: " << S_suma << endl;
            cout << "Eficiencia suma: " << S_suma / hilos << endl;
        }

        // libero memoria
        liberar(A,N); liberar(B,N); liberar(C,N);
        liberar(D,N); liberar(E,N);
    }

    return 0;
}

