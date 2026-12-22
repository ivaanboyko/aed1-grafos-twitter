import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

plt.style.use("seaborn-v0_8-whitegrid")
plt.rcParams.update({"font.size": 11, "figure.dpi": 300})


def etiquetar_barras(ax, barras, formato="{:.0f}", fontsize=8, bold=False):
    peso = "bold" if bold else "normal"
    for b in barras:
        h = b.get_height()
        if h > 0:
            ax.annotate(
                formato.format(h),
                xy=(b.get_x() + b.get_width() / 2, h),
                xytext=(0, 3),
                textcoords="offset points",
                ha="center",
                va="bottom",
                fontsize=fontsize,
                fontweight=peso,
            )


# 1. Grados de separacion (BPA dirigido vs no dirigido)
df_bfs = pd.read_csv("distancias_bpa.csv")
fig, ax = plt.subplots(figsize=(8, 5))
x = np.arange(len(df_bfs["saltos"]))
ancho = 0.38

b1 = ax.bar(x - ancho / 2, df_bfs["usuarios_dirigido"], ancho, label="BFS Dirigido", color="#1f77b4")
b2 = ax.bar(x + ancho / 2, df_bfs["usuarios_no_dirigido"], ancho, label="BFS No Dirigido", color="#ff7f0e")

ax.set_title("Distribución de grados de separación desde el usuario más activo", fontweight="bold")
ax.set_xlabel("Número de saltos (distancia mínima)")
ax.set_ylabel("Número de usuarios alcanzados")
ax.set_xticks(x)
ax.set_xticklabels(df_bfs["saltos"])
ax.legend()

etiquetar_barras(ax, b1)
etiquetar_barras(ax, b2)

plt.tight_layout()
plt.savefig("grafica_1_distancias_bfs.png")
plt.close()


# 2. Top 20 componentes fuertemente conexas en escala logaritmica
df_cfc = pd.read_csv("cfc_tamanios.csv")
top_cfc = df_cfc.head(20)

fig, ax = plt.subplots(figsize=(8, 5))
ax.bar(top_cfc["id_cfc"].astype(str), top_cfc["num_usuarios"], color="#2ca02c")
ax.set_yscale("log")
ax.set_title("Top 20 Componentes Fuertemente Conexas (escala logarítmica)", fontweight="bold")
ax.set_xlabel("Ranking de la componente (CFC)")
ax.set_ylabel("Número de usuarios (escala log)")

mayor_cfc = top_cfc["num_usuarios"].iloc[0]
ax.annotate(
    f"Núcleo gigante:\n{mayor_cfc:,} usuarios",
    xy=(0, mayor_cfc),
    xytext=(2.5, mayor_cfc * 0.5),
    arrowprops=dict(arrowstyle="->", color="black"),
    fontsize=10,
    fontweight="bold",
)

plt.tight_layout()
plt.savefig("grafica_2_cfc_tamanios.png")
plt.close()


# 3. Coloracion (Greedy basico vs Welsh-Powell)
df_col = pd.read_csv("coloracion_grupos.csv")
n_greedy = int((df_col["usuarios_greedy"] > 0).sum())
n_wp = int((df_col["usuarios_welsh_powell"] > 0).sum())
top_col = df_col.head(25)

fig, ax = plt.subplots(figsize=(9, 5))
ax.plot(top_col["color"], top_col["usuarios_greedy"], marker="o",
        label=f"Greedy Básico ({n_greedy} colores)", color="#d62728")
ax.plot(top_col["color"], top_col["usuarios_welsh_powell"], marker="s",
        label=f"Welsh-Powell ({n_wp} colores)", color="#9467bd")

ax.set_title("Distribución de usuarios en los primeros 25 colores", fontweight="bold")
ax.set_xlabel("Índice del color / grupo")
ax.set_ylabel("Número de usuarios asignados")
ax.legend()

plt.tight_layout()
plt.savefig("grafica_3_coloracion.png")
plt.close()


# 4. Comparativa de tiempos de ejecucion y RAM (Kosaraju vs Tarjan)
df_comp = pd.read_csv("comparativa_tiempos.csv")
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))

colores = ["#1f77b4", "#ff7f0e", "#2ca02c", "#17becf", "#d62728", "#9467bd"]
barras_t = ax1.bar(df_comp["algoritmo"], df_comp["tiempo_ms"], color=colores[:len(df_comp)])
ax1.set_title("Tiempo de ejecución por algoritmo", fontweight="bold")
ax1.set_ylabel("Tiempo (ms)")
ax1.tick_params(axis="x", rotation=30)
etiquetar_barras(ax1, barras_t, formato="{:.2f} ms", fontsize=9)

df_cfc_comp = df_comp[df_comp["experimento"] == "P3_CFC"]
barras_m = ax2.bar(df_cfc_comp["algoritmo"], df_cfc_comp["memoria_mb"],
                   color=["#2ca02c", "#17becf"], width=0.5)
ax2.set_title("Consumo de RAM del grafo: Kosaraju vs Tarjan", fontweight="bold")
ax2.set_ylabel("Memoria RAM (MB)")
etiquetar_barras(ax2, barras_m, formato="{:.2f} MB", fontsize=10, bold=True)

plt.tight_layout()
plt.savefig("grafica_4_comparativa_recursos.png")
plt.close()

print("Graficas generadas correctamente.")