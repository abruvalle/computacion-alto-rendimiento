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
    
    if (rank == 0) {
        ifstream inputFile(inputFileName);
        
        if (inputFile.is_open()) {
            cout << "Abierto" << endl;
        }
        
        long long totalCaracteres = 0;
        string line;
        vector<string> archivoData;
        
        while (getline(inputFile, line)) {
            archivoData.push_back(line);
            totalCaracteres += line.size();
        }
        
        int n = archivoData.size() / size;
        cout << "Tamaño total del archivo: " << totalCaracteres << " ; Porción para cada procesador n: " << n << endl;
        
        for (int dest = 1; dest < size; dest++) {
            int startIndex = dest * n;
            int endIndex = (dest == size - 1) ? archivoData.size() : (startIndex + n);
            
            int numLineas = endIndex - startIndex;
            
            MPI_Send(&numLineas, 1, MPI_INT, dest, 0, MPI_COMM_WORLD);
            
            for (int i = startIndex; i < endIndex; i++) {
                MPI_Send(archivoData[i].c_str(), archivoData[i].size(), MPI_CHAR, dest, 0, MPI_COMM_WORLD);
            }
        }
        
        int totalA = 0;
        for (int i = 0; i < n; i++) {
            string line = archivoData[i];
            int a_cont = 0;
            for (char c : line) {
                if (c == 'A') {
                    a_cont++;
                }
            }
            totalA += a_cont;
        }
        
        for (int esclavo = 1; esclavo < size; esclavo++) {
            int a_cont = 0;
            MPI_Recv(&a_cont, 1, MPI_INT, esclavo, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            totalA += a_cont;
            cout << "Procesador " << esclavo << ": Total de adenina: " << a_cont << endl;
        }
        
        double PorcentajeA = (static_cast<double>(totalA) / totalCaracteres) * 100.0;
        cout << "Total de adenina: " << totalA << endl;
        cout << "Porcentaje de adenina en el cromosoma: " << PorcentajeA << "%" << endl;
    } else {
        int numLineas;
        MPI_Recv(&numLineas, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        vector<char> buffer;
        
        for (int i = 0; i < numLineas; i++) {
            string line;
            MPI_Recv(&line[0], line.size(), MPI_CHAR, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            buffer.insert(buffer.end(), line.begin(), line.end());
        }
        
        int a_cont = 0;
        for (char c : buffer) {
            if (c == 'A') {
                a_cont++;
            }
        }
        
        MPI_Send(&a_cont, 1, MPI_INT, 0, 0, MPI_COMM_WORLD);
    }
    
    MPI_Finalize();
    
    return 0;
}
