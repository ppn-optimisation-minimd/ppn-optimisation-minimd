#!/usr/bin/env python3
"""Non-régression de sosieMD : la version de travail contre la version `origine`.

Les deux versions sont compilées avec les mêmes options (par défaut celles du
groupe, celles du Makefile au commit `origine`), dans des copies sous
travail/nonreg/ : le répertoire code/ n'est pas touché. Chaque cas est lancé
avec les deux binaires ; on compare T, U et P à chaque pas affiché.

  catégorie stricte   : pas 0 identique à l'affichage, puis écart relatif <= 1e-6
  catégorie tolérante : écart relatif <= 1e-2 à tous les pas (y compris le pas 0)

Cas couverts : cas du groupe et cas long (4 M d'atomes), cas de valider.sh,
boîte non cubique, petites boîtes (jusqu'à 4 atomes : images multiples),
fichiers de contrôle de outils/entrees/, -n 0, interface (aide, erreurs, codes
de retour), et une compilation portable (-march=x86-64, sans AVX2) sur des cas
courts. Les sorties de la référence sont mises en cache (elles ne dépendent que
des options et des arguments).

usage :
  nonreg.py                       # catégorie stricte, options du groupe
  nonreg.py --extra -DSOSIE_XXX   # variante tolérante : -D ajouté au candidat seul
  nonreg.py --rapide              # sans les deux cas à 4 M d'atomes (mise au point)
  nonreg.py --code DIR            # autre arbre source candidat
  nonreg.py --toutes              # stricte, puis chaque variante de VARIANTES_TOLERANTES
Code de retour : 0 si tous les cas passent, 1 sinon.
Les exécutions tournent sur les cœurs autres que le CPU 6 (affinité héritée).
"""
import argparse
import concurrent.futures as cf
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time

RACINE = os.path.expanduser("~/sosieMD")
CODE = os.path.join(RACINE, "code")
E = os.path.join(RACINE, "outils", "entrees")
TRAVAIL = os.path.join(RACINE, "travail", "nonreg")
OPTIONS_GROUPE = "-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer"

PA = ["-i", f"{E}/in.param_analyse"]
A10 = ["-i", f"{E}/in.a10"]
# Entrées ajoutées au tour 4 (docs/entrees/) : liste refaite à chaque pas et affichage
# seulement au début et à la fin ; liste refaite tous les 3 pas et affichage tous les 7.
D = os.path.join(RACINE, "docs", "entrees")

# (nom, arguments, compilation) ; compilation : "natif" (options données) ou "portable"
CAS = [
    ("groupe",            PA + ["-s", "100"], "natif"),
    ("long",              PA + ["-s", "100", "-n", "60"], "natif"),
    ("valider_s10_n1",    PA + ["-s", "10", "-n", "1"], "natif"),
    ("valider_s10_n100",  PA + ["-s", "10", "-n", "100"], "natif"),
    ("valider_s20_n200",  PA + ["-s", "20", "-n", "200"], "natif"),
    ("a10_s20_n200",      A10 + ["-s", "20", "-n", "200"], "natif"),
    ("a10_s40_n60",       A10 + ["-s", "40", "-n", "60"], "natif"),
    ("noncubique",        PA + ["-nx", "10", "-ny", "12", "-nz", "14", "-n", "100"], "natif"),
    ("noncubique_a10",    A10 + ["-nx", "10", "-ny", "12", "-nz", "14", "-n", "100"], "natif"),
    ("petite_s4",         PA + ["-s", "4", "-n", "20"], "natif"),
    ("petite_s4_a10",     A10 + ["-s", "4", "-n", "100"], "natif"),
    ("petite_s2_a10",     A10 + ["-s", "2", "-n", "50"], "natif"),
    ("petite_s1_a10",     A10 + ["-s", "1", "-n", "50"], "natif"),
    ("entree_a10",        A10, "natif"),
    ("entree_param",      ["-i", f"{E}/in.param"], "natif"),
    ("entree_param_a10",  ["-i", f"{E}/in.param", "-s", "12", "-n", "40"], "natif"),
    ("entree_f2",         ["-i", f"{E}/in.f2"], "natif"),
    ("entree_f2_nx7_ny5", ["-i", f"{E}/in.f2", "-nx", "7", "-ny", "5", "-n", "60"], "natif"),
    # Cas longs (200-300 pas) ajoutés au tour 3 : la vérification indépendante du
    # tour 2 (VERIF.md) y fait échouer la variante -DSOSIE_ELAGUE (écart max
    # 3,2e-01) alors que les cas du tour 2 (<= 200 pas, boîtes cubiques) passaient.
    ("a10_s16_n300",      A10 + ["-s", "16", "-n", "300"], "natif"),
    ("param_s12_n200",    ["-i", f"{E}/in.param", "-s", "12", "-n", "200"], "natif"),
    ("f2_n200",           ["-i", f"{E}/in.f2", "-n", "200"], "natif"),
    ("noncub_a10_14107",  A10 + ["-nx", "14", "-ny", "10", "-nz", "7", "-n", "200"], "natif"),
    ("petite_a10_s3_n200", A10 + ["-s", "3", "-n", "200"], "natif"),
    ("petite_a10_s4_n200", A10 + ["-s", "4", "-n", "200"], "natif"),
    # Tour 4 : intervalles de reconstruction et d'affichage différents de ceux de outils/entrees/
    ("k1_t0_s6",          ["-i", f"{D}/in.k1_t0", "-s", "6", "-n", "50"], "natif"),
    ("k3_t7_s8",          ["-i", f"{D}/in.k3_t7", "-s", "8", "-n", "100"], "natif"),
    ("k3_t7_nx9_ny5_nz7", ["-i", f"{D}/in.k3_t7", "-nx", "9", "-ny", "5", "-nz", "7", "-n", "60"], "natif"),
    ("n0",                PA + ["-s", "4", "-n", "0"], "natif"),
    ("defaut_s8",         ["-s", "8", "-n", "20"], "natif"),   # fichier d'entrée par défaut
    ("portable_a10_s10",  A10 + ["-s", "10", "-n", "100"], "portable"),
    ("portable_s4",       PA + ["-s", "4", "-n", "20"], "portable"),
    ("portable_f2",       ["-i", f"{E}/in.f2"], "portable"),
    ("portable_noncub",   A10 + ["-nx", "10", "-ny", "12", "-nz", "14", "-n", "40"], "portable"),
    ("portable_k3_t7",    ["-i", f"{D}/in.k3_t7", "-s", "6", "-n", "40"], "portable"),
]
GROS = {"groupe", "long"}

