#!/usr/bin/env python3
"""Phase D : construit sosieMD avec d'autres options de compilation que celles du groupe.

Le Makefile du dépôt n'est pas modifié : CXX et CXXFLAGS sont passés à make en
ligne de commande (le Makefile les utilise aussi à l'édition de liens, ce que LTO
et PGO demandent). Les sources sont extraites de code/ par git archive :
  origine : l'étiquette origine ;
  recu    : l'étiquette recu (version reçue par ce tour) ;
  finale  : HEAD (dernier commit ; l'arbre de travail doit être propre).

Binaires : travail/phaseD/<version>_<variante>/sosieMD, copiés dans
travail/bin/D_<version>_<variante>.

PGO (GCC) : construction instrumentée (-fprofile-generate), une exécution
d'entraînement sur un cas différent des cas mesurés (500 000 atomes, 60 pas, sur
un cœur autre que le 6), puis reconstruction avec -fprofile-use.

Usage : phase_d.py [--versions origine,recu,finale] [--variantes groupe,inline,...]
"""
import argparse
import os
import shutil
import subprocess
import sys

RACINE = os.path.expanduser("~/sosieMD")
CODE = os.path.join(RACINE, "code")
TRAVAIL = os.path.join(RACINE, "travail", "phaseD")
BIN = os.path.join(RACINE, "travail", "bin")
ENTREE = os.path.join(RACINE, "outils", "entrees", "in.param_analyse")

GROUPE = "-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer"
LIBRE = "-Ofast -g -march=native -funroll-loops"            # mise en ligne libre, pointeur de cadre libre
CLANG = "-O3 -ffast-math -g -march=native -funroll-loops"  # clang : -Ofast y est déclaré obsolète

# nom : (compilateur, options, PGO)
VARIANTES = {
    "groupe": ("g++", GROUPE, False),
    "inline": ("g++", LIBRE, False),
    "lto": ("g++", LIBRE + " -flto=auto", False),
    "pgo": ("g++", LIBRE + " -flto=auto", True),
    "clang": ("clang++", CLANG, False),
    "clang_lto": ("clang++", CLANG + " -flto=thin", False),
}
ENTRAINEMENT = ["-i", ENTREE, "-s", "50", "-n", "60"]
CPU_ENTRAINEMENT = "4"  # pas le CPU 6, réservé aux mesures


def extraire(version, dest):
    ref = {"origine": "origine", "recu": "recu", "finale": "HEAD"}[version]
    if os.path.exists(dest):
        shutil.rmtree(dest)
    os.makedirs(dest)
    a = subprocess.run(["git", "-C", CODE, "archive", ref], check=True, capture_output=True).stdout
    subprocess.run(["tar", "-x", "-C", dest], input=a, check=True)


def make(d, cxx, options):
    r = subprocess.run(["make", "-B", "-j8", f"CXX={cxx}", f"CXXFLAGS={options}"], cwd=d,
                       capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit(f"ECHEC de la compilation dans {d} ({cxx} {options}) :\n{r.stderr[-3000:]}")
    return [l for l in r.stderr.splitlines() if "warning" in l]


def construire(version, nom):
    cxx, options, pgo = VARIANTES[nom]
    d = os.path.join(TRAVAIL, f"{version}_{nom}")
    extraire(version, d)
    if pgo:
        make(d, cxx, options + " -fprofile-generate -fprofile-update=single")
        r = subprocess.run(["taskset", "-c", CPU_ENTRAINEMENT, "./sosieMD"] + ENTRAINEMENT, cwd=d,
                           capture_output=True, text=True)
        if r.returncode != 0:
            sys.exit(f"ECHEC de l'entraînement PGO ({version}) :\n{r.stderr[-2000:]}")
        avert = make(d, cxx, options + " -fprofile-use")
    else:
        avert = make(d, cxx, options)
    dest = os.path.join(BIN, f"D_{version}_{nom}")
    shutil.copy(os.path.join(d, "sosieMD"), dest)
    print(f"{version:8} {nom:10} {cxx:8} {options}{' + PGO' if pgo else ''} -> {dest}")
    for l in avert:
        print(f"    avertissement : {l}")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--versions", default="origine,recu,finale")
    p.add_argument("--variantes", default=",".join(VARIANTES))
    a = p.parse_args()
    if subprocess.run(["git", "-C", CODE, "status", "--porcelain"], capture_output=True, text=True).stdout.strip():
        print("attention : code/ contient des modifications non validées (la version finale est HEAD)")
    os.makedirs(TRAVAIL, exist_ok=True)
    for version in a.versions.split(","):
        for nom in a.variantes.split(","):
            construire(version, nom)


if __name__ == "__main__":
    main()
