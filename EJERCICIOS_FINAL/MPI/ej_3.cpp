/*
Implementar un código en C++ empleando comunicaciones punto a punto de MPI para realizar una operación equivalente a la obtenida con la función all-gatherv()-
Luego utilizar la funcion colectiva vectorizada all-gatherv() para el mismo fin.
*/

// IMPLEMENTACIÓN PUNTO A PUNTO 
#include <mpi.h>
#include <iostream>
#include <vector>
using namespace std;

int main(int argc, char** argv) {

    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // Cada proceso envía un bloque de tamaño distinto
    int sendcount = rank + 1; // cada proceso envia un bloque de tamaño de su rank + 1 , x ej P0 -> 1 dato, P1 -> 2 datos, P2 -> 3 datos,P3 -> 4 datos
    vector<int> sendbuf(sendcount); // reservo un vector con sendcount elementos para enviar 
    for (int i = 0; i < sendcount; i++) // bucle for: inicializa cada elemento de sendbuf con un valor único por proceso, para poder verificar luego la concatenación
        sendbuf[i] = rank * 10 + i; // PO:[0], P1:[10,11],P2:[20,21,22], P3:[30,31,32,33]

    // Arreglos recvcounts y displs
    vector<int> recvcounts(size); // indica cuantos datos envía cada proceso
    vector<int> displs(size); // indica la posicion donde empieza el bloque de datos de cada proceso en el buffer final
    int totalSize = 0; // suma acumulativa de los datos enviados por los procesos -> al final del bucle for, totalSize será el tamaño total del buffer de recepción (recvbuff)
    for (int i = 0; i < size; i++) {  // itero sobre todos los procesos i (desde 0 a size-1)
        recvcounts[i] = i + 1;      // cada proceso envía i+1 elementos
        displs[i] = totalSize;      // posición de inicio en buffer final
        totalSize += recvcounts[i]; // sumamos la cant de datos del proceso i a totalSize para calcular el desplazamiento del siguiente proceso
    }

    vector<int> recvbuf(totalSize); // reservo un vector de tamaño totalSize calculado en el for previo 
    MPI_Status status; // estructura que almacena informacioon sobre los tamaños recibidos (q proceso envió el mensaje, que tag tenia, etc.)

    // --- Imprimir info de cada proceso antes de enviar ---
    if (rank == 0) {cout << endl;} 
    for (int i = 0; i < size; i++) {
        MPI_Barrier(MPI_COMM_WORLD); // sincronizamos para que salga ordenado
        if (rank == i) {
            cout << "Proceso " << rank << " va a enviar: ";
            for (int j = 0; j < sendcount; j++)
                cout << sendbuf[j] << " ";
            cout << "| cantidad de datos: " << sendcount
                 << " | posición en buffer final: " << displs[rank] << endl;
        }
    }

    // Bucle para enviar y recibir bloques
    for (int i = 0; i < size; i++) { // recorre todos los procesos del 0 al size-1
        if (rank == i) { // en cada iteracion, el proceso i será el emisor que envia sus datos y los demás procesos lo reciben
            // copiar su propio bloque de datos en el buffer final en la posicion correcta [displs[i]]
            for (int j = 0; j < sendcount; j++)
                recvbuf[displs[i] + j] = sendbuf[j];

            // enviar su bloque a todos los demás
            for (int dest = 0; dest < size; dest++) {
                if (dest != rank)
                    MPI_Send(sendbuf.data(), sendcount, MPI_INT, dest, 0, MPI_COMM_WORLD);
            }
        }
        else {
            // recibir el bloque del proceso i
            MPI_Recv(recvbuf.data() + displs[i], recvcounts[i], MPI_INT, i, 0, MPI_COMM_WORLD, &status);
        }
    }

    MPI_Barrier(MPI_COMM_WORLD); // sincronizo para que salga ordenado
    // Mostrar resultado final en cada proceso
    if (rank == 0) {cout << endl;}
    cout << "Punto a punto - Proceso " << rank << " tiene el buffer final completo: ";
    for (int i = 0; i < totalSize; i++)
        cout << recvbuf[i] << " ";
    cout << endl;

    // ----------------------------
    // Concatenación usando MPI_Allgatherv
    // ----------------------------
    vector<int> recvbuf_allgatherv(totalSize); // buffer final que contiene la concatenación completa con allgatherv

    MPI_Allgatherv(sendbuf.data(), sendcount, MPI_INT, recvbuf_allgatherv.data(), recvcounts.data(), displs.data(), MPI_INT, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);
    if (rank == 0) {cout << endl;}
    cout << "MPI_Allgatherv - Proceso " << rank << " buffer final: ";
    for (int i = 0; i < totalSize; i++)
        cout << recvbuf_allgatherv[i] << " ";
    cout << endl;


    MPI_Finalize();
    return 0;
}

