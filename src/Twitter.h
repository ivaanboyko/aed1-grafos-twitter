#ifndef TWITTER_H
#define TWITTER_H

#include <string>
#include <unordered_map>
#include <vector>

struct MetricaComparativa {
    std::string experimento;
    std::string algoritmo;
    long long tiempoUs;
    double memoriaMB;
    std::string resultado;
};

class Twitter {
private:
    int n = 0;
    long long m = 0;

    // Mapeo entre los IDs originales de Twitter y los indices internos [0, n-1]
    std::unordered_map<long long, int> idAIndice;
    std::vector<long long> indiceAId;

    // Listas de adyacencia: grafo dirigido G, transpuesto G^T (para Kosaraju) y no dirigido
    std::vector<std::vector<int>> adj;
    std::vector<std::vector<int>> adjInv;
    std::vector<std::vector<int>> adjNoDir;

    std::vector<MetricaComparativa> metricas;

    int obtenerOInsertar(long long idReal);
    double calcularMemoriaGrafoMB(const std::vector<std::vector<int>>& g) const;

    long long bfsDistancias(const std::vector<std::vector<int>>& grafo, int origen,
                            std::vector<int>& dist, int& distMax,
                            double& distMedia, int& alcanzables) const;

    void dfsArticulacion(int v, int padre, int& contador,
                         std::vector<int>& nbpp, std::vector<int>& bajo,
                         std::vector<bool>& esArt) const;

    long long colorearGreedy(const std::vector<int>& orden,
                             std::vector<int>& color, int& numColores) const;

public:
    bool cargar(const std::string& ruta);

    int getNumNodos() const;
    long long getIdReal(int idx) const;
    int obtenerUsuarioMasActivo() const;
    void mostrarResumen() const;

    void problema1_Alcanzables(int origen);
    void problema2_GradosSeparacion(int origen, int destino, const std::string& csvSalida);
    void problema3_Componentes(const std::string& csvCFC);
    void problema4_Ciclos();
    void problema5_PuntosArticulacion();
    void problema6_Coloracion(const std::string& csvColores);

    void exportarComparativaCSV(const std::string& csvSalida) const;
};

#endif
