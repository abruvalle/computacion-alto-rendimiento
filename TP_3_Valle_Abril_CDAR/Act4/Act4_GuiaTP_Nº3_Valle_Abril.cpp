#include <iostream>
#include <omp.h>

// función a integrar
double f(double x) {
    return 4.0 / (1.0 + x * x);
}

using namespace std;
int main() {
    const int num_steps = 1000000; // pasos para la integración
    double step = 1.0 / num_steps;

    double h1_end_time_reduction = 0.0; // tiempo de ejecución en hilo 1 para reducción
    double h1_end_time_critical = 0.0; // tiempo de ejecución en hilo 1 para critical
    double h1_end_time_ordered = 0.0;  // tiempo de ejecución en hilo 1 para ordered

    for (int threads = 1; threads <= 4; ++threads) {
        cout << endl << "--------------------------------------------------- "<<endl;
        cout << "Utilizando " << threads << " hilos" << endl; 

        double start_time, end_time;
        double sum = 0.0;
        double pi;

        // reducción
        start_time = omp_get_wtime();
        #pragma omp parallel for reduction(+:sum) num_threads(threads)
        for (int i = 0; i < num_steps; ++i) 
        {
            double x = (i + 0.5) * step;
            sum += f(x);
        }
        pi = step * sum;
        end_time = omp_get_wtime();

        if (threads == 1) {
            h1_end_time_reduction = end_time - start_time;
        }

        double parallel_time = end_time - start_time;

        cout << endl << "Reducción - Resultado: " << pi << ", Tiempo: " << parallel_time << " segundos" << endl; 
        double speedup_reduction = h1_end_time_reduction / parallel_time;
        double eficiencia_reduction = speedup_reduction / threads;
        cout << "Speedup (Reducción): " << speedup_reduction << ", Eficiencia (Reducción): " << eficiencia_reduction << endl;

        // critical
        sum = 0.0;
        start_time = omp_get_wtime();
        #pragma omp parallel for num_threads(threads)
        for (int i = 0; i < num_steps; ++i) 
        {
            double x = (i + 0.5) * step;
            double local_sum = f(x);
            #pragma omp critical
            sum += local_sum;
        }
        pi = step * sum;
        end_time = omp_get_wtime();

        if (threads == 1) 
        {
            h1_end_time_critical = end_time - start_time;
        }

        parallel_time = end_time - start_time;

        cout << endl <<  "Critical - Resultado: " << pi << ", Tiempo: " << parallel_time << " segundos" << endl;
        double speedup_critical = h1_end_time_critical / parallel_time;
        double eficiencia_critical = speedup_critical / threads;
        cout << "Speedup (Critical): " << speedup_critical << ", Eficiencia (Critical): " << eficiencia_critical << endl; 

        // ordered
        sum = 0.0;
        start_time = omp_get_wtime();
        #pragma omp parallel for ordered num_threads(threads)
        for (int i = 0; i < num_steps; ++i) 
        {
            double x = (i + 0.5) * step;
            double local_sum = f(x);
            #pragma omp ordered
            sum += local_sum;
        }
        pi = step * sum;
        end_time = omp_get_wtime();

        if (threads == 1) 
        {
            h1_end_time_ordered = end_time - start_time;
        }

        parallel_time = end_time - start_time;

        cout << endl << "Ordered - Resultado: " << pi << ", Tiempo: " << parallel_time << " segundos" << endl;

        double speedup_ordered = h1_end_time_ordered / parallel_time;
        double eficiencia_ordered = speedup_ordered / threads;
        cout << "Speedup (Ordered): " << speedup_ordered << ", Eficiencia (Ordered): " << eficiencia_ordered << endl; 
    }
    
    return 0;
}
