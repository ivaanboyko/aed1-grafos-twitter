# Análisis de la red social ego-Twitter mediante algoritmos de grafos (AED1)

Trabajo experimental del Tema 4 (Grafos) de **Algoritmos y Estructuras de Datos I** (Universidad de Murcia).

## Estructura del repositorio

- `src/`: código fuente en C++11 (`main.cpp`, `Twitter.h`, `Twitter.cpp`), `Makefile` y script de visualización (`graficas.py`).
- `datos/`: ficheros `.csv` generados tras la ejecución con las métricas completas.
- `graficas/`: gráficas `.png` generadas con Python y captura de la ejecución en consola.
- `Memoria_T4.pdf`: memoria completa del estudio, análisis de resultados y documentación del uso de IA.

## Dataset

Se utiliza el grafo dirigido **ego-Twitter** de SNAP (81.306 usuarios y 2.420.744 aristas dirigidas). Por tamaño (~42 MB), el fichero no se almacena en el repositorio:

1. Descarga `twitter_combined.txt.gz` desde [SNAP ego-Twitter](https://snap.stanford.edu/data/ego-Twitter.html).
2. Descomprímelo y coloca `twitter_combined.txt` dentro de la carpeta `src/`.

## Compilación y ejecución (reproducibilidad)

Desde la carpeta `src/`:

```bash
make
./twitter twitter_combined.txt
python3 graficas.py
