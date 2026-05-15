#include <stdio.h>
#include <mpi.h>
#include <iostream>
#include <vector>
#include <cmath>

using namespace std;

int main(int argc, char **argv) {
    
    // Redirijo la salida al archivo salida.txt
    freopen("salida.txt", "w", stdout);
    
    int rank, size;
    int mtag = 0;
    int max = 28;  // 2^28 * 4 bytes = 1 GB
    double tiempo;
    
    MPI_Init(&argc, &argv);
    MPI_Status status;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    if (size != 2) {
    if (rank == 0) {
        std::cerr << "Este programa requiere exactamente 2 procesos MPI.\n";
    }
    MPI_Finalize();
    return 1;
    }

    vector<int> buffer;
    double tInicio, tFin;

    
    if(rank == 0)
        printf("Tiempo,Tamanio (bytes)\n");

    for (int repeticion = 0 ; repeticion < 10 ; repeticion++) {
        for(int i = 0; i <= max; i++) {

            // Calculo tamanio en elementos (enteros)
            unsigned long num_elementos = pow(2, i);
            buffer.resize(num_elementos);

            // Cargo datos ficticios
            for(unsigned long j = 0; j < num_elementos; j++) {
                buffer[j] = j;
            }

            // Calculo el tamanio real en bytes
            unsigned long tamanio_bytes = num_elementos * sizeof(int);
            
            if(rank == 0) {
                MPI_Barrier(MPI_COMM_WORLD);
                tInicio = MPI_Wtime();
                MPI_Send(&buffer[0], num_elementos, MPI_INT, 1, mtag, MPI_COMM_WORLD);
                MPI_Recv(&tFin, 1, MPI_DOUBLE, 1, 0, MPI_COMM_WORLD, &status);
                tiempo = tFin - tInicio;
                printf("%f,%lu\n", tiempo, tamanio_bytes);
            }
            else if (rank == 1) {
                MPI_Barrier(MPI_COMM_WORLD);
                MPI_Recv(&buffer[0], num_elementos, MPI_INT, 0, mtag, MPI_COMM_WORLD, &status);
                tFin = MPI_Wtime();
                MPI_Send(&tFin, 1, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD);
            }
        }
    }

    MPI_Finalize();
    return 0;
}


