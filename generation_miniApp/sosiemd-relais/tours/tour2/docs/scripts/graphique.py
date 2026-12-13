#!/usr/bin/env python3
"""Graphique du temps t_total par version (origine, reçue, versions retenues).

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

# (étiquette, série, nom dans le CSV, couleur)
VERSIONS = [
    ("origine",  "finale2_groupe", "origine", "#7f7f7f"),
    ("reçue",    "finale2_groupe", "recue",   "#1f77b4"),
    ("livrée",   "finale2_groupe", "livree",  "#2ca02c"),
    ("livrée + élaguée", "finale2_groupe", "elague", "#d62728"),
]
SERIES_LONG = {
    "origine": "finale2_long", "recue": "finale2_long",
    "livree": "finale2_long", "elague": "finale2_long",
}

def stats(df, serie, version):
    d = df[(df.serie == serie) & (df.version == version)]["t_total"]
    return d.median(), d.std(ddof=1)

def main():
    df = pd.read_csv(CSV)
    groupes = []
    for label, serie, version, color in VERSIONS:
        med, sd = stats(df, serie, version)
        medl, sdl = stats(df, SERIES_LONG[version], version)
        groupes.append((label, version, color, med, sd, medl, sdl))

    fig, axes = plt.subplots(1, 2, figsize=(11, 4.6))
    for ax, cas, idx in ((axes[0], "cas du groupe (-s 100, 20 pas)", 3),
                         (axes[1], "cas long (-s 100 -n 60)", 5)):
        noms = [g[0] for g in groupes]
        vals = [g[idx] for g in groupes]
        errs = [g[idx + 1] for g in groupes]
        couleurs = [g[2] for g in groupes]
        x = np.arange(len(noms))
        ax.bar(x, vals, yerr=errs, color=couleurs, capsize=4)
        ax.set_xticks(x)
        ax.set_xticklabels(noms, rotation=15, ha="right")
        ax.set_ylabel("t_total (s)")
        ax.set_title(cas)
        for xi, v in zip(x, vals):
            ax.text(xi, v, f"{v:.2f}", ha="center", va="bottom", fontsize=8)
        ax.set_ylim(0, max(vals) * 1.18)
    fig.suptitle("sosieMD, CPU 6 réservé, options du groupe, médianes de 5 exécutions alternées (barres : écart-type)")
    fig.tight_layout()
    out = os.path.join(RACINE, "docs", "graphique_versions.png")
    fig.savefig(out, dpi=140)
    print("écrit", out)

    lignes = []
    for label, version, color, mg, sg, ml, sl in groupes:
        lignes.append(dict(version=version, libelle=label, cas="groupe", t_total_mediane=mg, t_total_ecart_type=sg))
        lignes.append(dict(version=version, libelle=label, cas="long", t_total_mediane=ml, t_total_ecart_type=sl))
    data = pd.DataFrame(lignes)
    csvout = os.path.join(RACINE, "docs", "mesures", "graphique_versions.csv")
    data.to_csv(csvout, index=False)
    print("écrit", csvout)

if __name__ == "__main__":
    main()
