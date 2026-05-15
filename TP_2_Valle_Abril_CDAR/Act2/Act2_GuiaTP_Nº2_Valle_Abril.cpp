#include <iostream>
#include <vector>
#include <mpi.h>

using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    double valor_local = 0.0; // para almacenar el valor local del proceso
    double valor_max; // para almacenar el valor máximo global
    int rank_max_val = -1; 

    // asigno valores diferentes a cada proceso
    double values[] = {1.1, 1.15, 2.05, 1.01, 1.12};

    if (rank < size)  // comprueba si el rango del proceso es válido
    {
        valor_local = values[rank];
    }

    // reducción con estructura tipo árbol para encontrar el valor máximo
    for (int step = 1; step < size; step *= 2) {
        if (rank % (2 * step) == 0) {
            int partner = rank + step; // calcula el rango "par" para esta iteración
            if (partner < size) {
                double valor_Rpar; // para almacenar el valor del "par"
                MPI_Recv(&valor_Rpar, 1, MPI_DOUBLE, partner, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE); // recibe el valor del "par"
                valor_local = max(valor_local, valor_Rpar); // actualiza 'valor_local' si el valor del "par" es mayor
                if (valor_Rpar == valor_local) {
                    rank_max_val = partner; // actualiza el proceso que contiene el valor máximo
                }
            }
        } else // si el proceso no recibe datos:
        {
            int partner = rank - step; // calcula el rango del "hijo"
            if (partner >= 0) // comprueba que el hijo tenga un rango válido
            {
                MPI_Send(&valor_local, 1, MPI_DOUBLE, partner, 0, MPI_COMM_WORLD); // Envía el valor local al "hijo"
            }
        }
    }

    // el proceso raíz (rank 0) tiene el valor máximo global
    if (rank == 0) 
    {
        valor_max = valor_local;
    }

    // transmito el valor máximo global a todos los procesos
    MPI_Bcast(&valor_max, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    // transmite rank_max_val a todos los procesos
    MPI_Bcast(&rank_max_val, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if (rank == 0) 
    {
        cout << "El valor máximo global es " << valor_max << " y está en el proceso " << (rank_max_val == -1 ? 0 : rank_max_val) << endl;
    }

    MPI_Finalize();
    return 0;
}
