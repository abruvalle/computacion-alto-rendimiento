/*
El “ancho de banda de disección” de un cluster es la velocidad con la cual se transfieren datos simultáneamente desde n/2 
de los procesadores a los otros n/2 procesadores. Asumiendo que la red es switcheada y que todos los procesadores están
conectados al mismo switch, la velocidad de transferencia debería ser (n/2)*b , pero podría ser que el switch tenga una máxima tasa de transferencia interna.
Tomar un número creciente de n procesadores, dividirlos arbitrariamente por la mitad y medir el ancho de banda para esa partición.
Comprobar si el ancho de banda de disección crece linealmente con n, es decir, si existe algún límite interno para transferencia del switch.
*/

#include <iostream>
#include <ctime>
#include "mpi.h"

using namespace std;

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, size;

    MPI_Comm_rank(MPI_COMM_WORLD, &rank); 
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Status status;

    const int data_sizeMB = 200; // tamaño en mb de los datos que quiero transferir 
    const int data_size = data_sizeMB * 1024 * 1024; // convierto a bytes

    double* send_buffer = new double[data_size / sizeof(double)];
    double* recv_buffer = new double[data_size / sizeof(double)];

    // incializo el buffer con ceros para asegurar que los procesos tengan datos inciales
    if (rank == 0) {
        memset(send_buffer, 0, data_size); 
    }

    // sincronizo los procesos
    MPI_Barrier(MPI_COMM_WORLD);
    
    // para medir el tiempo de envío 
    double startTime = MPI_Wtime();

    // divido los procesadores en dos grupos (n/2 en cada grupo)
    int group_size = size / 2;
    int dest_rank = (rank + group_size) % size; // %size asegura que el rango de destino esté dentro del rango de procesadores 
    
    // envío y recepción de mensajes entre grupos
    if (rank < group_size) {
        MPI_Send(send_buffer, data_size / sizeof(double), MPI_DOUBLE, dest_rank, 0, MPI_COMM_WORLD);
    } else if (rank >= group_size) {
        MPI_Recv(recv_buffer, data_size / sizeof(double), MPI_DOUBLE, dest_rank, 0, MPI_COMM_WORLD, &status);
    }

    // medir el tiempo después de la transferencia
    double endTime = MPI_Wtime();
    double tiempo_transferencia = endTime - startTime;

    if (rank == 0) {
        cout << "Ancho de banda de disección: " << (data_size / tiempo_transferencia) / (1024 * 1024) << " MB/s" << endl;
    }

    // libero la memoria dinámica 
    delete[] send_buffer;
    delete[] recv_buffer;

    MPI_Finalize();

    return 0;
}
