# Utilización del clúster

1. $ ssh -Y usuario@10.84.19.15
	-> Contraseña

	Con esto ya se conecta a la maquina host del poas

2. En hosts-openmpi y en hosts-mpich estan las computadoras que se puedne utilizar para ejecutar

## Copiar archivos de mi computadora local al cluster usando scp

Desde mi maquina local
$ scp archivo_origen usuario@10.84.19.15:~/ruta_destino

Opcion -r para copiar todo un directorio
$ scp -r directorio_origen usuario@10.84.19.15:~/ruta_destino

## Copiar archivos del cluster a mi maquina local usnado scp

Desde mi maquina local
$ scp  usuario@10.84.19.15:~/ruta_origen ~/ruta_directorio_destino
~ Significa que busque el home del ususario	
. Significa que se en este directorio

En el host se puede hacer todo lo que tenga que ver con manejo de archivos:
	- Copiar
	- Editar
	- Compilación

NO EJECUTAR EN EL HOST

## ¿Cómo usar la cola?

Modulos: sistmea de archivo distribuido con archivos muy pesados puede interferir en la ejecución, paquetes con ciertas bibliotecas desde el SO que se pueden traer
PAra ver los modulos se usa: $ module available
Sn pesados no suelen estar pre cargados, si se van a usar se necesita cargarlos
LA (L) signifca que el modulo esta precargado, tambien se puede ver los modulos cargados con $ module list
Para cargar un module se hace $ module load nombre_completo (openmpi4/4.1.4)

El cluste usa SLURM para manejo de archivos

Para consultar cuales colas estan disponibles: $ scontrol show partition
	-> Normal 24 CPU's
	-> Debug  8 CPU's

Archivo por lotes/ archivo por bash 
Ejemplo en cluster en el archivo batch-job-example.mpi:

~~~
#!/bin/bash

#SBATCH --overcommit          # Allow more processes than CPUs per node
#SBATCH -J hostname           # Job name
#SBATCH -o job.%j.txt         # Stdout output file (%j expands to jobId)
#SBATCH -N 1                  # Total number of nodes requested
#SBATCH -n 16                  # Total number of processes requested
#SBATCH -t 00:30:00           # Run time (hh:mm:ss) - 1 min
#SBATCH -p normal             # Partition to use (default, normal, debug)
prum ./archivo  Aqui va el programa que quiere correr, compilado en su forma distribidio
~~~

$sbatch batch-archivo_a_correr     en job.%j va a estar todo lo que salga por la salida estandar

$squeue para visulaizar las cola
