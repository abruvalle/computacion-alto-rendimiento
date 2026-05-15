/*
Escribir un programa que dado el archivo homo_sapiens_chromosome_1.fasta, lo particione en n partes (donde n es el número total del procesadores), 
envíe cada una de esas porciones a los respectivos procesos y busque la cantidad de veces que aparece la base A (adenina), 
devolviendo al master la cantidad de veces que cada proceso contabilizó. Finalmente calcule el porcentaje de A en el cromosoma.
*/

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <mpi.h>

using namespace std;

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    const char* inputFileName = "homo_sapiens_chromosome_1.fasta";
    
    ifstream inputFile(inputFileName);
    vector<string> archi;
    string line;
    
    while (getline(inputFile, line)) 
    {
        archi.push_back(line);
    }

    long long totalCaracteres = 0;
    for (int i = 0; i < archi.size(); i++) 
    {
        totalCaracteres += archi[i].size();
    }

    int n = archi.size() / size; // tamaño de cada parte del archivo
    int startIndex, endIndex;

    if (rank == 0) 
    {
        startIndex = 0;
        endIndex = n;
    } else 
    {
        startIndex = rank * n;
        endIndex = (rank == size - 1) ? archi.size() : (startIndex + n);
    }

    vector <string> lineas(archi.begin() + startIndex, archi.begin() + endIndex);

    int a_cont = 0;
    for (const string& linea : lineas) 
    {
        for (char c : linea) 
        {
            if (c == 'A') 
            {
                a_cont++;
            }
        }
    }

    // comunico los resultados de los procesadores esclavos al procesador maestro
    if (rank == 0) 
    {
        vector<int> totalA_cont(size, 0);
        totalA_cont[0] = a_cont;
        for (int i = 1; i < size; i++) 
        {
            MPI_Recv(&totalA_cont[i], 1, MPI_INT, i, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }

        int totalA = 0;
        for (int a_cont : totalA_cont) 
        {
            totalA += a_cont;
        }

        double PorcentajeA = (static_cast<double>(totalA) / totalCaracteres) * 100.0;
        cout << endl << "Cantidad de líneas totales del archivo: " << archi.size() << endl;
        cout << "Porción para cada procesador n: " << n << " líneas" << endl;
        cout << "Tamaño total del archivo (caracteres): " << totalCaracteres << endl<< endl;

        for (int i = 0; i < size; i++) {
            cout << "Procesador " << i << ": Total de adenina: " << totalA_cont[i] << endl;
        }

        cout << endl <<  "Total de adenina en todo el archivo: " << totalA << endl;
        cout << "Porcentaje de adenina en el cromosoma: " << PorcentajeA << "%" << endl;
    } else 
    {
        MPI_Send(&a_cont, 1, MPI_INT, 0, 0, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    
    return 0;
}







