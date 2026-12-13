#!/usr/bin/env python3
"""Graphique du temps t_total par version (origine, recu, livree).

Lit les séries de docs/mesures/series.csv produites par outils/mesurer.sh et
écrit docs/graphique_versions.png et docs/mesures/graphique_versions.csv.
"""
import os
import numpy as np
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

RACINE = os.path.expanduser("~/sosieMD")
CSV = os.path.join(RACINE, "docs", "mesures", "series.csv")

# (étiquette, nom dans le CSV, couleur)
VERSIONS = [
    ("origine", "origine", "#7f7f7f"),
    ("reçue",   "recu",    "#1f77b4"),
    ("livrée",  "livree",  "#2ca02c"),
]
SERIE = "finale_tour3"

def stats(df, version, cas):
    d = df[(df.serie == SERIE) & (df.version == version) & (df.cas == cas)]["t_total"]
    return d.median(), d.std(ddof=1)

def main():
    df = pd.read_csv(CSV)
    groupes = []
    for label, version, color in VERSIONS:
        med, sd = stats(df, version, "groupe")
        medl, sdl = stats(df, version, "long")
        groupes.append((label, version, color, med, sd, medl, sdl))

    out = pd.DataFrame(groupes, columns=["label", "version", "color",
                                         "groupe_med", "groupe_sd",
                                         "long_med", "long_sd"])
    out.to_csv(os.path.join(RACINE, "docs", "mesures", "graphique_versions.csv"),
               index=False)

    x = np.arange(len(groupes))
    fig, ax = plt.subplots(figsize=(7, 4.5))
    for i, (label, version, color, med, sd, medl, sdl) in enumerate(groupes):
        ax.bar(i - 0.19, med, 0.18, yerr=sd, capsize=3, color=color,
               alpha=0.85, label=f"{label} (groupe)")
        ax.bar(i + 0.19, medl, 0.18, yerr=sdl, capsize=3, color=color,
               alpha=0.45, label=f"{label} (long)")
    ax.set_xticks(x)
    ax.set_xticklabels([g[0] for g in groupes])
    ax.set_ylabel("t_total (s)")
    ax.set_title("sosieMD — t_total par version (médiane ± écart-type, 5 exécutions, CPU 6)")
    ax.legend(fontsize=7, ncol=3)
    ax.grid(axis="y", alpha=0.3)
    fig.tight_layout()
    fig.savefig(os.path.join(RACINE, "docs", "graphique_versions.png"), dpi=150)
    print("écrit docs/graphique_versions.png et docs/mesures/graphique_versions.csv")

if __name__ == "__main__":
    main()
