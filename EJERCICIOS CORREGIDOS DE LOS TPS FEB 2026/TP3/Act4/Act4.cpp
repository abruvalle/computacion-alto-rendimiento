#include <stdio.h>
#include <omp.h>

// función f(x)
double f(double x) {
    return 4.0 / (1.0 + x*x);
}

int main() {

    long num_steps = 900000; // intervalos a usar para la integral
    double step = 1.0 / (double)num_steps; // tamaño del paso 

    printf("hilos,metodo,tiempo,pi\n");

    // MÉTODO SECUENCIAL  (1 solo hilo)
    double sum = 0.0; // variable para acumular 
    double start, end; // para medir tiempo

    start = omp_get_wtime();
    for(long i = 0 ; i < num_steps ; i++) {
        double x = (i + 0.5) * step; // punto medio de cada intervalo 
        sum += f(x);
    }
    end = omp_get_wtime();

    double pi = sum * step; // multiplico la suma por el tamaño del paso y obtengo asi la integral
    printf("1,Secuencial,%f,%f\n", end - start, pi);


    // VERSIONES PARALELAS
    for(int h = 1 ; h <= 4 ; h++) {

        omp_set_num_threads(h);  // ejecuto con 1,2,3,4 hilos


        // MÉTODO 1: REDUCTION
        sum = 0.0;
        start = omp_get_wtime();

        #pragma omp parallel for reduction(+:sum)
        for(long i = 0 ; i < num_steps ; i++) {
            double x = (i + 0.5) * step;
            sum += f(x);
        }

        end = omp_get_wtime();
        pi = sum * step;
        printf("%d,Reduction,%f,%f\n", h, end - start, pi);


        // MÉTODO 2: CRITICAL
        sum = 0.0;
        start = omp_get_wtime();

        #pragma omp parallel
        {
            #pragma omp for
            for(long i = 0 ; i < num_steps ; i++) {
                double x = (i + 0.5) * step;
                #pragma omp critical
                sum += f(x);
            }
        }

        end = omp_get_wtime();
        pi = sum * step;
        printf("%d,Critical,%f,%f\n", h, end - start, pi);


        // MÉTODO 3: ORDERED
        sum = 0.0;
        start = omp_get_wtime();

        #pragma omp parallel
        {
            #pragma omp for ordered
            for(long i = 0 ; i < num_steps ; i++) {
                double x = (i + 0.5) * step;
                double val = f(x);
                #pragma omp ordered
                sum += val;
            }
        }

        end = omp_get_wtime();
        pi = sum * step;
        printf("%d,Ordered,%f,%f\n", h, end - start, pi);
    }

    return 0;
}

