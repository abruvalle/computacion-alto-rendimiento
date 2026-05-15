#!/bin/bash

#SBATCH --job-name=Act1_TP2
#SBATCH --ntasks=22
#SBATCH --time=00:10:00
#SBATCH --output=trabajo-%j-salida.txt
#SBATCH --error=trabajo-%j-error.txt
#SBATCH --partition=debug

module load mpi/mpich-3.2-x86_64

echo "Ejecutando con 2 procesos..."
mpiexec -n 2 ./Act1_TP2.bin

echo "Ejecutando con 4 procesos..."
mpiexec -n 4 ./Act1_TP2.bin

echo "Ejecutando con 8 procesos..."
mpiexec -n 8 ./Act1_TP2.bin

echo "Ejecutando con 16 procesos..."
mpiexec -n 16 ./Act1_TP2.bin

echo "Ejecutando con 22 procesos..."
mpiexec -n 22 ./Act1_TP2.bin

