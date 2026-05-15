// TP1 - Ejercicio 1: Medición de latencia y ancho de banda con MPI
#include <mpi.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip> // Para formato de impresión
using namespace std;

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank); // ID de proceso
    MPI_Comm_size(MPI_COMM_WORLD, &size); // N° total de procesos
    MPI_Status status;

    if (size != 2)
    {
        if (rank == 0) cerr << "Este programa requiere exactamente 2 procesos." << endl;
        MPI_Finalize();
        return 1;
    }

    int partner_rank = (rank + 1) % 2;

    // Tamaños de mensajes (bytes) - potencias de 10 como en tu código original
    vector<int> tamanios_mensajes;
    for (unsigned i = 1; i <= (1024 * 1024 * 10); i *= 10) // Hasta 10 MB para no saturar
    {
        tamanios_mensajes.push_back(i);
        if (rank == 0)
        {
            cout << "Tamaño de mensaje configurado: " << i << " bytes" << endl;
        }
    }

    int n_repeticiones = 50;
    if (rank == 0)
        cout << "\nMediciones con " << n_repeticiones << " repeticiones por tamaño:\n";

    // Reservo buffer máximo
    const int MAX_BUFFER = 1024 * 1024 * 10; // 10 MB
    char *mensaje = new char[MAX_BUFFER];

    // Archivo de salida solo en rank 0
    ofstream outfile;
    if (rank == 0)
    {
        outfile.open("resultados_ej1.csv");
        outfile << "n_bytes,tiempo_oneway_seg\n";
    }

    cout << fixed << setprecision(9);

    for (unsigned idx = 0; idx < tamanios_mensajes.size(); idx++)
    {
        int nbytes = tamanios_mensajes[idx];
        double total_rtt = 0.0;

        for (int rep = 0; rep < n_repeticiones; rep++)
        {
            MPI_Barrier(MPI_COMM_WORLD); // sincronización

            if (rank == 0)
            {
                double inicio = MPI_Wtime();
                MPI_Send(mensaje, nbytes, MPI_CHAR, partner_rank, 0, MPI_COMM_WORLD);
                double tiempo_recepcion;
                MPI_Recv(&tiempo_recepcion, 1, MPI_DOUBLE, partner_rank, 0, MPI_COMM_WORLD, &status);
                double fin = tiempo_recepcion;
                total_rtt += (fin - inicio);
            }
            else
            {
                MPI_Recv(mensaje, nbytes, MPI_CHAR, partner_rank, 0, MPI_COMM_WORLD, &status);
                double tiempo_fin = MPI_Wtime();
                MPI_Send(&tiempo_fin, 1, MPI_DOUBLE, partner_rank, 0, MPI_COMM_WORLD);
            }
        }

        if (rank == 0)
        {
            double promedio_rtt = total_rtt / n_repeticiones;
            double one_way = promedio_rtt; // Ya estamos midiendo solo ida
            outfile << nbytes << "," << one_way << "\n";
            cout << "Tamaño: " << nbytes << " bytes -> tiempo: " << one_way << " s\n";
        }
    }

    delete[] mensaje;
    if (rank == 0)
        outfile.close();

    MPI_Finalize();
    return 0;
}

