/*
Escribir un código en pararelo que utilice MPI para calcular el valor de PI por integración simple. 
Partiendo de que: arctan(1)=PI/4. Es posible calcular el valor de PI integrando la función f(x)=(d/dx)(arctan(x))=1/(1+X^2) entre 0 <= x <= 1
*/


#include <mpi.h>
#include <iostream>
#include <cmath>

using namespace std;

int main(int argc, char** argv) {

    int rank, size;
    const long N = 1000000;   // cantidad total de subintervalos para la integración
    double h = 1.0 / N;      // ancho de cada subintervalo (ancho de cada rectángulo para la integración) es 1/N ya que el intervalo va de 0 a 1 [0,1]

    double suma_local = 0.0; // acumulador local de la suma (por proceso)
    double suma_total = 0.0; // variable donde se almacenará la suma global (en el proceso 0 tras reducción)

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // Distribución estática del trabajo
    long chunk = N / size; // calcula cuantos subintervalos recibe cada proceso 
    long inicio = rank * chunk; // define desde qué indice de subintervalo empieza a trabajar cada proceso 
    long fin; // declaro la variable fin

    // El último proceso toma los intervalos restantes
    // porque puede haber subintervalos sobrantes (resto) si N no es divisible por size 
    if (rank == size - 1)  // si es el ultimo proceso 
        fin = N; // su fin es N, para contemplar el sobrante de la division
    else // si es cualquier otro de los procesos menos el ultimo
        fin = inicio + chunk; // empieza en su indice de inicio y termina en inicio+chunk 

    // Integración numérica (regla del rectángulo)
    for (long i = inicio; i < fin; i++) { // recorre los intervalos i (rectángulos bajo la curva) que le corresponden a ESTE proceso
        double x = i * h; // posición en el eje X del rectángulo n°i
        suma_local += 1.0 / (1.0 + x * x); // calculo y sumo las alturas del rectángulo
    }

    suma_local *= h;  // multiplico altura * base (ancho h), para obtener asi el area total del rectangulo 

    // Reducimos todas las sumas locales al proceso 0
    MPI_Reduce(&suma_local, &suma_total, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        double pi = 4.0 * suma_total; // IMPORTANTE multiplico el valor final de suma_total por 4, para obtener así el valor de pi
        cout << "Valor aproximado de PI: " << pi << endl;
    }

    MPI_Finalize();
    return 0;
}
