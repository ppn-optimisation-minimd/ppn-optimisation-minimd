#!/usr/bin/env python3
"""Contrôle final du relais : version livrée (dernier tag) contre l'origine.

Recompile les deux versions depuis le dépôt central (options du Makefile, et
version portable -march=x86-64), puis compare, pour une batterie d'entrées :
  - la sortie complète, colonnes de temps exclues (texte identique attendu) ;
  - l'écart relatif maximal sur T, U, P ;
  - le code de retour et le message d'erreur (entrées invalides).
Écrit verif/CONTROLE_FINAL.md.  Usage : controle_final.py [tag]  (défaut : dernier tour)
"""
import os, re, subprocess, sys, tempfile, shutil
from concurrent.futures import ThreadPoolExecutor

R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEPOT = f"{R}/depot"
ENT = f"{R}/outils/entrees"
tags = subprocess.run(["git", "-C", DEPOT, "tag"], capture_output=True, text=True).stdout.split()
TAG = sys.argv[1] if len(sys.argv) > 1 else sorted(t for t in tags if t.startswith("tour"))[-1]
W = tempfile.mkdtemp(prefix="controle_final_")


def construire(ref, nom, portable=False):
    d = f"{W}/src_{nom}"
    subprocess.run(["git", "-C", DEPOT, "worktree", "add", "--detach", "-f", d, ref],
                   check=True, capture_output=True)
    cmd = ["make", "-C", d, "-j8"]
    if portable:
        mk = open(f"{d}/Makefile").read()
        open(f"{d}/Makefile", "w").write(mk.replace("-march=native", "-march=x86-64"))
    r = subprocess.run(cmd, capture_output=True, text=True)
    b = f"{d}/sosieMD"
    if r.returncode or not os.path.exists(b):
        sys.exit(f"compilation de {nom} impossible :\n{r.stderr[-2000:]}")
    if portable:
        n = subprocess.run(f"objdump -d {b} | grep -c ymm", shell=True, capture_output=True, text=True).stdout.strip()
        print(f"{nom} : {n} instruction(s) ymm")
    return b


# fichiers d'entrée variés, dérivés de in.a10 (paramètres changés)
def derive(nom, remplacements):
    lignes = open(f"{ENT}/in.a10").read().split("\n")
    for i, nouv in remplacements.items():
        lignes[i] = nouv
    p = f"{W}/in.{nom}"
    open(p, "w").write("\n".join(lignes))
    return p


V = {
    "thermo1": derive("thermo1", {13: "1              thermo"}),
    "reneigh1": derive("reneigh1", {11: "1              reneighboring every this many steps"}),
    "skin0": derive("skin0", {12: "2.5 0.0        force cutoff and neighbor skin"}),
    "cut3": derive("cut3", {12: "3.0 0.30       force cutoff and neighbor skin"}),
    "chaud": derive("chaud", {9: "5.0            initial temperature", 10: "0.6            density"}),
    "dense": derive("dense", {10: "1.1            density"}),
    "dt_petit": derive("dt_petit", {8: "0.001          timestep size"}),
    "eps_sigma": derive("eps_sigma", {5: "2.0 1.2        LJ parameters (epsilon and sigma; COMD: 0.167 / 2.315)"}),
    "thermo0": derive("thermo0", {13: "0              thermo"}),
}
open(f"{W}/in.vide", "w").write("")
open(f"{W}/in.tronque", "w").write("\n".join(open(f"{ENT}/in.a10").read().split("\n")[:6]))

