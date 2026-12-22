#include "Twitter.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <stack>

using namespace std;
using namespace std::chrono;

int Twitter::obtenerOInsertar(long long idReal) {
    auto it = idAIndice.find(idReal);
    if (it != idAIndice.end()) return it->second;

    int idx = n++;
    idAIndice[idReal] = idx;
    indiceAId.push_back(idReal);
    adj.push_back({});
    adjInv.push_back({});
    adjNoDir.push_back({});
    return idx;
}

double Twitter::calcularMemoriaGrafoMB(const vector<vector<int>>& g) const {
    size_t bytes = g.capacity() * sizeof(vector<int>);
    for (const auto& lista : g) {
        bytes += lista.capacity() * sizeof(int);
    }
    return static_cast<double>(bytes) / (1024.0 * 1024.0);
}

bool Twitter::cargar(const string& ruta) {
    ifstream f(ruta);
    if (!f.is_open()) {
        cerr << "Error al abrir el fichero: " << ruta << endl;
        return false;
    }

    // Reservamos cubetas en el mapa para reducir rehashes durante la carga
    idAIndice.reserve(90000);

    long long uReal, vReal;
    while (f >> uReal >> vReal) {
        if (uReal == vReal) continue; // ignoramos bucles
        int u = obtenerOInsertar(uReal);
        int v = obtenerOInsertar(vReal);

        adj[u].push_back(v);
        adjInv[v].push_back(u);

        adjNoDir[u].push_back(v);
        adjNoDir[v].push_back(u);
        m++;
    }
    f.close();

    // Eliminamos aristas duplicadas en la version no dirigida (si dos usuarios se siguen mutuamente)
    for (int i = 0; i < n; ++i) {
        sort(adjNoDir[i].begin(), adjNoDir[i].end());
        adjNoDir[i].erase(unique(adjNoDir[i].begin(), adjNoDir[i].end()), adjNoDir[i].end());
    }
    return true;
}

int Twitter::getNumNodos() const { return n; }

long long Twitter::getIdReal(int idx) const { return indiceAId[idx]; }

int Twitter::obtenerUsuarioMasActivo() const {
    int mejor = 0;
    for (int i = 1; i < n; ++i) {
        if (adj[i].size() > adj[mejor].size()) mejor = i;
    }
    return mejor;
}

void Twitter::mostrarResumen() const {
    cout << fixed << setprecision(2);
    cout << "RESUMEN DEL GRAFO\n";
    cout << "Nodos (usuarios):    " << n << "\n";
    cout << "Aristas dirigidas:   " << m << "\n";
    cout << "RAM adj (G):         " << calcularMemoriaGrafoMB(adj) << " MB\n";
    cout << "RAM adjInv (G'):     " << calcularMemoriaGrafoMB(adjInv) << " MB\n";
    cout << "RAM adjNoDir:        " << calcularMemoriaGrafoMB(adjNoDir) << " MB\n\n";
}

// Problema 1: usuarios alcanzables desde origen mediante BPA en G
void Twitter::problema1_Alcanzables(int origen) {
    auto t0 = high_resolution_clock::now();

    vector<bool> visitado(n, false);
    queue<int> cola;
    visitado[origen] = true;
    cola.push(origen);

    int contador = 0;
    while (!cola.empty()) {
        int u = cola.front();
        cola.pop();
        contador++;
        for (int w : adj[u]) {
            if (!visitado[w]) {
                visitado[w] = true;
                cola.push(w);
            }
        }
    }

    auto t1 = high_resolution_clock::now();
    cout << "[Problema 1 - Personas alcanzables (BPA)]\n";
    cout << "  Origen (ID Twitter): " << indiceAId[origen] << "\n";
    cout << "  Usuarios alcanzables: " << contador << " / " << n
         << " (" << (100.0 * contador / n) << "%)\n";
    cout << "  Tiempo: " << duration_cast<milliseconds>(t1 - t0).count() << " ms\n\n";
}

