#include <iostream>
#include <vector>
#include <mpi.h>
using namespace std; 

/*
void concatenar_buffer_mpi(int* sendBuffer, int sendCount, int* recvBuffer, int* displacements, int root, MPI_Comm comm)
    - sendBUffer: puntero a la matriz de datos que va a enviar el proceso actual
    - sendCount: cantidad de elementos en sendBuffer
    - recvBuffer: puntero a la matriz donde se van a almacenar los datos recolectados en el proceso raíz
    - displacements: puntero al arreglo que almacena los desplazamientos para la concatenación
    - root: proceso raíz al cual se envían los datos recolectados
*/
void concatenar_buffer_mpi(int* sendBuffer, int sendCount, int* recvBuffer, int* displacements, int root, MPI_Comm comm);

int main(int argc, char** argv) 
{
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int sendCount = rank + 1; // cantidad de elementos a enviar
    int root = 0; // proceso raíz

    // defino los desplazamientos para cada proceso
    vector<int> displacements(size);
    int displacement = 0;
    for (int i = 0; i < size; i++) 
    {
        displacements[i] = displacement;
        displacement += i + 1;
    }

    int totalSize = displacement; // tamaño total del buffer de recepción
    vector<int> sendBuffer(sendCount);
    for (int i = 0; i < sendCount; i++) 
    {
        sendBuffer[i] = rank * 10 + i;
    }

    vector<int> recvBuffer(totalSize);

    // concateno los datos 
    concatenar_buffer_mpi(sendBuffer.data(), sendCount, recvBuffer.data(), displacements.data(), root, MPI_COMM_WORLD);

    if (rank == root) 
    {
        cout << endl << "Resultado de la concatenación:" << endl;
        for (int i = 0; i < totalSize; i++) 
        {
            cout << recvBuffer[i] << " ";
        }
        cout << endl;
    }

    MPI_Finalize();
    return 0;
}


void concatenar_buffer_mpi(int* sendBuffer, int sendCount, int* recvBuffer, int* displacements, int root, MPI_Comm comm) 
{
    int rank, size;
    MPI_Comm_rank(comm, &rank);
    MPI_Comm_size(comm, &size);

    // imprimo la información de cada proceso para poder verificar la correcta concatenación
    
    for (int i = 0; i < size; i++) 
    {
        MPI_Barrier(comm);
        if (rank == i) {
            cout << "Proceso " << rank << ": ";
            for (int j = 0; j < sendCount; j++) 
            {
                cout << sendBuffer[j] << " ";
            }
            cout << endl;
        }
    }
    
    if (rank != root) // envío datos desde cada proceso al proceso raíz
    {
        MPI_Send(sendBuffer, sendCount, MPI_INT, root, 0, comm);
    } 
    else // el proceso raíz recopila los datos enviados
    {
        for (int i = 0; i < size; i++) 
        {
            if (i != root) 
            {
                MPI_Recv(&recvBuffer[displacements[i]], displacements[i + 1] - displacements[i], MPI_INT, i, 0, comm, MPI_STATUS_IGNORE);
            } 
            else 
            {
                // copio los datos locales del proceso raíz
                for (int j = 0; j < sendCount; j++) 
                {
                    recvBuffer[displacements[i] + j] = sendBuffer[j];
                }
            }
        }
    }
}