CAS = [
    ("defaut_court", ["-n", "5"]),
    ("groupe_s10_n50", ["-i", f"{ENT}/in.param_analyse", "-s", "10", "-n", "50"]),
    ("param_s8_n100", ["-i", f"{ENT}/in.param", "-s", "8", "-n", "100"]),
    ("f2_n50", ["-i", f"{ENT}/in.f2", "-n", "50"]),
    ("a10_s2_n100", ["-i", f"{ENT}/in.a10", "-s", "2", "-n", "100"]),
    ("a10_s3_n300", ["-i", f"{ENT}/in.a10", "-s", "3", "-n", "300"]),
    ("a10_s5_n200", ["-i", f"{ENT}/in.a10", "-s", "5", "-n", "200"]),
    ("a10_s9_n200", ["-i", f"{ENT}/in.a10", "-s", "9", "-n", "200"]),
    ("a10_nx_seul", ["-i", f"{ENT}/in.a10", "-nx", "6", "-n", "100"]),
    ("a10_nxnynz", ["-i", f"{ENT}/in.a10", "-nx", "5", "-ny", "9", "-nz", "4", "-n", "200"]),
    ("a10_s_et_nz", ["-i", f"{ENT}/in.a10", "-s", "6", "-nz", "3", "-n", "100"]),
    ("a10_n0", ["-i", f"{ENT}/in.a10", "-s", "4", "-n", "0"]),
    ("a10_n1", ["-i", f"{ENT}/in.a10", "-s", "4", "-n", "1"]),
] + [(f"var_{k}", ["-i", p, "-s", "5", "-n", "200"]) for k, p in V.items()] + [
    ("aide", ["-h"]),
    ("fichier_absent", ["-i", f"{W}/absent.in", "-s", "4"]),
    ("fichier_vide", ["-i", f"{W}/in.vide", "-s", "4"]),
    ("fichier_tronque", ["-i", f"{W}/in.tronque", "-s", "4"]),
    ("option_inconnue", ["-z", "3"]),
    ("n_sans_valeur", ["-n"]),
    ("n_negatif", ["-i", f"{ENT}/in.a10", "-s", "4", "-n", "-5"]),
    ("s_zero", ["-i", f"{ENT}/in.a10", "-s", "0", "-n", "5"]),
    ("n_texte", ["-i", f"{ENT}/in.a10", "-s", "4", "-n", "abc"]),
]

NUM = re.compile(r"^-?\d+(\.\d+)?([eE][-+]?\d+)?$")


def normaliser(texte):
    """Retire les colonnes de temps : dernière colonne des lignes thermo, ligne PERF_SUMMARY."""
    out, thermo = [], []
    for l in texte.splitlines():
        c = l.split()
        if "PERF_SUMMARY" in l:
            out.append(" ".join(c[:4]) + " <temps>")
        elif len(c) == 5 and all(NUM.match(x) for x in c):
            out.append(" ".join(c[:4]) + " <temps>")
            thermo.append([float(x) for x in c[:4]])
        else:
            out.append(l)
    return "\n".join(out), thermo


def executer(b, args):
    try:
        r = subprocess.run([b] + args, capture_output=True, text=True, timeout=600, cwd=W)
        return r.returncode, r.stdout, r.stderr
    except subprocess.TimeoutExpired:
        return "timeout", "", ""


def comparer(nom, args, bo, bl):
    (co, so, eo), (cl, sl, el) = executer(bo, args), executer(bl, args)
    no, to = normaliser(so)
    nl, tl = normaliser(sl)
    ecart = 0.0
    for a, b in zip(to, tl):
        for x, y in zip(a[1:], b[1:]):
            if x != y:
                ecart = max(ecart, abs(x - y) / max(abs(x), 1e-300))
    eo_n = eo.replace(bo, "BIN"); el_n = el.replace(bl, "BIN")
    return dict(nom=nom, args=" ".join(a.replace(W + "/", "").replace(ENT + "/", "") for a in args),
                code=(co, cl), sortie_identique=(no == nl), erreur_identique=(eo_n == el_n),
                pas=(len(to), len(tl)), ecart=ecart, diff_ex=(no, nl) if no != nl else None,
                err_ex=(eo_n[:200], el_n[:200]))