// BPA generica que calcula distancias minimas y devuelve el tiempo en microsegundos
long long Twitter::bfsDistancias(const vector<vector<int>>& grafo, int origen,
                                 vector<int>& dist, int& distMax,
                                 double& distMedia, int& alcanzables) const {
    auto t0 = high_resolution_clock::now();

    dist.assign(n, -1);
    queue<int> cola;
    dist[origen] = 0;
    cola.push(origen);

    distMax = 0;
    long long sumaDist = 0;
    alcanzables = 0;

    while (!cola.empty()) {
        int u = cola.front();
        cola.pop();
        alcanzables++;

        for (int w : grafo[u]) {
            if (dist[w] == -1) {
                dist[w] = dist[u] + 1;
                if (dist[w] > distMax) distMax = dist[w];
                sumaDist += dist[w];
                cola.push(w);
            }
        }
    }

    auto t1 = high_resolution_clock::now();
    distMedia = (alcanzables > 1) ? static_cast<double>(sumaDist) / (alcanzables - 1) : 0.0;
    return duration_cast<microseconds>(t1 - t0).count();
}

// Problema 2: grados de separacion comparando G dirigido frente a no dirigido
void Twitter::problema2_GradosSeparacion(int origen, int destino, const string& csvSalida) {
    vector<int> distDir, distNoDir;
    int maxDir, maxNoDir, alcDir, alcNoDir;
    double mediaDir, mediaNoDir;

    long long usDir = bfsDistancias(adj, origen, distDir, maxDir, mediaDir, alcDir);
    long long usNoDir = bfsDistancias(adjNoDir, origen, distNoDir, maxNoDir, mediaNoDir, alcNoDir);

    cout << "[Problema 2 - Grados de separacion (BPA Dirigido vs No Dirigido)]\n";
    cout << "  [Dirigido]    Tiempo: " << usDir / 1000.0 << " ms | Alcanzables: " << alcDir
         << " | Dist. media: " << mediaDir << " | Max: " << maxDir << "\n";
    cout << "  [No Dirigido] Tiempo: " << usNoDir / 1000.0 << " ms | Alcanzables: " << alcNoDir
         << " | Dist. media: " << mediaNoDir << " | Max: " << maxNoDir << "\n";
    cout << "  Distancia de " << indiceAId[origen] << " a " << indiceAId[destino]
         << " -> Dirigido: " << distDir[destino]
         << " | No Dirigido: " << distNoDir[destino] << "\n\n";

    metricas.push_back({"P2_BFS", "BFS_Dirigido", usDir, calcularMemoriaGrafoMB(adj),
                        "Media=" + to_string(mediaDir)});
    metricas.push_back({"P2_BFS", "BFS_NoDirigido", usNoDir, calcularMemoriaGrafoMB(adjNoDir),
                        "Media=" + to_string(mediaNoDir)});

    int maxGlobal = max(maxDir, maxNoDir);
    vector<int> histDir(maxGlobal + 1, 0), histNoDir(maxGlobal + 1, 0);
    for (int d : distDir) if (d != -1) histDir[d]++;
    for (int d : distNoDir) if (d != -1) histNoDir[d]++;

    ofstream csv(csvSalida);
    csv << "saltos,usuarios_dirigido,usuarios_no_dirigido\n";
    for (int d = 0; d <= maxGlobal; ++d) {
        csv << d << "," << histDir[d] << "," << histNoDir[d] << "\n";
    }
    csv.close();
}

