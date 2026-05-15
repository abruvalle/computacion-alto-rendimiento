#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {

    MPI_Init(&argc, &argv);

    // Obtengo rank y tamaño
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // Tamaño fijo de mensaje (1 MB)
    const unsigned long BYTES = 1024 * 1024;          // 1 MB
    const unsigned long NELEM = BYTES / sizeof(int);  // NELEM = n° elementos o cantidad de enteros

    // Buffers de envío / recepción
    int *buffer = (int*) malloc(NELEM * sizeof(int)); // mellec reserva un bloque de memoria en el heap
    for (unsigned long i = 0; i < NELEM; i++) buffer[i] = i;

    // Matriz de transferencia
    double **matriz = (double**) malloc(size * sizeof(double*));
    for (int i = 0; i < size; i++) {
        matriz[i] = (double*) malloc(size * sizeof(double));
        for (int j = 0; j < size; j++)
            matriz[i][j] = 0.0; // inicio la matriz en 0.0
    }

    // Medición entre todos los pares (i,j)
    for (int sender = 0; sender < size; sender++) {
        for (int receiver = 0; receiver < size; receiver++) {

            if (sender == receiver) continue; // evitar envío a si mismo 

            MPI_Barrier(MPI_COMM_WORLD); // sincronizo los procesos antes de medir el tiempo

            double tInicio = MPI_Wtime();

            if (rank == sender) {
                MPI_Send(buffer, NELEM, MPI_INT, receiver, 0, MPI_COMM_WORLD);
            }

            if (rank == receiver) {
                MPI_Recv(buffer, NELEM, MPI_INT, sender, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            }

            double tFin = MPI_Wtime();
            double tiempo = tFin - tInicio;

            if (rank == sender) {
                matriz[sender][receiver] = tiempo * 1000.0;   // ms
            }
        }
    }

    // Enviar todas las filas a rank 0
    if (rank != 0) {
        MPI_Send(matriz[rank], size, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD);
    } else {
        for (int i = 1; i < size; i++) {
            MPI_Recv(matriz[i], size, MPI_DOUBLE, i, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
    }

    // Mostrar matriz en rank 0
    if (rank == 0) {
        printf("\nMatriz de Transferencia (ms) usando mensajes de 1 MB:\n\n");
        for (int i = 0; i < size; i++) {
            for (int j = 0; j < size; j++) {
                printf("%10.4f ", matriz[i][j]);
            }
            printf("\n");
        }
    }

    free(buffer);
    for (int i = 0; i < size; i++) free(matriz[i]);
    free(matriz);

    MPI_Finalize();
    return 0;
}

