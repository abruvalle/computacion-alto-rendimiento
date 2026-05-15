/*
Escribir un código empleando MPI que dadas dos matrices A y B cuadradas, donde:
- A matriz triangular superior
- B matriz densa
Realizar su multiplicación: AB = A * B;
Describir claramente cómo obtener un correcto balance de carga entre los procesos intervenientes en la multiplicación.
Obtener speedup y eficiencia
*/

#include <mpi.h>
#include <cstdio> // permite usar printf

// esta funcion ejecuta todo el ejercicio para un tamaño de matriz N
// recibe: N (tamaño de matriz), rank (identificador del proceso) , size (cantidad total de procesos))
// la idea tras esta funcion es " con el mismo código, pruebo distintos tamaños de matrices"
void evaluarMatrices(int N, int rank, int size) { 

    // declaracion de punteros: se usan punteros dinámicos xq las matrices son grandes
    double *A = NULL;
    double *B = NULL;
    double *AB_local = NULL; // resultado parcial de cada proceso
    double *AB = NULL; // matriz resultado final (solo en rank 0)

    // Cada proceso guarda su resultado parcial
    AB_local = new double[N * N];  // cada proceso reserva memoria para una matriz completa (aunque cada proceso calcule solo algunas filas, reservamos N*N para simplificar índices y reducción con MPI)
    for (int i = 0; i < N * N; i++)
        AB_local[i] = 0.0;   // inicializamos toda la matriz en cero para que despues cada proceso escriba solo sus filas correspondientes y las demás queden en cero
                            // al sumar todo, se arma la matriz completa

    // Solo el proceso 0 inicializa las matrices A y B
    if (rank == 0) {  // reservamos memoria para A, B y AB
        A  = new double[N * N];
        B  = new double[N * N];
        AB = new double[N * N];  // solo rank 0 necesita AB entero

        for (int i = 0; i < N; i++) {   // recorro fila por fila y columna por columna
            for (int j = 0; j < N; j++) {
                B[i * N + j] = 1.0;           // matriz densa: todos los valores distintos de cero y no hay estructura especial
                if (j >= i) 
                    A[i * N + j] = 1.0;       // triangular superior: diagonal y arriba de la diagonal = 1 
                else  // j<i, debajo de la diagonal
                    A[i * N + j] = 0.0;  // debajo de la diagonal = 0
            }
        }
    }

    // Los demás procesos también reservan memoria --> en MPI cada proceso tiene su propia memoria, no comparten nada
    if (rank != 0) {
        A = new double[N * N];   // aunque no inicialicen A y B, necesitan espacio para recibirlas
        B = new double[N * N];
    }

    // Envío de matrices desde el proceso 0 a todos los procesos: todos los procesos reciben copias completas de A y B
    MPI_Bcast(A, N * N, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(B, N * N, MPI_DOUBLE, 0, MPI_COMM_WORLD); // los procesos necesitan B completa xq para calcular una sola fila del resultado necesitan multiplicar contra todas las filas de B

    // ================= TIEMPO PARALELO =================
    // MEDICION DEL TIEMPO PARALELO:
    MPI_Barrier(MPI_COMM_WORLD); // sincronizo todos los procesos, para que todos empiecen a medir al mismo tiempo
    double t_par_ini = MPI_Wtime(); // marca el inicio del tiempo paralelo (devuelve el tiempo actual del reloj del sistema en segundos)

    // CALCULO PARALELO: Distribución cíclica de filas
    for (int i = rank; i < N; i += size) { // distribuyo las filas de forma equilibrada
        for (int j = 0; j < N; j++) {  // j es el n° de columna del resultado AB
            double suma = 0.0;
            for (int k = i; k < N; k++) {   // optimización triangular
                suma += A[i * N + k] * B[k * N + j]; // multiplicacion fila de A por columna de B 
            }
            AB_local[i * N + j] = suma; // guardo solo lo que este proceso calculṕ, las demas posicionse quedan en 0
        }
    }

    // FIN DEL TIEMPO PARALELO
    MPI_Barrier(MPI_COMM_WORLD); // sincronización para que todos hayan terminado antes de medir el tiempo final
    double t_par_fin = MPI_Wtime(); // fin del tiempo paralelo (devuelve el tiempo actual del reloj del sistema en segundos)
    double tiempoLocal = t_par_fin - t_par_ini; // cantidad de tiempo que tardó este proceso

    // El tiempo paralelo real es el máximo (el programa termina cuando termina el proceso más lento)
    double tiempoParalelo = 0.0;
    MPI_Reduce(&tiempoLocal, &tiempoParalelo, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD); //combina los datos de todos los procesos en un solo proceso con la operacion MAX que devuelve el valor maximo de tiempo

    // Junto la matriz resultado
    MPI_Reduce(AB_local, AB, N * N, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD); // MPI_SUM para obtener la matriz a partir de la suma de la matriz AB local de cada proceso


    // ================= TIEMPO SECUENCIAL =================
    // esta parte ejecuta exactamente la misma multiplicación pero en forma secuencial (sin paralelismo) para poder calcular speedup 
    // SOLO UN PROCESO VA A EJECUTAR ESTA PARTE, NO TODOS
    double tiempoSecuencial = 0.0; // variable donde voy a guardar el tiempo final

    if (rank == 0) { // digo que el proceso 0 sea el que ejecuta esta parte secuencial; si sacara este if rank = 0 entonces todos los procesos ejecutarían esta versión secuencial
        double t_sec_ini = MPI_Wtime(); // se toma el tiempo actual del sistema

        for (int i = 0; i < N; i++) { // misma operación que en la parte paralela pero SIN REPARTIR FILAS como en paralelo
            for (int j = 0; j < N; j++) {
                double suma = 0.0;
                for (int k = i; k < N; k++) {
                    suma += A[i * N + k] * B[k * N + j];
                }
                AB[i * N + j] = suma; // guardo el resultado 
            }
        }

        double t_sec_fin = MPI_Wtime(); // final del tiempo secuencial 
        tiempoSecuencial = t_sec_fin - t_sec_ini; // calculo del tiempo total
    }

    // ================= SPEEDUP Y EFICIENCIA =================
    if (rank == 0) { // solo el proceso 0 imprime los resultados ya que es quien tiene el tiempoParalelo y el tiempoSecuencial
        double speedup = tiempoSecuencial / tiempoParalelo; 
        double eficiencia = speedup / size;

        printf("\nMatriz %dx%d\n", N, N); // imprimo el tamaño actual de la matriz
        printf("Procesos            : %d\n", size); // cantidad de procesos mpi usados
        printf("Tiempo secuencial   : %f s\n", tiempoSecuencial); // tiempo secuencial medido
        printf("Tiempo paralelo     : %f s\n", tiempoParalelo); // tiempo paralelo medido 
        printf("Speedup             : %f\n", speedup); // metricas de rendimiento: speedup y eficiencia 
        printf("Eficiencia          : %f\n", eficiencia);
        printf("-----------------------------------\n");
    }

    // libero la memoria reservada inicialmente 
    delete[] A;
    delete[] B;
    delete[] AB_local;
    if (rank == 0) delete[] AB; // xq solo el proceso 0 creó AB
}

int main(int argc, char **argv) {

    MPI_Init(&argc, &argv); // inicializo el entorno MPI

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    // cada proceso sabe quien es (rank) y sabe cuantos son (size), ejecuta el mismo código pero toma decisiones distintas usando rank

    int tamanos[2] = {500, 1000}; // creo un arreglo con dos valores de tamaño de matrices. esto permite probar escalabilidad y ver como cambian speedup y eficiencia al aumentar el tamaño de la matriz 

    for (int i = 0; i < 2; i++) {   // bucle que ejecuta el experimento con ambos tamaños de matriz 
        evaluarMatrices(tamanos[i], rank, size);
        MPI_Barrier(MPI_COMM_WORLD); // barrera de sincronización para asegurar que todos los procesos terminen completamente para cada tamaño de matriz 
    }

    MPI_Finalize(); // cierro el entorno MPI
    return 0;
}
