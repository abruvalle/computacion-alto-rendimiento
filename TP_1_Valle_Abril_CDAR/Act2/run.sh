#!/bin/bash

#SBATCH --job-name=Act2_TP1_AbrilValle # nombre para identificar el trabajo. Por defecto es el nombre del script

#SBATCH --ntasks=10 # cantidad de tareas(procesos)

#SBATCH --tasks-per-node=10 # cantidad de procesos por nodo, para que distribuya entre varios nodos
#SBATCH --output=trabajo-%j-salida.txt # la salida y error estandar van a este archivo. Si no es especifca es slurm-%j.out (donde %j es el Job ID)
#SBATCH --error=trabajo-%j-error.txt # si se especifica, la salida de error va por separado a este archivo
#SBATCH --partition=debug # partición a la que se enviará el trabajo, si no se especifica por defecto irá a la partición “debug” (ver particiones)



# aqui comienzan los comandos
mpiexec ./Act2_TP1_AbrilValle.bin
