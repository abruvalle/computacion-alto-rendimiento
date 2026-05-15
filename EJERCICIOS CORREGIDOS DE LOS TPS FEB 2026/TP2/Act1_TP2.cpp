#include <mpi.h>
#include <iostream>
using namespace std;

void mybcast_secuencial(void *buffer, int count, MPI_Datatype datatype, int source, MPI_Comm communicator);
void mybcast_arbol(void *buffer, int count, MPI_Datatype datatype, int source, MPI_Comm communicator);

int main(int argc, char **argv) {

    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD,&rank);
    MPI_Comm_size(MPI_COMM_WORLD,&size);

    int sender = 0; // root = 0 ; todos los broadcast van a partir del proceso 0
    int n = 5000000; // aproximadamente 40 MB
    double *msj = new double[n]; // reservo un vector de n doubles en memoria dinamica
    unsigned repeticiones = 5; // cada broadcast se mide 5 veces para luego obtener promedios

    double t_local, t_promedio;

    // SECUENCIAL 
    if(rank==0) cout << "SECUENCIAL:" << endl;

    for(unsigned k=0; k<repeticiones; k++)
    {
        t_local = 0; // reinicio el tiempo local

        double inicio = MPI_Wtime(); // tiempo inicial del proceso actual
        mybcast_secuencial(msj, n, MPI_DOUBLE, sender, MPI_COMM_WORLD); // ejecuto funcion secuencial
        t_local = MPI_Wtime() - inicio; // tiempo total que tardo este proceso 

        MPI_Reduce(&t_local, &t_promedio, 1, MPI_DOUBLE, MPI_SUM, sender, MPI_COMM_WORLD); // suma todos los t_local y deja el resultado acumulado en el root (sender=0)

        if(rank==sender) // root saca el promedio
            cout << " - Tiempo promedio secuencial = " << t_promedio/size << endl; 
    }

    MPI_Barrier(MPI_COMM_WORLD); // sincronizacion antes de seguir con arbol 


    // ARBOL
    if(rank==0) cout << "\nÁRBOL:" << endl;

    for(unsigned k=0; k<repeticiones; k++)
    {
        t_local = 0;

        double inicio = MPI_Wtime();
        mybcast_arbol(msj, n, MPI_DOUBLE, sender, MPI_COMM_WORLD); // llamo a la funcion para arbol
        t_local = MPI_Wtime() - inicio;

        MPI_Reduce(&t_local, &t_promedio, 1, MPI_DOUBLE, MPI_SUM, sender, MPI_COMM_WORLD);

        if(rank==sender)
            cout << " - Tiempo promedio árbol = " << t_promedio/size << endl;
    }

    MPI_Barrier(MPI_COMM_WORLD);


    // MPI_Bcast 
    if(rank==0) cout << "\nMPI_Bcast:" << endl;

    for(unsigned k=0; k<repeticiones; k++)
    {
        t_local = 0;

        double inicio = MPI_Wtime();
        MPI_Bcast(msj, n, MPI_DOUBLE, sender, MPI_COMM_WORLD); // ahora uso funcion MPI_Bcast de MPICH
        t_local = MPI_Wtime() - inicio;

        MPI_Reduce(&t_local, &t_promedio, 1, MPI_DOUBLE, MPI_SUM, sender, MPI_COMM_WORLD);

        if(rank==sender)
            cout << " - Tiempo promedio MPI_Bcast = " << t_promedio/size << endl;
    }

    MPI_Finalize();
    delete [] msj; // libero memoria dinamica 
    return 0;
}


// IMPLEMENTACIONES

// SECUENCIAL: root envía a todos uno por uno
void mybcast_secuencial(void *buffer, int count, MPI_Datatype datatype, int source, MPI_Comm communicator)
{
    int rank, size;
    MPI_Comm_rank(communicator,&rank);
    MPI_Comm_size(communicator,&size);

    MPI_Status status; // objeto que recibe informacion del MPI_Recv

    if(rank == source) // si rank=0
    {
        for(int i=0; i<size; i++) // envia el msj a cada proceso individualmente
        {
            if(i != source)
                MPI_Send(buffer, count, datatype, i, 0, communicator);
        }
    }
    else // sino, recibe
    {
        MPI_Recv(buffer, count, datatype, source, 0, communicator, &status);
    }
}


// ÁRBOL: (root = 0)
void mybcast_arbol(void *buffer, int count, MPI_Datatype datatype, int source, MPI_Comm communicator)
{
    int rank, size;
    MPI_Comm_rank(communicator,&rank);
    MPI_Comm_size(communicator,&size);

    int n1 = 0, n2 = size, middle; //n1 y n2: extremo inferior/superior ; middle: mitad del intervalo
    MPI_Status status;

    while( (n2 - n1) != 1 ) // mientras el intervalo tenga mas de un proceso
    {
        middle = (n1 + n2) / 2; // corto el rango a la mitad

        if(rank == n1) // el extremo inferior del rango envia al nodo del medio 
            MPI_Send(buffer, count, datatype, middle, 0, communicator);
        else if(rank == middle) // el proceso del medio recibe del extremo inferior
            MPI_Recv(buffer, count, datatype, MPI_ANY_SOURCE, 0, communicator, &status);

        if(rank < middle) n2 = middle; // actualiza los limites, si estoy en la mitad inferior el nuevo rango es [n1,middle) 
        else n1 = middle; // si estoy en la mitad superior el nuevo rango es [middle, n2)
    }
}

