/*
Realizar un programa que multiplique una matriz triangular inferior (no multiplicar los 0) por una matriz densa. 
- Paralelizar con OpenMP tanto la inicialización (llenado) de las matrices como el producto.
- Calcular Speedup y Eficiencias, para estas dos regiones por separado.
- Utilizar 2 tamaños de matrices, por ejemplo N = 500x500 , 1000x1000, y diferentes esquemas de distribución de carga (static y dynamic)
- Describa qué variables serán compartidas y cuales privadas. 

OPERACIÓN A REALIZAR: [C] = [A] * [B] 

Variables shared:
- A, B, C, (memoria compartida entre hilos)
- N (solo lectura)

Variables private:
- i, j, k (índices de los bucles)
- t0, t1 (variables locales de tiempo)
*/


#include <omp.h>
#include <iostream>

using namespace std;

// defino los 2 tamaños de matrices a utilizar 
#define N1 500
#define N2 1000
int i, j, k; 

// funcion para crear la matriz dinamica N*N
double** reservar(int N){
    double** M = new double*[N];
    for(int i = 0; i < N; i++)
        M[i] = new double[N];
    return M;
}

// funcion para liberar la memoria guardada para las matrices
void liberar(double** M, int N){
    for(int i = 0; i < N; i++)
        delete[] M[i];
    delete[] M;
}


// LLENADO de matrices de forma secuecnial y paralela 

void llenar_secuencial(double** A, double** B, int N) {
    for(int i = 0; i < N; i++){  // recorro todas las filas
        for(int j = 0; j < N; j++){ // para cada fila, recorro todas las columnas
            A[i][j] = 1.0; // matriz densa A
            B[i][j] = (i >= j) ? 1.0 : 0.0;  // matriz B triangular inferior por ende si (i>=j) = TRUE, entonces lleno la posición con 1.0, sino, con 0.0
        }
    }
    
    for (int i=0; i<N; i++) {
	for (int j=0; j<N; j++){
	cout <<" Matriz B: "<< B[i][j];
	}
    }
    
}

void llenar_paralelo(double** A, double** B, int N, omp_sched_t sched){

    omp_set_schedule(sched, 0); // se utiliza el tipo de esquema de trabajo que se le indique al pasar los parámetros de la funcion

    #pragma omp parallel for schedule(runtime) default(shared) private(i,j)
    for(int i = 0; i < N; i++){
        for(int j = 0; j < N; j++){
            A[i][j] = 1.0;
            B[i][j] = (i >= j) ? 1.0 : 0.0;
        }
    }
}

// MULTIPLICACIÓN
void mult_secuencial(double** A, double** B, double** C, int N){
    for(int i = 0; i < N; i++){ // recorro filas de C que es donde voy a guardar la multiplicacion de A*B
        for(int j = 0; j < N; j++){ // recorro columnas de C
            C[i][j] = 0.0; // en primer lugar inicializo la matriz C en 0 en todas sus posiciones
            for(int k = j; k < N; k++){ 
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

void mult_paralelo(double** A, double** B, double** C, int N, omp_sched_t sched){
    omp_set_schedule(sched, 0);

    #pragma omp parallel for schedule(runtime) default(shared) private(i,j,k)
    for(int i = 0; i < N; i++){ // loop i paralelizado
        for(int j = 0; j < N; j++){ // loop j no paralelizado
            C[i][j] = 0.0;
            for(int k = j; k < N; k++){ // loop de k no paralelizado
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}



// MAIN
int main(){

    int hilos = 4; // tengo 4 threads disponibles en mi notebook
    omp_set_num_threads(hilos);

    int tamanios[2] = {N1, N2}; // tamaños de las matrices definidos al inicio del código 
    omp_sched_t schedules[2] = {omp_sched_static, omp_sched_dynamic}; // esquemas de trabajo a comparar
    string nombres[2] = {"static", "dynamic"}; 

    for(int t = 0; t < 2; t++){ // ejecuto todo lo que esta dentro de este loop para cada tamaño de matriz 

        int N = tamanios[t];
        cout << "\n TAMAÑO DE MATRIZ " << N << "\n";

        // reservo memoria para las matrices con la funcion reservar definida previamente
        double **A = reservar(N);
        double **B = reservar(N);
        double **C = reservar(N);

        double t0, t1; // variables para medicion de tiempo

        //  SECUENCIAL 
        t0 = omp_get_wtime(); // guardo tiempo inicial
        llenar_secuencial(A,B,N); // ejecuto funcion
        t1 = omp_get_wtime(); // guardo tiempo final
        double Ts_llenado = t1 - t0; // calculo duracion de la ejecucion secuencial para el llenado

        t0 = omp_get_wtime();
        mult_secuencial(A,B,C,N);
        t1 = omp_get_wtime();
        double Ts_mult = t1 - t0; // duracion de la ejecucion secuencial para la multiplicación


        // PARALELO 
        for(int s = 0; s < 2; s++){ // para cada tamaño de matriz, pruebo cada tipo de schedule (static y dynamic)

            cout << "\n- schedule(" << nombres[s] << ") \n";

            t0 = omp_get_wtime();
            llenar_paralelo(A,B,N,schedules[s]);
            t1 = omp_get_wtime();
            double Tp_llenado = t1 - t0; // tiempo paralelo del llenado

            t0 = omp_get_wtime();
            mult_paralelo(A,B,C,N,schedules[s]);
            t1 = omp_get_wtime();
            double Tp_mult = t1 - t0; // tiempo paralelo de la multiplicacion


            // calculo de speedup y eficiencia
            double S_llenado = Ts_llenado / Tp_llenado;
            double S_mult = Ts_mult / Tp_mult;

            cout << "Speedup llenado: " << S_llenado << endl;
            cout << "Eficiencia llenado: " << S_llenado / hilos << endl;

            cout << "Speedup multiplicacion: " << S_mult << endl;
            cout << "Eficiencia multiplicacion: " << S_mult / hilos << endl;

        }

        // libero memoria
        liberar(A,N); liberar(B,N); liberar(C,N);
    }

    return 0;
}

