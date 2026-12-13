#!/usr/bin/env python3
"""Recopie dans docs/ les extraits texte utiles d'un dossier d'expérience ONE-View.

usage : extraire_maqao.py <dossier_experience> <dossier_destination> [n_boucles]

Produit dans la destination (jamais les pages d'environnement env*) :
  metriques_globales.txt  métriques globales (global_metrics.csv), sans les textes d'aide
  boucles.txt             expert_loops.csv trié par couverture (colonnes principales)
  fonctions.txt           lprof_functions.csv (fonctions, temps, couverture)
  diagnostics.txt         évaluations de ONE-View (summary_0/1/2.json)
  cqa_boucle_<id>.txt     rapport CQA en texte des n_boucles boucles les plus coûteuses (défaut 6)
  expert_loops.csv, global_metrics.csv, lprof_loops.csv, lprof_functions.csv : copies brutes
"""
import json
import os
import re
import shutil
import subprocess
import sys

import pandas as pd

ICI = os.path.dirname(os.path.abspath(__file__))


def lire_json(chemin):
    s = open(chemin).read()
    s = re.sub(r",(\s*[}\]])", r"\1", s)  # ONE-View laisse des virgules finales
    return json.loads(s, strict=False)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    xp, dest = sys.argv[1], sys.argv[2]
    n = int(sys.argv[3]) if len(sys.argv) > 3 else 6
    os.makedirs(dest, exist_ok=True)
    run = os.path.join(xp, "shared", "run_0")
    lp = os.path.join(xp, "shared", "lprof_run_0")
    for src in [os.path.join(run, "expert_loops.csv"), os.path.join(run, "global_metrics.csv"),
                os.path.join(lp, "lprof_loops.csv"), os.path.join(lp, "lprof_functions.csv")]:
        shutil.copy(src, dest)

    g = pd.read_csv(os.path.join(run, "global_metrics.csv"), sep=";")
    with open(os.path.join(dest, "metriques_globales.txt"), "w") as f:
        for _, l in g.iterrows():
            if l["metric"] in ("compilation_flags",):
                f.write(f"{l['metric']:<45} {str(l['value'])[:200]}...\n")
                continue
            f.write(f"{l['metric']:<45} {l['value']!s:<20} {'' if pd.isna(l['color']) else l['color']}"
                    f"  {'' if pd.isna(l['details']) else l['details']}\n")

    b = pd.read_csv(os.path.join(run, "expert_loops.csv"), sep=";")
    b = b.sort_values("Coverage (% app. time)", ascending=False)
    cols = ["ID", "Level", "Coverage (% app. time)", "Time w.r.t. Wall Time (s)", "Number of paths",
            "Vectorization Ratio (%)", "Vectorization Efficiency (%)", "CQA cycles",
            "CQA cycles if fully vectorized", "Speedup if fully vectorized", "Speedup if FP arith vectorized",
            "Speedup if no scalar integer", "Source Location"]
    with open(os.path.join(dest, "boucles.txt"), "w") as f:
        t = b[cols].copy()
        t["Source Location"] = t["Source Location"].str.slice(0, 90)
        f.write(t.to_string(index=False) + "\n")

    fo = pd.read_csv(os.path.join(lp, "lprof_functions.csv"), sep=";")
    with open(os.path.join(dest, "fonctions.txt"), "w") as f:
        f.write(fo.to_string(index=False, max_colwidth=70) + "\n")

    with open(os.path.join(dest, "diagnostics.txt"), "w") as f:
        for nom in ("summary_0.json", "summary_1.json"):
            for r in lire_json(os.path.join(run, nom))["report"]:
                f.write(f"[{r['status']} {r['score']}/{r['max_score']}] {r['text']}\n")
        for r in lire_json(os.path.join(run, "summary_2.json"))["report"]:
            f.write(f"\n== {r['id_str']} : {r['analysis']}\n")
            for gr in r["issues"]:
                for i in gr["issues"]:
                    f.write(f"   {gr['id_str']} | {i['code']} | {i['analysis']}\n")

    ids = [int(str(x).split()[-1]) for x in b["ID"].head(n)]
    for i in ids:
        out = subprocess.run([sys.executable, os.path.join(ICI, "cqa_texte.py"), xp, str(i), "--chemins"],
                             capture_output=True, text=True)
        with open(os.path.join(dest, f"cqa_boucle_{i}.txt"), "w") as f:
            f.write(out.stdout or out.stderr)
    print(f"extraits écrits dans {dest} (boucles CQA : {ids})")


if __name__ == "__main__":
    main()