# Variantes tolérantes livrées : option de compilation à ajouter au candidat (tour 4).
# --toutes les vérifie l'une après l'autre, après la catégorie stricte.
VARIANTES_TOLERANTES = []

# Interface : sortie standard, sortie d'erreur et code de retour doivent être identiques.
INTERFACE = [
    ("aide", ["-h"]),
    ("aide_apres_n", ["-n", "5", "-h"]),
    ("option_inconnue", ["-x"]),
    ("valeur_manquante", ["-n"]),
    ("entier_invalide", ["-n", "abc"]),
    ("entier_suffixe", ["-s", "4x"]),
    ("fichier_absent", ["-i", "/nonexistent"]),
    ("taille_nulle", ["-s", "0"]),
    ("pas_negatifs", ["-n", "-1"]),
    ("trop_atomes", ["-s", "1000"]),
]


def h(*parts):
    return hashlib.sha1("\x00".join(parts).encode()).hexdigest()[:12]


def options_portables(options):
    o = re.sub(r"-march=\S+", "", options)
    return " ".join(o.split() + ["-march=x86-64"])


def copier_sources(src, dst, git_ref=None):
    """Copie l'arbre source (fichiers suivis et non ignorés) ; git_ref : une étiquette à extraire."""
    if os.path.exists(dst):
        shutil.rmtree(dst)
    os.makedirs(dst)
    if git_ref:
        a = subprocess.run(["git", "-C", src, "archive", git_ref], check=True, capture_output=True).stdout
        subprocess.run(["tar", "-x", "-C", dst], input=a, check=True)
        return
    if not os.path.exists(os.path.join(src, ".git")):
        # arbre hors dépôt (copie d'expérience) : tout sauf les produits de compilation
        shutil.rmtree(dst)
        shutil.copytree(src, dst, ignore=shutil.ignore_patterns("build", "sosieMD"))
        return
    fichiers = subprocess.run(["git", "-C", src, "ls-files", "-co", "--exclude-standard"],
                              check=True, capture_output=True, text=True).stdout.split()
    for f in fichiers:
        if not os.path.exists(os.path.join(src, f)):
            continue  # supprimé mais pas encore validé
        os.makedirs(os.path.dirname(os.path.join(dst, f)), exist_ok=True)
        shutil.copy2(os.path.join(src, f), os.path.join(dst, f))