// Problema 3: componentes debilmente conexas (BPA) y CFC comparando Kosaraju vs Tarjan
void Twitter::problema3_Componentes(const string& csvCFC) {
    // Componentes debilmente conexas sobre el grafo no dirigido
    vector<bool> visNoDir(n, false);
    int numCC = 0, maxCC = 0;
    for (int i = 0; i < n; ++i) {
        if (!visNoDir[i]) {
            numCC++;
            int tam = 0;
            queue<int> q;
            visNoDir[i] = true;
            q.push(i);
            while (!q.empty()) {
                int u = q.front();
                q.pop();
                tam++;
                for (int w : adjNoDir[u]) {
                    if (!visNoDir[w]) {
                        visNoDir[w] = true;
                        q.push(w);
                    }
                }
            }
            if (tam > maxCC) maxCC = tam;
        }
    }

    // Kosaraju iterativo (pila explicita para evitar stack overflow con ~81k nodos)
    // Pasada 1: postorden en G; Pasada 2: BPP en orden inverso sobre G^T
    auto tK0 = high_resolution_clock::now();
    vector<bool> vis(n, false);
    vector<int> ordenPost;
    ordenPost.reserve(n);

    for (int i = 0; i < n; ++i) {
        if (vis[i]) continue;
        stack<pair<int, size_t>> st;
        vis[i] = true;
        st.push({i, 0});
        while (!st.empty()) {
            int u = st.top().first;
            size_t& idx = st.top().second;
            if (idx < adj[u].size()) {
                int w = adj[u][idx++];
                if (!vis[w]) {
                    vis[w] = true;
                    st.push({w, 0});
                }
            } else {
                ordenPost.push_back(u);
                st.pop();
            }
        }
    }

    fill(vis.begin(), vis.end(), false);
    vector<int> cfcKosaraju;
    for (int i = n - 1; i >= 0; --i) {
        int ini = ordenPost[i];
        if (vis[ini]) continue;
        int tam = 0;
        stack<int> st;
        vis[ini] = true;
        st.push(ini);
        while (!st.empty()) {
            int u = st.top();
            st.pop();
            tam++;
            for (int w : adjInv[u]) {
                if (!vis[w]) {
                    vis[w] = true;
                    st.push(w);
                }
            }
        }
        cfcKosaraju.push_back(tam);
    }
    sort(cfcKosaraju.rbegin(), cfcKosaraju.rend());
    auto tK1 = high_resolution_clock::now();
    long long usKosaraju = duration_cast<microseconds>(tK1 - tK0).count();

    // Tarjan iterativo: calcula las CFC en una sola pasada BPP sin usar G^T
    auto tT0 = high_resolution_clock::now();
    vector<int> disc(n, -1), low(n, -1);
    vector<bool> enPila(n, false);
    stack<int> pilaTarjan;
    vector<int> cfcTarjan;
    int timer = 0;

    for (int i = 0; i < n; ++i) {
        if (disc[i] != -1) continue;

        stack<pair<int, size_t>> callStack;
        disc[i] = low[i] = timer++;
        pilaTarjan.push(i);
        enPila[i] = true;
        callStack.push({i, 0});

        while (!callStack.empty()) {
            int u = callStack.top().first;
            size_t& idx = callStack.top().second;

            if (idx < adj[u].size()) {
                int w = adj[u][idx++];
                if (disc[w] == -1) {
                    disc[w] = low[w] = timer++;
                    pilaTarjan.push(w);
                    enPila[w] = true;
                    callStack.push({w, 0});
                } else if (enPila[w]) {
                    low[u] = min(low[u], disc[w]);
                }
            } else {
                // Si low[u] == disc[u], u es la raiz de una CFC
                if (low[u] == disc[u]) {
                    int tam = 0;
                    while (true) {
                        int v = pilaTarjan.top();
                        pilaTarjan.pop();
                        enPila[v] = false;
                        tam++;
                        if (v == u) break;
                    }
                    cfcTarjan.push_back(tam);
                }
                callStack.pop();
                if (!callStack.empty()) {
                    int padre = callStack.top().first;
                    low[padre] = min(low[padre], low[u]);
                }
            }
        }
    }
    sort(cfcTarjan.rbegin(), cfcTarjan.rend());
    auto tT1 = high_resolution_clock::now();
    long long usTarjan = duration_cast<microseconds>(tT1 - tT0).count();

    double memKosaraju = calcularMemoriaGrafoMB(adj) + calcularMemoriaGrafoMB(adjInv);
    double memTarjan = calcularMemoriaGrafoMB(adj);

    cout << "[Problema 3 - Comparativa CFC: Kosaraju vs Tarjan]\n";
    cout << "  Componentes debilmente conexas (CC): " << numCC << " (mayor: " << maxCC << ")\n";
    cout << "  [Kosaraju] Tiempo: " << usKosaraju / 1000.0 << " ms | RAM grafo: " << memKosaraju
         << " MB | CFCs: " << cfcKosaraju.size() << " (mayor: " << cfcKosaraju[0] << ")\n";
    cout << "  [Tarjan]   Tiempo: " << usTarjan / 1000.0 << " ms | RAM grafo: " << memTarjan
         << " MB | CFCs: " << cfcTarjan.size() << " (mayor: " << cfcTarjan[0] << ")\n";
    cout << "  Verificacion (Kosaraju == Tarjan): "
         << (cfcKosaraju == cfcTarjan ? "OK" : "ERROR") << "\n\n";

    metricas.push_back({"P3_CFC", "Kosaraju", usKosaraju, memKosaraju,
                        "CFCs=" + to_string(cfcKosaraju.size())});
    metricas.push_back({"P3_CFC", "Tarjan", usTarjan, memTarjan,
                        "CFCs=" + to_string(cfcTarjan.size())});

    ofstream csv(csvCFC);
    csv << "id_cfc,num_usuarios\n";
    for (size_t i = 0; i < cfcKosaraju.size(); ++i) {
        csv << (i + 1) << "," << cfcKosaraju[i] << "\n";
    }
    csv.close();
}

