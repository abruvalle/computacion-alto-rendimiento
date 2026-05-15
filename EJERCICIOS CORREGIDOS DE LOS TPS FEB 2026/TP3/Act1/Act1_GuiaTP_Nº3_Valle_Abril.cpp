/*
    1) Implementar un código con OpenMP que realice la suma de todos los elemento de una matriz en paralelo.
        1. Probar con diferentes formas de acceso a las componentes de la matriz (por columna y por fila).
        2. Comparar tiempos absolutos y speedup en ambos casos.
        3. Discutir los resultados obtenidos.
*/

#include <stdio.h>
#include <omp.h>

int main() {

    static int matriz[1000][1000]; // static para que este en memoria global

    // Relleno la matriz con 1
    for(int i = 0 ; i < 1000 ; i++){
        for(int j = 0 ; j < 1000 ; j++){
            matriz[i][j] = 1;
        }
    }

    printf("hilos, acceso, tiempo\n");

    for(int h = 1 ; h <= 4 ; h++){   // loop hasta 4 hilos 
        omp_set_num_threads(h); // seteo el numero de hilos

        int i, j, suma; 
        double t0, t1; // tiempo inicio/fin


        // ACCESO POR FILAS
        suma = 0;
        t0 = omp_get_wtime(); // guardo el tiempo de inicio antes de la region paralela

        #pragma omp parallel for default(shared) private(i,j) reduction(+:suma) // i,j privadas ya que cada hilo tiene su propia copia
        for(i = 0 ; i < 1000 ; i++){ 
            for(j = 0 ; j < 1000 ; j++){
                suma += matriz[i][j]; // sumo la matriz recorriendola por filas
            }
        }

        t1 = omp_get_wtime();
        printf("%d,Filas,%f\n", h, t1 - t0);

        // ACCESO POR COLUMNAS
        suma = 0;
        t0 = omp_get_wtime();

        #pragma omp parallel for default(shared) private(i,j) reduction(+:suma)
        for(j = 0 ; j < 1000 ; j++){
            for(i = 0 ; i < 1000 ; i++){
                suma += matriz[i][j];
            }
        }

        t1 = omp_get_wtime();
        printf("%d,Columnas,%f\n", h, t1 - t0);
    }

    return 0;
}
