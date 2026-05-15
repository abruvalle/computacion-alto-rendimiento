/*
4) Implementar la versión paralela del Teorema de los Números Primos con distribución de carga estática. Buscar los número primos hasta 1e7 
empleando las siguientes particiones {1e3,1e4,1e5,1e6,2e6}, empleando 5 nodos. Realizar un análisis del balance de carga en los procesadores.
Obtener las distribuciones por procesador de tiempo consumido en cálculo y en comunicación/sincronización para cada partición.
Graficar el tiempo consumido en función de la partición. ¿Qué conclusiones puede sacar de la gráfica?.
*/

#include <stdio.h>
#include <mpi.h>
#include <iostream>
#include <cmath>
#include <stdbool.h>


bool is_prime (int n);

int count_primes (double &computo_time, double &sync_time, double &comm_time,double &total_time, int max, int chunk);

using namespace std; 
int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int max = 10000000, primes = 0, chunk;
    double computo_time, sync_time, comm_time, total_time;
    double max_computo, max_sync, max_comm, max_total;

    int particiones[] = {1000, 10000, 100000, 1000000, 2000000}; // particiones {1e3,1e4,1e5,1e6,2e6}
    int numParticiones = sizeof(particiones) / sizeof(particiones[0]);

    for (int i = 0; i<numParticiones; ++i)
    {
        chunk = particiones[i];
        

        if (!rank) //si rank==0 
        {
            cout << endl<< "Chunk = " << chunk << endl;
        }
	MPI_Barrier(MPI_COMM_WORLD);
        primes = count_primes(computo_time, sync_time, comm_time, total_time,max, chunk);
	MPI_Barrier(MPI_COMM_WORLD);
        cout << rank << ": comp_time = " << computo_time << "\tsync_time: " << sync_time << "\tcomm_time: " << comm_time << "\ttotal_time: " << total_time <<endl;
	MPI_Reduce(&computo_time, &max_computo, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
	MPI_Reduce(&sync_time, &max_sync, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
	MPI_Reduce(&comm_time, &max_comm, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
	MPI_Reduce(&total_time, &max_total, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
        MPI_Barrier(MPI_COMM_WORLD);
    
         if (!rank)
         {
//             cout << "Cantidad total de números primos: "<< primes << endl << endl;
	   cout << ": max_comp_time = " << max_computo << "\tmax_sync: " << max_sync << "\tmax_comm: " << max_comm << "\tmax_total: " << max_total <<endl;
         }
 MPI_Barrier(MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}

/*
Función is_prime: para verificar si un n° es primo se lo divide por todos los números desde 2 hasta sqrt(n). Si no hay ningún divisor, entonces es primo.
*/
bool is_prime (int n)
{
    int m = sqrt(n);
    for (int j=2; j<=m; ++j)
    {
        if ( n%j == 0) 
        {
            return false; // -> 'n' no es un número primo
        } 
    } 
    return true; // 'n' sí es un numero primo
}

/*
Función count_primes: realiza la cuenta de números primos en el rango y mide el tiempo de cálculo y sincronización

Variables:
• computo_time: mide el tiempo que se tarda en verificar si un n° es primo o no. Es decir, mide el tiempo 
que toma la parte de cómputo de la tarea
• sync_time: mide el tiempo de sincronización
• comm_time: mide el tiempo de comunicación
• max: número máximo hasta el cual se contarán los numeros primos
• chunk: tamaño del subintervalo de números a procesar para cada proceso
*/
int count_primes(double &computo_time, double &sync_time, double &comm_time,double &total_time, int max, int chunk) 
{
    int rank, size;
    int primes = 0, primes_local = 0; //primes: recuento total de n° primos encontrados; primes_local:recuento local de n° primos en un proceso específico

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int n, inicio = rank * chunk, fin = 0;
    double start; //para medir el tiempo 
    computo_time = 0;
    sync_time = 0;
    comm_time = 0;
    int iteraciones = max / (chunk * size); // cantidad de iteraciones necesarias para procesar todos los números en el rango

    int i=0; 

    while (i < iteraciones) {
        fin = inicio + chunk; //final de intervalo de cada proceso 
        for (n = inicio; n < fin; ++n) 
        {

            start = MPI_Wtime(); //medición tiempo de cómputo
            if (is_prime(n))
            { 
                ++primes_local; //primes_local se incrementa si 'n' es un num primo
            }

            computo_time += MPI_Wtime() - start;
        }

        start = MPI_Wtime(); //medición tiempo sincro y comunicación
	MPI_Barrier(MPI_COMM_WORLD);
        sync_time += MPI_Wtime() - start;

        start = MPI_Wtime();
        MPI_Reduce(&primes_local, &primes, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);
        MPI_Barrier(MPI_COMM_WORLD);
        comm_time += MPI_Wtime() - start;


        inicio += size * chunk; // próximo inicio de intervalo
        ++i;
    }
    total_time = computo_time+sync_time+comm_time;
    return primes; //sólo el proceso 0 tendrá el resultado correcto de primes
}