def compiler(src, nom, options):
    d = os.path.join(TRAVAIL, "build", f"{nom}_{h(options)}")
    if os.path.exists(d):
        shutil.rmtree(d)
    shutil.copytree(src, d)
    r = subprocess.run(["make", "-B", "-j8", f"CXXFLAGS={options}"], cwd=d, capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit(f"ECHEC de la compilation de {nom} ({options}) :\n{r.stderr[-3000:]}")
    avert = [l for l in r.stderr.splitlines() if "warning" in l]
    return os.path.join(d, "sosieMD"), avert


def executer(binaire, args, rundir):
    t = time.time()
    r = subprocess.run([binaire] + args, cwd=rundir, capture_output=True, text=True, timeout=1800)
    return dict(stdout=r.stdout, stderr=r.stderr, rc=r.returncode, duree=time.time() - t)


def executer_ref(binaire, options, nom, args, rundir):
    cle = os.path.join(TRAVAIL, "refcache", h(options, *args) + ".json")
    if os.path.exists(cle):
        with open(cle) as f:
            return json.load(f)
    r = executer(binaire, args, rundir)
    os.makedirs(os.path.dirname(cle), exist_ok=True)
    with open(cle, "w") as f:
        json.dump(dict(r, cas=nom, options=options, args=args), f)
    return r


def thermo(sortie):
    """Lignes « pas T U P temps » : liste de (pas, [T, U, P] en texte)."""
    lignes = []
    for l in sortie.splitlines():
        c = l.split()
        if len(c) == 5 and re.fullmatch(r"\d+", c[0]):
            lignes.append((int(c[0]), c[1:4]))
    return lignes


def perf(sortie):
    for l in sortie.splitlines():
        if "PERF_SUMMARY" in l:
            return l.split()
    return None


def comparer(ref, cand, tol, stricte):
    """Renvoie (ok, écart relatif max, message)."""
    if ref["rc"] != 0:
        return False, 0.0, f"la référence échoue (code {ref['rc']}) : cas à écarter"
    if cand["rc"] != ref["rc"]:
        return False, 0.0, f"code de retour {cand['rc']} au lieu de {ref['rc']} : {cand['stderr'][-300:]}"
    entete = lambda s: [l for l in s.splitlines() if l.startswith("# ")]
    if entete(cand["stdout"]) != entete(ref["stdout"]):
        return False, 0.0, "lignes d'en-tête différentes"
    pr, pc = perf(ref["stdout"]), perf(cand["stdout"])
    if pc is None or pr[:4] != pc[:4] or len(pr) != len(pc):
        return False, 0.0, f"ligne PERF_SUMMARY absente ou différente : {pc}"
    tr, tc = thermo(ref["stdout"]), thermo(cand["stdout"])
    if [p for p, _ in tr] != [p for p, _ in tc]:
        return False, 0.0, f"pas affichés différents : {[p for p, _ in tc]} au lieu de {[p for p, _ in tr]}"
    ecart_max, fautes = 0.0, []
    for (pas, vr), (_, vc) in zip(tr, tc):
        for nom, a, b in zip("TUP", vr, vc):
            ecart = abs(float(b) - float(a)) / abs(float(a)) if float(a) != 0 else abs(float(b))
            ecart_max = max(ecart_max, ecart)
            ok = (a == b) if (pas == 0 and stricte) else ecart <= tol * (1 + 1e-9)
            if not ok:
                fautes.append(f"pas {pas} {nom} : {b} au lieu de {a} (écart {ecart:.1e})")
    if fautes:
        return False, ecart_max, "; ".join(fautes[:4])
    return True, ecart_max, f"{len(tr)} pas comparés"


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--code", default=CODE, help="arbre source candidat (défaut : code/)")
    p.add_argument("--options", default=OPTIONS_GROUPE, help="options de compilation communes")
    p.add_argument("--extra", default="", help="options ajoutées au candidat seul (variante tolérante)")
    p.add_argument("--tolerante", action="store_true", help="tolérance 1e-2 (implicite avec --extra)")
    p.add_argument("--rapide", action="store_true", help="sans les cas à 4 M d'atomes")
    p.add_argument("-j", type=int, default=4, help="exécutions simultanées (défaut 4)")
    p.add_argument("--binaire", default=None,
                   help="binaire candidat natif déjà construit (phase D : autres options, PGO, clang) ; "
                        "le candidat portable est construit depuis --code avec les options portables")
    p.add_argument("--toutes", action="store_true",
                   help="catégorie stricte puis chaque variante de VARIANTES_TOLERANTES (1e-2)")
    a = p.parse_args()

    if a.toutes:
        base = [sys.executable, os.path.abspath(__file__), "--code", a.code, "--options", a.options, "-j", str(a.j)]
        base += ["--rapide"] if a.rapide else []
        bilan = []
        for extra in [""] + VARIANTES_TOLERANTES:
            r = subprocess.run(base + ([f"--extra={extra}"] if extra else []))
            bilan.append((extra or "(stricte)", r.returncode))
        print("\nBilan --toutes :")
        for nom, rc in bilan:
            print(f"  {nom:<30} {'REUSSIE' if rc == 0 else 'ECHEC'}")
        sys.exit(1 if any(rc for _, rc in bilan) else 0)

    stricte = not (a.tolerante or a.extra)
    tol = 1e-6 if stricte else 1e-2
    opt_nat = a.options
    opt_port = options_portables(a.options)
    cand_nat = " ".join([opt_nat, a.extra]).strip()
    cand_port = " ".join([opt_port, a.extra]).strip()
    print(f"Non-régression, catégorie {'stricte (1e-6)' if stricte else 'tolérante (1e-2)'}")
    print(f"  options communes : {opt_nat}\n  candidat         : {a.binaire or cand_nat}\n  portable         : {cand_port}")

    os.makedirs(TRAVAIL, exist_ok=True)
    src_ref = os.path.join(TRAVAIL, "src_origine")
    if not os.path.exists(os.path.join(src_ref, "Makefile")):
        copier_sources(CODE, src_ref, git_ref="origine")
    src_cand = os.path.join(TRAVAIL, "src_candidat")
    copier_sources(a.code, src_cand)

    bins = {}
    for cle, src, nom, opt in [(("ref", "natif"), src_ref, "origine", opt_nat),
                               (("ref", "portable"), src_ref, "origine", opt_port),
                               (("cand", "natif"), src_cand, "candidat", cand_nat),
                               (("cand", "portable"), src_cand, "candidat", cand_port)]:
        binaire = os.path.join(TRAVAIL, "build", f"{nom}_{h(opt)}", "sosieMD")
        if nom == "origine" and os.path.exists(binaire):
            bins[cle] = binaire
            continue
        if cle == ("cand", "natif") and a.binaire:
            bins[cle] = os.path.abspath(a.binaire)
            continue
        bins[cle], avert = compiler(src, nom, opt)
        for l in avert:
            print(f"  avertissement ({nom}) : {l}")
    dis = subprocess.run(["objdump", "-d", "--no-show-raw-insn", bins[("cand", "portable")]],
                         capture_output=True, text=True).stdout
    n_ymm = dis.count("%ymm")
    print(f"  binaire portable du candidat : {n_ymm} instructions sur registres ymm (attendu : 0)")
    ok_portable = n_ymm == 0

    rundir = os.path.join(TRAVAIL, "run")
    os.makedirs(rundir, exist_ok=True)
    shutil.copy(os.path.join(src_ref, "in.param_analyse"), rundir)  # fichier par défaut (-i absent)

    cas = [c for c in CAS if not (a.rapide and c[0] in GROS)]
    taches = {}
    with cf.ThreadPoolExecutor(max_workers=a.j) as ex:
        # les gros cas d'abord, pour qu'ils tournent en parallèle des petits
        for nom, args, comp in cas:
            opt_ref = opt_nat if comp == "natif" else opt_port
            taches[nom] = (ex.submit(executer_ref, bins[("ref", comp)], opt_ref, nom, args, rundir),
                           ex.submit(executer, bins[("cand", comp)], args, rundir))
        inter = {nom: (ex.submit(executer_ref, bins[("ref", "natif")], opt_nat, nom, args, rundir),
                       ex.submit(executer, bins[("cand", "natif")], args, rundir))
                 for nom, args in INTERFACE}

        echecs = 0 if ok_portable else 1
        print(f"\n{'cas':<20}{'résultat':<10}{'écart max':>10}  {'t_total réf.':>12}{'t_total cand.':>14}  détail")
        for nom, args, comp in cas:
            ref, cand = taches[nom][0].result(), taches[nom][1].result()
            ok, ecart, msg = comparer(ref, cand, tol, stricte)
            echecs += not ok
            tr = perf(ref["stdout"]) or [""] * 5
            tc = perf(cand["stdout"]) or [""] * 5
            print(f"{nom:<20}{'ok' if ok else 'ECHEC':<10}{ecart:>10.1e}  {tr[4]:>12}{tc[4]:>14}  {msg}")
        for nom, args in INTERFACE:
            ref, cand = inter[nom][0].result(), inter[nom][1].result()
            ok = all(ref[k] == cand[k] for k in ("stdout", "stderr", "rc"))
            echecs += not ok
            msg = f"code {cand['rc']}" + ("" if ok else f" (réf. {ref['rc']}) : {cand['stderr'][:120]!r}")
            print(f"{nom:<20}{'ok' if ok else 'ECHEC':<10}{'':>10}  {'':>12}{'':>14}  {msg}")

    print()
    if echecs:
        print(f"NON-REGRESSION EN ECHEC ({echecs} cas)")
        sys.exit(1)
    print(f"NON-REGRESSION REUSSIE ({len(cas) + len(INTERFACE)} cas, catégorie {'stricte' if stricte else 'tolérante'})")


if __name__ == "__main__":
    main()
