#!/usr/bin/env python3
"""Graphique du temps par version retenue, à partir d'une seule série de mesures.

Lit docs/mesures/series.csv (format de outils/mesurer.sh), garde la série donnée
(défaut : finale) et, pour chaque cas et chaque version, la médiane des
exécutions de t_force, t_neigh, t_other (barres empilées : t_total), avec l'écart
type de t_total en barre d'erreur.

Écrit :
  docs/mesures/graphique_versions.csv  (données du graphique)
  docs/graphique_versions.png          (graphique)

Usage : graphique.py [--serie finale]
"""
import argparse
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import pandas as pd  # noqa: E402

DOCS = os.path.expanduser("~/sosieMD/docs")

# ordre et libellés des versions (nom dans la série -> libellé court)
VERSIONS = [
    ("origine", "origine"),
    ("it01", "it01 sans saut"),
    ("it02", "it02 AVX2"),
    ("it03", "it03 Vec3 ×4"),
    ("it04", "it04 boucle unique"),
    ("it05", "it05 candidats"),
    ("it06", "it06 balayage AVX2"),
    ("it07", "it07 demi-pas"),
    ("it08", "it08 zéro de f"),
    ("it09", "it09 préparation"),
    ("it10", "it10 noyau d_k"),
    ("it11", "it11 facteur w"),
    ("it12", "it12 bords AVX2"),
    ("finale", "finale (HEAD)"),
    ("finale_libre", "finale, options libres"),
]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--serie", default="finale")
    a = p.parse_args()

    d = pd.read_csv(os.path.join(DOCS, "mesures", "series.csv"))
    d = d[d["serie"] == a.serie]
    if d.empty:
        raise SystemExit(f"série {a.serie} absente de series.csv")
    ordre = [v for v, _ in VERSIONS if v in set(d["version"])]
    libelle = dict(VERSIONS)

    g = d.groupby(["cas", "version"])
    stats = g[["t_total", "t_force", "t_neigh", "t_other", "init_s"]].median()
    stats["t_total_std"] = g["t_total"].std()
    stats["n"] = g["t_total"].count()
    stats = stats.reset_index()
    stats.to_csv(os.path.join(DOCS, "mesures", "graphique_versions.csv"), index=False, float_format="%.4f")

    cas = [c for c in ("groupe", "long") if c in set(stats["cas"])]
    fig, axes = plt.subplots(len(cas), 1, figsize=(11, 4.2 * len(cas)), squeeze=False)
    for ax, c in zip(axes[:, 0], cas):
        s = stats[stats["cas"] == c].set_index("version").loc[ordre]
        x = range(len(ordre))
        bas = [0.0] * len(ordre)
        for col, nom, coul in [("t_force", "t_force (forces)", "#4472c4"),
                               ("t_neigh", "t_neigh (liste de voisins)", "#ed7d31"),
                               ("t_other", "t_other (intégration, reste)", "#a5a5a5")]:
            ax.bar(x, s[col], bottom=bas, color=coul, label=nom, width=0.7)
            bas = [b + v for b, v in zip(bas, s[col])]
        ax.errorbar(x, s["t_total"], yerr=s["t_total_std"], fmt="none", ecolor="black", capsize=3, lw=1)
        for xi, t in zip(x, s["t_total"]):
            ax.text(xi, t, f"{t:.2f}", ha="center", va="bottom", fontsize=7.5)
        ref = s.loc["origine", "t_total"] if "origine" in s.index else None
        titre = {"groupe": "cas du groupe (-s 100, 4 M atomes, 20 pas)",
                 "long": "cas long (-s 100 -n 60, 4 M atomes, 60 pas)"}[c]
        if ref:
            fin = s.loc["finale", "t_total"] if "finale" in s.index else s["t_total"].iloc[-1]
            titre += f" : origine {ref:.2f} s → livrée {fin:.2f} s (×{ref / fin:.2f})"
        ax.set_title(titre, fontsize=10)
        ax.set_ylabel("t_total, médiane (s)")
        ax.set_xticks(list(x))
        ax.set_xticklabels([libelle[v] for v in ordre], rotation=35, ha="right", fontsize=8)
        ax.grid(axis="y", alpha=0.3)
        ax.legend(fontsize=8, loc="upper right")
    n = int(stats["n"].min())
    fig.suptitle("sosieMD : temps des itérations (PERF_SUMMARY) par version retenue\n"
                 f"série « {a.serie} », {n} exécutions par version et par cas, alternées, CPU 6 "
                 "(Core Ultra 9 275HX), un thread ; barre d'erreur : écart type de t_total", fontsize=10)
    fig.tight_layout()
    sortie = os.path.join(DOCS, "graphique_versions.png")
    fig.savefig(sortie, dpi=130)
    print(f"écrit : {sortie} et docs/mesures/graphique_versions.csv")


if __name__ == "__main__":
    main()
