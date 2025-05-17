# Manual de Uso del Clúster POAS

## 1. Conexión al clúster
Para conectarme al clúster desde una máquina local:

```bash
$ ssh -Y usuario@10.84.19.15
	-> Contraseña
```
Con esto ya se conecta a la maquina host del poas.

## 2. Transferencia de archivos
Se ejecutan desde la terminal de la máquina local.
### Copiar archivos de mi computadora local al cluster usando scp

- Un solo archivo:
```
scp archivo_local usuario@10.84.19.15:~/ruta/destino/
```

- Un directorio completo:
```
scp -r directorio_local usuario@10.84.19.15:~/ruta/destino/
```
### Copiar archivos del cluster a mi maquina local usnado scp
- Un solo archivo:
```
scp usuario@10.84.19.15:~/ruta/origen/archivo ~/ruta/local/destino/
````

- Un directorio completo:
```
scp -r usuario@10.84.19.15:~/ruta/en/cluster/nombre_directorio ~/ruta/local/destino/
```

## 3. Utilización del clúster

En el host se puede hacer todo lo que tenga que ver con manejo de archivos:
- Copiar
- Editar
- Compilación

> [!IMPORTANT]
> NO EJECUTAR PROGRAMAS EN EL HOST

En los archivos hosts-openmpi y en hosts-mpich estan las computadoras que se puedne utilizar para ejecutar.

### 3.1. Uso de módulos
El clúster utiliza módulos en lugar de bibliotecas como tal ya que con archivos muy pesados puede interferir en la ejecución si se usan configuraciones incompatibles.

Un módulo es un paquete de software (bibliotecas, compiladores, herramientas) configurado para cargarse dinámicamente en tu entorno de trabajo, sin necesidad de instalarlo manualmente, simplemente es una configuración del sistema que habilita ciertos comandos, compiladores o bibliotecas.

Entre los comando útiles están:
- Ver modulos disponibles:  `$ module available`

	- En la lista de módulos los que aprecen con una (L) indican que ya están precargados.
- Ver modulos cargados: `$ module list`
- Cargar un modulo: `$ module load nombre_modulo`
	- Se debe de escirbir el nombre completo del módulo, igual  como aparece en la lista de disponibles (ej. openmpi4/4.1.4).
- Descargar un modulo: ` module unload nombre_modulo`

### 3.2. Sistema de colas

El clúster usa `SLURM` como sistema de gestión de colas. 

El clúster no debería permitir que usted ingrese a los nodos esclavos y correr programas ahí directamente, lo que se debe hacer es enviar el trabajo a ejecutar, el sistema de colas lo pondrá al final de una fila de trabajo pendientes y, cuando hayan suficientes recursos, el sistema correrá el programa.

El cluster Poás tiene 7 nodos de trabajo (computadoras esclavas), cada una con 1 procesador (socket) de 4 núcleos (CPU cores). Cada nodo tiene 16GB de memoria principal (RAM).

Para consultar cuáles colas estan disponibles: `$ scontrol show partition`
-  Normal 24 CPU's
	- Tiempo límite: 2 horas.
- Debug  8 CPU's
	- Tiempor límite: 30 minutos.

### 3.3. Archivo de trabajo

Para poder enviar a ejecutar el programa, se debe de crear un *archivo de trabajo* donde se le indica a SLURM los requerimientos de recursos del programa.

Se debe de prepara un archivo de texto `.sh`, un ejemplo de cómo debe de ser el archivo se encuentra _batch-job-example.mpi_:

~~~
#!/bin/bash

#SBATCH --overcommit        	# Allow more processes than CPUs per node
#SBATCH -J hostname         	# Job name
#SBATCH -o job.%j.txt       	# Stdout output file (%j expands to jobId)
#SBATCH -N 1                	# Total number of nodes requested
#SBATCH -n 16               	# Total number of processes requested
#SBATCH -t 00:30:00         	# Run time (hh:mm:ss) - 1 min
#SBATCH -p normal           	# Partition to use (default, normal, debug)
prum ./archivo					# Instruccion de cómo correr el programa
prun perf stat ./programa args	# Ejemplo para la tarea
~~~

### 3.4. Ejecución del trabajo

Para enviar a ejecutar el programa: `$ sbatch archivo.sh` 

Para ver la cola de trabajos: `$ squeue`

Para ver mis trabajos de la cola: `squeue -u usuario`

Para ver más información de un trabajo en la cola: `$ scontrol show job id_trabajo`

Para cancelar un trabajo que esta en la cola: `scancel id_trabajo`