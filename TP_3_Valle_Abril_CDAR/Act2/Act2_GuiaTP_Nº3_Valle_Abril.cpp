/*
2) Implementar una versión paralela del Teorema de los Números Primos para arquitecturas de memoria compartida empleando OpenMp.
    1. Describir cuales variables deben ser compartidas y cuales privadas.¿Por qué?
    2. Determinar el speedup para diferentes número de threads.
    3. Emplear diferentes esquemas de distribución de carga. Comparar rendimiento y escalabilidad.
*/


#include <omp.h>
#include <math.h>
#include <iostream>
#include <stdio.h>

using namespace std;

bool is_prime(int n) {
    int m = static_cast<int>(sqrt(n));
    for (int j = 2; j <= m; ++j) {
        if (n % j == 0) {
            return false; // 'n' no es un número primo
        }
    }
    return true; // 'n' es un número primo
}

int main(int argc, char **argv) {
    double tiempo_inic;
    int cant_primos = 0;
    int chunk, j;

    
    for (int num_hilos = 1; num_hilos <= 4; num_hilos++) // cantidad de hilos a utilizar en cada iteración
    {
        omp_set_num_threads(num_hilos);  

        cout << "_______________"<< endl;
        cout << "CON " << num_hilos << " HILOS" << endl;
        cout << "_______________" << endl << endl;    

        for (int i = 1000; i < 1000000; i*=10)  
        {
            cout << endl << "Chunk: " << i << endl;
            chunk = i;

            tiempo_inic = omp_get_wtime();

            for (j = 0; j < 10000000; j++) {
                if (is_prime(j)) {
                    cant_primos++;
                }
            }

            cant_primos = 0;
            tiempo_inic = omp_get_wtime();

            #pragma omp parallel for schedule(static, chunk) default(none) shared(chunk) private(j) reduction(+: cant_primos)
            for (j = 0; j < 10000000; j++) 
            {
                if (is_prime(j)) 
                {
                    cant_primos++;
                }
            }

            double tiempo_estatico = omp_get_wtime() - tiempo_inic;
            cout << "Cantidad de n° primos con " << num_hilos << " hilos. ESTÁTICO: " << cant_primos << ". Tiempo: " << tiempo_estatico << " segundos" << endl;

            cant_primos = 0;

            tiempo_inic = omp_get_wtime();

            #pragma omp parallel for schedule(dynamic, chunk) default(none) shared(chunk) private(j) reduction(+: cant_primos)
            for (j = 0; j < 10000000; j++) 
            {
                if (is_prime(j)) 
                {
                    cant_primos++;
                }
            }

            double tiempo_dinamico = omp_get_wtime() - tiempo_inic;
            cout << "Cantidad de n° primos con " << num_hilos << " hilos. DINÁMICO: " << cant_primos << ". Tiempo: " << tiempo_dinamico << " segundos" << endl; 

            cant_primos = 0;

        }
    }

    return 0;
}


