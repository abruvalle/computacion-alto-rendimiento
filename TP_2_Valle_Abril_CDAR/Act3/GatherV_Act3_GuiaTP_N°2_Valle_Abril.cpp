#include <iostream>
#include <vector>
#include <mpi.h>
using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    vector<int> sendCount(size); // cantidad de elementos a enviar por cada proceso
    int totalSize = 0; // tamaño total del buffer de recepción
    vector<int> displacements(size); // desplazamientos para la concatenación
    vector<int> sendBuffer; // datos a enviar desde cada proceso
    vector<int> recvBuffer; // buffer de recepción en el proceso raíz

    // calculo la cantidad de elementos a enviar y los desplazamientos
    for (int i = 0; i < size; i++) 
    {
        sendCount[i] = i + 1;
        displacements[i] = totalSize;
        totalSize += sendCount[i];
    }

    // inicializo los buffers
    sendBuffer.resize(sendCount[rank]);
    recvBuffer.resize(totalSize);

    for (int i = 0; i < sendCount[rank]; i++) 
    {
        sendBuffer[i] = rank * 10 + i;
    }

    // imprimo la información de cada proceso antes de la concatenación
    for (int i = 0; i < size; i++) 
    {
        MPI_Barrier(MPI_COMM_WORLD);
        if (rank == i) 
        {
            cout << "Proceso " << rank << ": ";
            for (int j = 0; j < sendCount[rank]; j++) 
            {
                cout << sendBuffer[j] << " ";
            }
            cout << endl;
        }
    }

    // concatenación utilizando MPI_Gatherv
    MPI_Gatherv(sendBuffer.data(), sendCount[rank], MPI_INT, recvBuffer.data(), sendCount.data(), displacements.data(), MPI_INT, 0, MPI_COMM_WORLD);

    if (rank == 0) 
    {
        cout << endl << "Resultado de la concatenación" << endl;
        for (int i = 0; i < totalSize; i++) 
        {
            cout << recvBuffer[i] << " ";
        }
        cout << endl;
    }

    MPI_Finalize();
    return 0;
}