// Problema 4: deteccion de ciclos en G mediante BPP con 3 estados (0=no visitado, 1=activo, 2=cerrado)
void Twitter::problema4_Ciclos() {
    auto t0 = high_resolution_clock::now();

    vector<int> estado(n, 0);
    long long arcosRetroceso = 0;

    for (int i = 0; i < n; ++i) {
        if (estado[i] != 0) continue;
        stack<pair<int, size_t>> st;
        estado[i] = 1;
        st.push({i, 0});

        while (!st.empty()) {
            int u = st.top().first;
            size_t& idx = st.top().second;
            if (idx < adj[u].size()) {
                int w = adj[u][idx++];
                if (estado[w] == 0) {
                    estado[w] = 1;
                    st.push({w, 0});
                } else if (estado[w] == 1) {
                    // Arco hacia un ancestro activo en la rama actual => ciclo
                    arcosRetroceso++;
                }
            } else {
                estado[u] = 2;
                st.pop();
            }
        }
    }

    auto t1 = high_resolution_clock::now();
    cout << "[Problema 4 - Deteccion de ciclos (BPP dirigido)]\n";
    cout << "  Tiene ciclos?: " << (arcosRetroceso > 0 ? "SI" : "NO") << "\n";
    cout << "  Arcos de retroceso detectados: " << arcosRetroceso << "\n";
    cout << "  Tiempo: " << duration_cast<milliseconds>(t1 - t0).count() << " ms\n\n";
}

// BPP recursiva para puntos de articulacion usando los vectores nbpp y bajo
void Twitter::dfsArticulacion(int v, int padre, int& contador,
                              vector<int>& nbpp, vector<int>& bajo,
                              vector<bool>& esArt) const {
    nbpp[v] = bajo[v] = ++contador;
    int hijos = 0;

    for (int w : adjNoDir[v]) {
        if (w == padre) continue;
        if (nbpp[w] == 0) {
            hijos++;
            dfsArticulacion(w, v, contador, nbpp, bajo, esArt);
            bajo[v] = min(bajo[v], bajo[w]);
            if (padre != -1 && bajo[w] >= nbpp[v]) esArt[v] = true;
        } else {
            bajo[v] = min(bajo[v], nbpp[w]);
        }
    }

    if (padre == -1 && hijos >= 2) esArt[v] = true;
}

// Problema 5: usuarios criticos (puntos de articulacion sobre el grafo no dirigido)
void Twitter::problema5_PuntosArticulacion() {
    auto t0 = high_resolution_clock::now();

    vector<int> nbpp(n, 0), bajo(n, 0);
    vector<bool> esArt(n, false);
    int contador = 0;

    for (int i = 0; i < n; ++i) {
        if (nbpp[i] == 0) {
            dfsArticulacion(i, -1, contador, nbpp, bajo, esArt);
        }
    }

    int totalArt = 0;
    for (bool b : esArt) if (b) totalArt++;

    auto t1 = high_resolution_clock::now();
    cout << "[Problema 5 - Usuarios criticos (Puntos de Articulacion)]\n";
    cout << "  Total de puntos de articulacion: " << totalArt
         << " (" << (100.0 * totalArt / n) << "% de los usuarios)\n";
    cout << "  Tiempo: " << duration_cast<milliseconds>(t1 - t0).count() << " ms\n\n";
}

