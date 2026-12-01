# Cálculo de Percentiles, Cuartiles y RIC en Paralelo (Problema 4)

Proyecto final de programación paralela enfocado en el cálculo de percentiles ($P_{10}, P_{25}, P_{50}, P_{75}, P_{90}, P_{95}$), cuartiles ($Q_1, Q_2, Q_3$) y Rango Intercuartílico ($\text{RIC} = Q_3 - Q_1$) sobre un conjunto de $12,000,000$ enteros en el rango de $0$ a $1,000,000$.

## Estructura del Proyecto

- `generar_datos.cpp`: Generador paralelo con OpenMP de $12,000,000$ valores enteros en $[0, 1000000]$ almacenados en `datos.txt`.
- `PercentilesParalela.cpp` (modalidad secuencial): Implementación en C++ ejecutada en un solo hilo.
- `percentiles_omp.cpp`: Implementación paralela en memoria compartida con OpenMP (`4` hilos, $1$ hilo por núcleo físico).
- `percentiles_mpi.cpp` y `Dockerfile`: Implementación en memoria distribuida con MPI sobre un clúster virtual de $4$ nodos en red (`nodo1` a `nodo4`, $1$ proceso por nodo).
- Modalidad CUDA: Implementación en GPU NVIDIA Tesla T4 en Google Colab.

## Entornos y Hardware Utilizado

- **Equipo local (Secuencial, OpenMP y clúster Docker MPI):** Intel Core i5-1035G1 ($4$ núcleos físicos / $8$ hilos lógicos), $8\text{ GB}$ RAM (SSD), GPU integrada Intel UHD (sin soporte CUDA), Windows con WSL 2 y Docker Desktop.
- **Entorno GPU (CUDA):** Google Colab con GPU NVIDIA Tesla T4.

## Resultados Obtenidos ($12,000,000$ elementos)

- **P10:** `99969.0000`
- **P25 / Q1:** `250035.7500`
- **P50 / Q2:** `499935.0000`
- **P75 / Q3:** `750042.0000`
- **P90:** `899984.0000`
- **P95:** `949986.0000`
- **RIC ($Q_3 - Q_1$):** `500006.2500`

### Tiempos de Ejecución y Speedup

| Modalidad | Entorno | Paralelismo | Tiempo (s) | Speedup vs Secuencial |
| :--- | :--- | :--- | :---: | :---: |
| Secuencial | Visual Studio (`Release \| x64`) | $1$ hilo | `1.2906` | $1.00\times$ |
| OpenMP | Visual Studio (`Release \| x64`) | $4$ hilos | `0.6448` | $2.00\times$ |
| MPI | Docker (`red-mpi`, $4$ nodos) | $4$ procesos ($1$/nodo) | `1.4033` | $0.92\times$ |
| CUDA | Google Colab (Tesla T4) | GPU masiva | `0.0042` | $307.29\times$ |

## Ejecución Rápida

### 1. Secuencial y OpenMP (Visual Studio)
1. Colocar `datos.txt` junto al código fuente y al ejecutable en `Release | x64`.
2. Para OpenMP, habilitar `/openmp` en las propiedades del proyecto y fijar `4` hilos (`omp_set_num_threads(4)`).
3. Compilar y ejecutar con `Ctrl + F5`.

### 2. Clúster MPI en Docker (4 nodos en red)
```powershell
cd C:\mpi_cluster
docker build -t nodo-mpi .
docker network create red-mpi
docker run -d --name nodo1 --hostname nodo1 --network red-mpi nodo-mpi
docker run -d --name nodo2 --hostname nodo2 --network red-mpi nodo-mpi
docker run -d --name nodo3 --hostname nodo3 --network red-mpi nodo-mpi
docker run -d --name nodo4 --hostname nodo4 --network red-mpi nodo-mpi
docker exec -it nodo1 bash
```
Dentro de `nodo1`:
```bash
cat <<EOF > hostfile
nodo1 slots=1
nodo2 slots=1
nodo3 slots=1
nodo4 slots=1
EOF
mpirun --allow-run-as-root --hostfile hostfile --map-by ppr:1:node ./percentiles_mpi
```