#!/usr/bin/env python3
"""Convertit les rapports CQA d'un dossier d'expérience ONE-View en texte lisible.

usage : cqa_texte.py <dossier_experience> <boucle|fonction> [...] > sortie.txt
  boucle   : numéro de boucle MAQAO (ex. 20) -> static_data/cqa/<binaire>_20_text.json
  fonction : fct_<n> (ex. fct_15)            -> static_data/cqa/fct_<binaire>_15_text.json
  (<binaire> est le nom du fichier exécutable profilé)

Pour chaque objet : en-tête, puis la section moyenne (AVG, ou unique si un seul
chemin) et, si l'option --chemins est donnée, chaque chemin. Dans chaque section :
'gain', 'potential', 'hint' (conseils de CQA) et 'expert' (métriques détaillées).
"""
import glob
import json
import os
import sys


def lire(chemin):
    with open(chemin) as f:
        return json.loads(f.read(), strict=False)["_cqa_text_report"]


def bloc(section, titre, sortie):
    if not section:
        return
    for cle in ("header", "brief", "gain", "potential", "hint", "expert"):
        for e in section.get(cle, []) or []:
            if isinstance(e, str):
                sortie.append(f"[{titre}/{cle}] {e}")
                continue
            sortie.append(f"[{titre}/{cle}] {e.get('title', '')}")
            for k in ("txt", "details", "workaround"):
                if e.get(k):
                    sortie.append(f"  <{k}>\n" + "\n".join("    " + l for l in str(e[k]).splitlines()))


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    chemins = "--chemins" in sys.argv
    if len(args) < 2:
        sys.exit(__doc__)
    xp, objets = args[0], args[1:]
    for o in objets:
        cqa = os.path.join(xp, "static_data", "cqa")
        if o.startswith("fct_"):
            trouves = glob.glob(os.path.join(cqa, f"fct_*_{o[4:]}_text.json"))
        else:
            trouves = [c for c in glob.glob(os.path.join(cqa, f"*_{o}_text.json"))
                       if not os.path.basename(c).startswith("fct_")]
        if len(trouves) != 1:
            sys.exit(f"rapport CQA introuvable ou ambigu pour {o} : {trouves}")
        nom = os.path.basename(trouves[0])
        r = lire(trouves[0])
        sortie = [f"==================== CQA {o} ({nom}) ===================="]
        commun = r.get("common", {})
        for e in commun.get("header", []) or []:
            sortie.append(f"[en-tête] {e if isinstance(e, str) else e.get('txt', e)}")
        sortie.append(f"[nombre de chemins] {commun.get('nb_paths', 1)}")
        if "AVG" in r:
            bloc(r["AVG"], "moyenne des chemins", sortie)
        elif r.get("paths"):
            bloc(r["paths"][0], "chemin unique", sortie)
        if chemins and len(r.get("paths", [])) > 1:
            for i, p in enumerate(r["paths"]):
                bloc(p, f"chemin {i + 1}", sortie)
        print("\n".join(sortie) + "\n")


if __name__ == "__main__":
    main()
