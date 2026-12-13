#!/usr/bin/env python3
"""Graphique du temps t_total par version : origine, reçue, puis chaque version
retenue du tour 4 (it2 … it5, it5 = livrée).

Lit la série finale de docs/mesures/series.csv (produite par outils/mesurer.sh)
et écrit docs/graphique_versions.png et docs/mesures/graphique_versions.csv
(médiane, écart-type et nombre d'exécutions par version et par cas).

Usage : graphique.py [--serie finale_tour4]
"""
import argparse
import os

import matplotlib
import pandas as pd

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

RACINE = os.path.expanduser("~/sosieMD")
CSV = os.path.join(RACINE, "docs", "mesures", "series.csv")

# (nom dans le CSV, étiquette)
VERSIONS = [
    ("origine", "origine"),
    ("recu", "reçue"),
    ("it2", "it2\nintégration"),
    ("it3", "it3\ncolonnes"),
    ("it4", "it4\nw⁴"),
    ("it5", "it5\ncellules\n(livrée)"),
]
CAS = [("groupe", "cas du groupe (-s 100, 20 pas)"), ("long", "cas long (-s 100 -n 60)")]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--serie", default="finale_tour4")
    a = p.parse_args()

    df = pd.read_csv(CSV)
    df = df[df.serie == a.serie]
    lignes = []
    for version, label in VERSIONS:
        for cas, _ in CAS:
            d = df[(df.version == version) & (df.cas == cas)]["t_total"]
            if d.empty:
                raise SystemExit(f"pas de mesure de {version} ({cas}) dans la série {a.serie}")
            lignes.append({"version": version, "cas": cas, "n": len(d), "mediane_s": d.median(),
                           "ecart_type_s": d.std(ddof=1)})
    out = pd.DataFrame(lignes)
    out.to_csv(os.path.join(RACINE, "docs", "mesures", "graphique_versions.csv"), index=False,
               float_format="%.4f")

    fig, axes = plt.subplots(1, 2, figsize=(11, 4.5))
    couleurs = ["#7f7f7f", "#1f77b4", "#ff7f0e", "#d62728", "#9467bd", "#2ca02c"]
    for ax, (cas, titre) in zip(axes, CAS):
        d = out[out.cas == cas].set_index("version")
        x = range(len(VERSIONS))
        meds = [d.loc[v, "mediane_s"] for v, _ in VERSIONS]
        sds = [d.loc[v, "ecart_type_s"] for v, _ in VERSIONS]
        ax.bar(x, meds, 0.6, yerr=sds, capsize=3, color=couleurs)
        ref = d.loc["recu", "mediane_s"]
        for i, m in enumerate(meds):
            ax.text(i, m + sds[i], f"{m:.2f} s\n{(m / ref - 1) * 100:+.1f} %" if i > 1 else f"{m:.2f} s",
                    ha="center", va="bottom", fontsize=7)
        ax.set_xticks(list(x))
        ax.set_xticklabels([lab for _, lab in VERSIONS], fontsize=7)
        ax.set_ylabel("t_total (s)")
        ax.set_title(titre, fontsize=9)
        ax.grid(axis="y", alpha=0.3)
        ax.set_ylim(0, max(meds) * 1.15)
    n = int(out.n.min())
    fig.suptitle(f"sosieMD — t_total par version (médiane ± écart-type, {n} exécutions alternées, CPU 6, "
                 f"options du groupe ; % contre la version reçue)", fontsize=9)
    fig.tight_layout()
    fig.savefig(os.path.join(RACINE, "docs", "graphique_versions.png"), dpi=150)
    print("écrit docs/graphique_versions.png et docs/mesures/graphique_versions.csv")


if __name__ == "__main__":
    main()
