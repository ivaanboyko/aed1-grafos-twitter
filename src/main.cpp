#include <chrono>
#include <iostream>
#include "Twitter.h"

using namespace std;
using namespace std::chrono;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Uso: " << argv[0] << " <dataset_twitter.txt>\n";
        return 1;
    }

    Twitter red;
    auto t0 = high_resolution_clock::now();
    if (!red.cargar(argv[1])) return 1;
    auto t1 = high_resolution_clock::now();
    cout << "Dataset cargado en " << duration_cast<milliseconds>(t1 - t0).count() << " ms.\n\n";

    red.mostrarResumen();

    // Tomamos como origen el usuario con mayor grado de salida y un destino intermedio para P2
    int origen = red.obtenerUsuarioMasActivo();
    int destino = red.getNumNodos() / 2;

    red.problema1_Alcanzables(origen);
    red.problema2_GradosSeparacion(origen, destino, "distancias_bpa.csv");
    red.problema3_Componentes("cfc_tamanios.csv");
    red.problema4_Ciclos();
    red.problema5_PuntosArticulacion();
    red.problema6_Coloracion("coloracion_grupos.csv");

    red.exportarComparativaCSV("comparativa_tiempos.csv");

    return 0;
}
