/*
1) Escribir una rutina mybcast(...) con la misma signatura que MPI_Bcast(...) mediante el uso de send/receive, primero en forma secuencial y luego 
en forma de árbol. Comparar los tiempos en función del número de procesadores
*/

#include <mpi.h>
#include <iostream>
#include <vector>

void mybcast_secuencial(void *buffer, int count, MPI_Datatype datatype, int source, MPI_Comm communicator);
void mybcast_arbol(void *buffer, int count, MPI_Datatype datatype, int source, MPI_Comm communicator);

using namespace std; 
int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Status status;

    int sender = 0;
    MPI_Datatype datatype = MPI_DOUBLE;

    int n = 5000000; // cantidad de datos a enviar
    double* msj = new double[n]; // mensaje a enviar
    unsigned repeticiones = 3;


    double time_total = 0.0;
    double start_time, end_time;

    // -------- SECUENCIAL ----------
    if (rank==0) {cout<<"SECUENCIAL:"<<endl;}
    for (unsigned k = 0; k < repeticiones; ++k) 
    {
        MPI_Barrier(MPI_COMM_WORLD);
        if (rank == sender) 
        {
            start_time = MPI_Wtime();
        }

        mybcast_secuencial(msj, n, datatype, sender, MPI_COMM_WORLD);

        MPI_Barrier(MPI_COMM_WORLD);
        if (rank == sender) 
        {
            end_time = MPI_Wtime();
            time_total += end_time - start_time;
        }

        //calculo el promedio en cada repetición y muestro los resultados
        double time_average;
        MPI_Reduce(&time_total, &time_average, 1, MPI_DOUBLE, MPI_SUM, sender, MPI_COMM_WORLD);
        if(rank==sender)
        {
            time_average /=size;
            cout<<"- Secuencial:\t " << time_average << endl;
        }
    }

    // -------- ARBOL ----------
    // reinicio time_total
    time_total = 0.0;
    if (rank==0) {cout<<endl<<"ÁRBOL:"<<endl;}
    for (unsigned k = 0; k < repeticiones; ++k) 
    {
        MPI_Barrier(MPI_COMM_WORLD);
        if (rank == sender) 
        {
            start_time = MPI_Wtime();
        }

        mybcast_arbol(msj, n, datatype, sender, MPI_COMM_WORLD);

        MPI_Barrier(MPI_COMM_WORLD);
        if (rank == sender) 
        {
            end_time = MPI_Wtime();
            time_total += end_time - start_time;
        }

        double time_average;
        MPI_Reduce(&time_total, &time_average, 1, MPI_DOUBLE, MPI_SUM, sender, MPI_COMM_WORLD);
        if(rank==sender)
        {
            time_average /=size;
            cout<<"- Árbol:\t " << time_average << endl;
        }
    }

    // -------- MPI_Bcast ----------
    time_total = 0.0;
    if (rank==0) {cout<<endl<<"MPI_Bcast:"<<endl;}
    for (unsigned k = 0; k < repeticiones; ++k) 
    {
        //MPI_Bcast
        MPI_Barrier(MPI_COMM_WORLD);
        if (rank == sender) 
        {
            start_time = MPI_Wtime();
        }

        MPI_Bcast(msj, n, datatype, sender, MPI_COMM_WORLD);

        MPI_Barrier(MPI_COMM_WORLD);
        if (rank == sender) 
        {
            end_time = MPI_Wtime();
            time_total += end_time - start_time;
        }            

        double time_average;
        MPI_Reduce(&time_total, &time_average, 1, MPI_DOUBLE, MPI_SUM, sender, MPI_COMM_WORLD);
        if(rank==sender)
        {
            time_average /=size;
            cout<<"- MPI_Bcast:\t " << time_average << endl;
        }
    }

    MPI_Finalize();
    delete[] msj;
    return 0;
}

// Broadcast Secuencial: el rank 0 (proceso maestro) envía el mensaje secuencialmente a todos los procesos esclavos. 
void mybcast_secuencial (void *buffer, int count, MPI_Datatype datatype, int source, MPI_Comm communicator) // (address, length, type, source, communicator)
{ 
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Status status;

    if (rank == source) 
    {
        for (int i = 0; i < size; ++i) 
        {
            if (i != source) 
            {
                MPI_Send(buffer, count, datatype, i, 0, communicator);
            }
        }
    } else {
        MPI_Recv(buffer, count, datatype, source, 0, communicator, &status);
    }
}

// Broadcast Árbol: c/proceso que ya recibió el mensaje lo reenvía a otro que aún no lo haya recibido, teniendo en cuenta las recepciones en base al intervalo [n1,n2] y el valor de la mitad (middle) del mismo.
void mybcast_arbol (void *buffer, int count, MPI_Datatype datatype, int source, MPI_Comm communicator)
{
    int rank, size;
    MPI_Comm_rank(communicator, &rank);
    MPI_Comm_size(communicator, &size);
    MPI_Status status;

    int n1 = 0;
    int n2 = size; // n° de procesos totales
    int middle; 

    while ( (n2 - n1) != 1 )  //se detiene cuando hay un solo proceso entre los extremos del intervalo
    {
        middle = (n1 + n2) / 2; //en cada iteración del bucle se divide el intervalo a la mitad
        if (rank == n1)
        {
            MPI_Send (buffer, count, datatype, middle, 0, communicator);
        } 
        else if (rank == middle) //n1 envía al middle calculado
        {
            MPI_Recv(buffer, count, datatype, n1, 0, communicator, &status);
        }

        // recalculo los valores del intervalo en cada proceso 
        if (rank < middle)
        {
            n2 = middle;
        }
        else 
        {
            n1 = middle;
        }
    }
}