// Coloracion voraz siguiendo un orden dado de vertices
// Usamos marcaColor[c] == u para comprobar colores ocupados en O(grado(u)) sin limpiar el vector
long long Twitter::colorearGreedy(const vector<int>& orden,
                                  vector<int>& color, int& numColores) const {
    auto t0 = high_resolution_clock::now();

    color.assign(n, -1);
    vector<int> marcaColor(n, -1);
    numColores = 0;

    for (int u : orden) {
        for (int w : adjNoDir[u]) {
            if (color[w] != -1) marcaColor[color[w]] = u;
        }
        int c = 0;
        while (marcaColor[c] == u) c++;
        color[u] = c;
        if (c + 1 > numColores) numColores = c + 1;
    }

    auto t1 = high_resolution_clock::now();
    return duration_cast<microseconds>(t1 - t0).count();
}

// Problema 6: coloracion comparando orden natural (Greedy basico) vs grado descendente (Welsh-Powell)
void Twitter::problema6_Coloracion(const string& csvColores) {
    vector<int> ordenBasico(n);
    for (int i = 0; i < n; ++i) ordenBasico[i] = i;

    vector<int> colorBasico;
    int numColoresBasico = 0;
    long long usBasico = colorearGreedy(ordenBasico, colorBasico, numColoresBasico);

    // En Welsh-Powell incluimos tambien el tiempo de ordenacion por grado
    auto tWP0 = high_resolution_clock::now();
    vector<int> ordenWP = ordenBasico;
    sort(ordenWP.begin(), ordenWP.end(), [&](int a, int b) {
        return adjNoDir[a].size() > adjNoDir[b].size();
    });
    auto tWP1 = high_resolution_clock::now();
    long long usSort = duration_cast<microseconds>(tWP1 - tWP0).count();

    vector<int> colorWP;
    int numColoresWP = 0;
    long long usWP = usSort + colorearGreedy(ordenWP, colorWP, numColoresWP);

    double memNoDir = calcularMemoriaGrafoMB(adjNoDir);

    cout << "[Problema 6 - Comparativa Coloracion: Greedy Basico vs Welsh-Powell]\n";
    cout << "  [Greedy Basico] Tiempo: " << usBasico / 1000.0 << " ms | Colores: " << numColoresBasico << "\n";
    cout << "  [Welsh-Powell]  Tiempo: " << usWP / 1000.0 << " ms (sort: " << usSort / 1000.0
         << " ms) | Colores: " << numColoresWP << "\n";
    cout << "  Ahorro de colores con Welsh-Powell: " << (numColoresBasico - numColoresWP) << "\n\n";

    metricas.push_back({"P6_Coloracion", "Greedy_Basico", usBasico, memNoDir,
                        "Colores=" + to_string(numColoresBasico)});
    metricas.push_back({"P6_Coloracion", "Welsh_Powell", usWP, memNoDir,
                        "Colores=" + to_string(numColoresWP)});

    int maxC = max(numColoresBasico, numColoresWP);
    vector<int> conteoBasico(maxC, 0), conteoWP(maxC, 0);
    for (int c : colorBasico) conteoBasico[c]++;
    for (int c : colorWP) conteoWP[c]++;

    ofstream csv(csvColores);
    csv << "color,usuarios_greedy,usuarios_welsh_powell\n";
    for (int c = 0; c < maxC; ++c) {
        csv << (c + 1) << "," << conteoBasico[c] << "," << conteoWP[c] << "\n";
    }
    csv.close();
}

void Twitter::exportarComparativaCSV(const string& csvSalida) const {
    ofstream csv(csvSalida);
    csv << "experimento,algoritmo,tiempo_ms,memoria_mb,resultado\n";
    csv << fixed << setprecision(3);
    for (const auto& m : metricas) {
        csv << m.experimento << "," << m.algoritmo << ","
            << (m.tiempoUs / 1000.0) << "," << m.memoriaMB << ","
            << m.resultado << "\n";
    }
    csv.close();
    cout << "Comparativa exportada a: " << csvSalida << "\n";
}