def main():
    print(f"contrôle final : origine contre {TAG}, dossier {W}")
    bo = construire("origine", "origine")
    bl = construire(TAG, "livree")
    bp = construire(TAG, "portable", portable=True)
    res = {}
    for nomb, b in (("natif", bl), ("portable", bp)):
        with ThreadPoolExecutor(6) as ex:
            res[nomb] = list(ex.map(lambda c: comparer(c[0], c[1], bo, b), CAS))
    log = subprocess.run(["git", "-C", DEPOT, "log", "--format=%h %s", f"origine..{TAG}"],
                         capture_output=True, text=True).stdout.strip().splitlines()
    sans_cat = [l for l in log if not re.search(r"\[(stricte|tolérante|correction)\]", l)]
    tol = [l for l in log if "[tolérante]" in l]
    mk_o = subprocess.run(["git", "-C", DEPOT, "show", "origine:Makefile"], capture_output=True, text=True).stdout
    mk_l = subprocess.run(["git", "-C", DEPOT, "show", f"{TAG}:Makefile"], capture_output=True, text=True).stdout
    fl = lambda m: re.search(r"^CXXFLAGS.*$", m, re.M).group(0) if re.search(r"^CXXFLAGS.*$", m, re.M) else "?"

    L = [f"# Contrôle final du relais : `{TAG}` contre `origine`", "",
         "Les deux versions sont recompilées depuis le dépôt central. Pour chaque entrée, la sortie complète est comparée, "
         "colonnes de temps exclues, ainsi que le code de retour et le message d'erreur.", "",
         "## Options de compilation", "",
         f"- origine : `{fl(mk_o)}`", f"- livrée : `{fl(mk_l)}`",
         f"- identiques : {'oui' if fl(mk_o) == fl(mk_l) else '**non**'}", "",
         "## Commits depuis l'origine", "",
         f"- {len(log)} commits ; sans catégorie annoncée : {len(sans_cat)} ; tolérants : {len(tol)}"]
    L += [f"  - {l}" for l in sans_cat]
    for nomb in ("natif", "portable"):
        r = res[nomb]
        ok = sum(1 for x in r if x["sortie_identique"] and x["erreur_identique"] and x["code"][0] == x["code"][1])
        L += ["", f"## Entrées et sorties, version {nomb}", "",
              f"**{ok} cas sur {len(r)} identiques** (sortie, erreur et code de retour).", "",
              "| Cas | Arguments | Code (orig./livrée) | Lignes thermo | Sortie identique | Erreur identique | Écart rel. max T, U, P |",
              "|---|---|---|---|---|---|---|"]
        for x in r:
            L.append(f"| {x['nom']} | `{x['args']}` | {x['code'][0]} / {x['code'][1]} | {x['pas'][0]} / {x['pas'][1]} | "
                     f"{'oui' if x['sortie_identique'] else '**non**'} | {'oui' if x['erreur_identique'] else '**non**'} | {x['ecart']:.1e} |")
        dif = [x for x in r if not (x["sortie_identique"] and x["erreur_identique"])]
        for x in dif[:6]:
            L += ["", f"Différence, `{x['nom']}` ({nomb}) :", "", "```"]
            if x["diff_ex"]:
                import difflib
                L += list(difflib.unified_diff(x["diff_ex"][0].splitlines(), x["diff_ex"][1].splitlines(),
                                               "origine", "livree", n=1, lineterm=""))[:20]
            if not x["erreur_identique"]:
                L += [f"erreur origine : {x['err_ex'][0]!r}", f"erreur livrée  : {x['err_ex'][1]!r}"]
            L.append("```")
    open(f"{R}/verif/CONTROLE_FINAL.md", "w").write("\n".join(L) + "\n")
    for d in ("origine", "livree", "portable"):
        subprocess.run(["git", "-C", DEPOT, "worktree", "remove", "--force", f"{W}/src_{d}"], capture_output=True)
    print("\n".join(L[:14]))
    for nomb in ("natif", "portable"):
        print(nomb, sum(1 for x in res[nomb] if x["sortie_identique"] and x["erreur_identique"] and x["code"][0] == x["code"][1]), "/", len(CAS))


main()
