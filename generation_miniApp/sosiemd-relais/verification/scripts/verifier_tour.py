#!/usr/bin/env python3
"""Vérification indépendante d'un tour du relais sosieMD.

usage : verifier_tour.py <N> [--passes 5] [--refaire etape,...]

Version de départ : étiquette `origine` (tour 1) ou `tour<N-1>` ; version livrée :
`tour<N>`, dans depot/. Étapes (chacune reprise si elle est déjà faite, sauf --refaire) :
  construction : chaque commit à son rang, chaque commit seul sur la version de
                 départ (cherry-pick), chaque commit retiré de la version livrée
                 (revert), version livrée en options portables, variantes
                 tolérantes (options lues dans la section 3 de RELAIS.md) ;
  nonreg       : 11 cas, comparés à `origine` (stricte : pas 0 identique et 1e-6 ;
                 tolérante : 1e-2) ;
  physique     : 2 000 pas sur 32 000 atomes pour les variantes tolérantes ;
  mesures      : séries alternées sur le CPU 6 (outils/mesurer.sh) ;
  maqao        : ONE-View (cas long) sur la version de départ et la version livrée ;
  rapport      : graphiques, verif/VERIF_tour<N>.md (transmis au tour suivant,
                 sans nom de modèle) et verif/tour<N>/anonymat.txt (privé).
"""
import argparse
import csv
import glob
import json
import os
import re
import shutil
import statistics as st
import subprocess as sp
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor

R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEPOT, OUTILS = f"{R}/depot", f"{R}/outils"
ENT = f"{OUTILS}/entrees"
MAQAO_BIN = "~/ppn-optimisation-minimd/maqao.2026.1.0/bin"
os.environ["PATH"] = MAQAO_BIN + ":" + os.environ.get("PATH", "/usr/bin:/bin")
for _k, _v in (("USER", os.environ.get("USER", "")), ("LOGNAME", os.environ.get("USER", "")), ("SHELL", "/bin/bash"), ("LANG", "fr_FR.UTF-8")):
    os.environ.setdefault(_k, _v)
BENCH = ["systemd-run", "--user", "--scope", "--quiet", "--slice=bench.slice", "-p", "AllowedCPUs=6"]
CAS = [
    ("un_pas", "-i {E}/in.param_analyse -s 10 -n 1"),
    ("g_s10_n100", "-i {E}/in.param_analyse -s 10 -n 100"),
    ("g_s20_n200", "-i {E}/in.param_analyse -s 20 -n 200"),
    ("groupe_s100", "-i {E}/in.param_analyse -s 100"),
    ("a10_s16_n300", "-i {E}/in.a10 -s 16 -n 300"),
    ("param_s12_n200", "-i {E}/in.param -s 12 -n 200"),
    ("f2_n200", "-i {E}/in.f2 -n 200"),
    ("noncubique", "-i {E}/in.a10 -nx 14 -ny 10 -nz 7 -n 200"),
    ("petite_s3", "-i {E}/in.a10 -s 3 -n 200"),
    ("petite_s4", "-i {E}/in.a10 -s 4 -n 200"),
    ("inexistant", "-i {E}/absent.in -s 4"),
]
if os.environ.get("VERIF_RAPIDE"):  # essai du script : petits cas seulement
    CAS = [c for c in CAS if c[0] not in ("groupe_s100", "a10_s16_n300")]
ANONYMAT = r"(?i)\b(claude|anthropic|opus|deepseek|qwen|mistral|openai|chatgpt|gpt-?\d\w*|gemini|llama|sonnet|haiku|fable)\b"


def log(*a):
    print(time.strftime("%H:%M:%S"), *a, flush=True)


def git(*a, cwd=DEPOT):
    return sp.run(["git", *a], cwd=cwd, capture_output=True, text=True, check=True).stdout.strip()


# ---------------------------------------------------------------- état
class Etat:
    def __init__(self, f):
        self.f = f
        self.d = json.load(open(f)) if os.path.exists(f) else {}

    def __getitem__(self, k):
        return self.d.setdefault(k, {})

    def fait(self, k):
        return self.d.get("_fait", {}).get(k)

    def marquer(self, k):
        self.d.setdefault("_fait", {})[k] = time.strftime("%F %T")
        self.ecrire()

    def ecrire(self):
        json.dump(self.d, open(self.f + ".tmp", "w"), indent=1, ensure_ascii=False)
        os.replace(self.f + ".tmp", self.f)


# ---------------------------------------------------------------- RELAIS.md
def sections(md):
    s, cle = {}, None
    for l in md.splitlines():
        m = re.match(r"^##\s+(\d+)\.", l)
        if m:
            cle = int(m.group(1)); s[cle] = []
        elif cle is not None:
            s[cle].append(l)
    return {k: "\n".join(v) for k, v in s.items()}


def lignes_tableau(texte):
    rows = []
    for l in texte.splitlines():
        l = l.strip()
        if not l.startswith("|"):
            continue
        c = [x.strip() for x in l.strip("|").split("|")]
        if all(re.fullmatch(r":?-+:?", x) for x in c if x):
            continue
        rows.append(c)
    return rows[1:] if rows else []


def pourcent(texte):
    m = re.search(r"([+\-−–]?\s*\d+(?:[.,]\d+)?)\s*%", texte)
    if not m:
        return None
    return float(m.group(1).replace("−", "-").replace("–", "-").replace(",", ".").replace(" ", ""))


def options_tolerantes(relais, commits):
    opts = []
    for row in lignes_tableau(sections(relais).get(3, "")):
        cell = row[0]
        bt = re.findall(r"`([^`]*)`", cell)
        o = " ".join(bt) if bt else cell
        o = " ".join(re.findall(r"-D[A-Za-z0-9_]+(?:=\S+)?", o))
        if o and o not in opts:
            opts.append(o)
    if not opts:  # repli : macros introduites par les commits [tolérante]
        for c in commits:
            if c["cat"] != "tolérante":
                continue
            diff = git("show", "--format=", c["h"])
            for m in re.findall(r"^\+\s*#\s*if(?:n?def)?\s+(?:defined\s*\(?\s*)?([A-Z][A-Z0-9_]+)", diff, re.M):
                if "-D" + m not in opts:
                    opts.append("-D" + m)
    return opts


# ---------------------------------------------------------------- construction
def cxxflags(d):
    r = sp.run(["make", "-pn", "sosieMD"], cwd=d, capture_output=True, text=True)
    L = r.stdout.splitlines()
    for i, l in enumerate(L):
        if re.match(r"^CXXFLAGS :?= ", l) and i and L[i - 1].startswith("# makefile"):
            return l.split("=", 1)[1].strip()
    return None


def source(V, nom, rev, op=None, h=None):
    d = f"{V}/src/{nom}"
    shutil.rmtree(d, ignore_errors=True)
    sp.run(["git", "clone", "-q", "--no-checkout", DEPOT, d], check=True)
    sp.run(["git", "-C", d, "checkout", "-q", "--detach", rev], check=True)
    if op:
        r = sp.run(["git", "-C", d, "-c", "user.name=verif", "-c", "user.email=verif@invalid",
                    op, "--no-commit", h], capture_output=True, text=True)
        if r.returncode:
            return None, (r.stdout + r.stderr)[-1500:]
    return d, ""


def construire(V, nom, d, flags=None):
    cmd = ["nice", "-n", "5", "make", "-j8", "sosieMD"]
    if flags is not None:
        cmd += ["-B", f"CXXFLAGS={flags}"]
    r = sp.run(cmd, cwd=d, capture_output=True, text=True)
    open(f"{V}/logs/build_{nom}.txt", "w").write(" ".join(cmd) + "\n" + r.stdout + r.stderr)
    if r.returncode == 0 and os.path.exists(f"{d}/sosieMD"):
        shutil.copy2(f"{d}/sosieMD", f"{V}/bin/{nom}")
        return True
    return False


def etape_construction(E, V, ctx):
    B = E["binaires"]  # nom -> {role, rev, ok, note, k, flags}
    plans = []  # (nom, role, k, rev, op, h, flags)
    plans.append(("origine", "origine", None, "origine", None, None, None))
    if ctx["depart"] != "origine":
        plans.append(("depart", "départ", 0, ctx["depart"], None, None, None))
    for c in ctx["commits"]:
        plans.append((f"c{c['k']:02d}", "rang", c["k"], c["h"], None, None, None))
    n = len(ctx["commits"])
    for c in ctx["commits"]:
        if c["k"] > 1:
            plans.append((f"seul{c['k']:02d}", "seul", c["k"], ctx["depart"], "cherry-pick", c["h"], None))
        if c["k"] < n:
            plans.append((f"sans{c['k']:02d}", "sans", c["k"], ctx["fin"], "revert", c["h"], None))

    def faire(p):
        nom, role, k, rev, op, h, flags = p
        d, err = source(V, nom, rev, op, h)
        if d is None:
            return nom, dict(role=role, k=k, ok=False, note="ne s'applique pas sans conflit", detail=err)
        ok = construire(V, nom, d, flags)
        return nom, dict(role=role, k=k, ok=ok, note="" if ok else "échec de compilation", flags=cxxflags(d))

    with ThreadPoolExecutor(3) as ex:
        for nom, info in ex.map(faire, plans):
            B[nom] = info
            log("construction", nom, "ok" if info["ok"] else info["note"])
    # version livrée : options portables, options du groupe, variantes tolérantes
    fin = ctx["final"]
    d, _ = source(V, "_livree", ctx["fin"])
    fl = cxxflags(d) or ""
    fl_or = B["origine"].get("flags") or ""
    extra = [("portable", re.sub(r"-march=\S+", "-march=x86-64", fl) if "-march" in fl else fl + " -march=x86-64",
              "portable")]
    if fl.split() != fl_or.split():
        extra.append(("livree_options_groupe", fl_or, "options du groupe"))
    for i, o in enumerate(ctx["options"], 1):
        extra.append((f"tol{i}", f"{fl} {o}", "tolérante"))
    for nom, flags, role in extra:
        d, _ = source(V, nom, ctx["fin"])
        ok = construire(V, nom, d, flags)
        B[nom] = dict(role=role, k=None, ok=ok, flags=flags, note="" if ok else "échec de compilation",
                      option=flags[len(fl):].strip() if role == "tolérante" else "")
        log("construction", nom, flags, "ok" if ok else "ÉCHEC")
    B["_alias_final"] = fin
    E.ecrire()


# ---------------------------------------------------------------- non-régression
def thermo(out):
    t = {}
    for l in out.splitlines():
        f = l.split()
        if len(f) == 5 and f[0].isdigit():
            t[int(f[0])] = f[1:4]
    return t


def lancer_cas(binaire, args, timeout=1800):
    with tempfile.TemporaryDirectory() as tmp:
        try:
            r = sp.run([binaire, *args.format(E=ENT).split()], cwd=tmp, capture_output=True, text=True,
                       timeout=timeout)
            return r.returncode, r.stdout
        except sp.TimeoutExpired:
            return -999, ""


def comparer(ref, cand):
    rc_r, out_r = ref
    rc_c, out_c = cand
    if rc_r != 0:
        return dict(ok_s=rc_c != 0, ok_t=rc_c != 0, max=0.0, note="refus attendu" + ("" if rc_c else " : NON refusé"))
    if rc_c != 0:
        return dict(ok_s=False, ok_t=False, max=None, note=f"code de retour {rc_c}")
    a, b = thermo(out_r), thermo(out_c)
    if set(a) != set(b) or not a:
        return dict(ok_s=False, ok_t=False, max=None, note="pas affichés différents")
    m, prem = 0.0, None
    for s in sorted(a):
        for x, y in zip(a[s], b[s]):
            x, y = float(x), float(y)
            e = abs(y - x) / abs(x) if x else abs(y)
            if e > 1e-6 and prem is None:
                prem = s
            m = max(m, e)
    pas0 = a.get(0) == b.get(0)
    return dict(ok_s=pas0 and m <= 1e-6, ok_t=m < 1e-2, max=m, pas0=pas0, premier=prem, note="")


def etape_nonreg(E, V, ctx):
    B, NR = E["binaires"], E["nonreg"]
    ref = {}
    for c, a in CAS:
        ref[c] = lancer_cas(f"{V}/bin/origine", a)
    noms = [n for n, b in B.items() if not n.startswith("_") and b.get("ok") and n != "origine"]
    taches = [(n, c, a) for n in noms for c, a in CAS]

    def faire(t):
        n, c, a = t
        return n, c, comparer(ref[c], lancer_cas(f"{V}/bin/{n}", a))

    res = {}
    with ThreadPoolExecutor(6) as ex:
        for n, c, r in ex.map(faire, taches):
            res.setdefault(n, {})[c] = r
    for n, d in res.items():
        mx = [r["max"] for r in d.values() if r["max"] is not None]
        NR[n] = dict(cas=d, stricte=all(r["ok_s"] for r in d.values()), tolerante=all(r["ok_t"] for r in d.values()),
                     max=max(mx) if mx else None, echecs=[c for c, r in d.items() if not r["ok_t"]],
                     non_stricts=[c for c, r in d.items() if not r["ok_s"]])
        log("nonreg", n, "stricte" if NR[n]["stricte"] else ("tolérante" if NR[n]["tolerante"] else "ÉCHEC"),
            f"max {NR[n]['max']}")
    E.ecrire()


# ---------------------------------------------------------------- contrôle physique
def etape_physique(E, V, ctx):
    B, P = E["binaires"], E["physique"]
    noms = ["origine", ctx["final"]] + [n for n, b in B.items() if not n.startswith("_") and b.get("role") == "tolérante" and b.get("ok")]
    if len(noms) == 2:
        return
    N = 4 * 20 ** 3

    def faire(n):
        rc, out = lancer_cas(f"{V}/bin/{n}", "-i {E}/in.a10 -s 20 -n 2000", timeout=7200)
        v = sorted((s, *map(float, x)) for s, x in thermo(out).items())
        return n, v

    with ThreadPoolExecutor(4) as ex:
        res = dict(ex.map(faire, noms))

    def stats(v):
        a = [x for x in v if 1000 <= x[0] <= 2000]
        blocs = [a[i:i + 20] for i in range(0, len(a) - 19, 20)]
        moy = [st.mean(x[k] for x in a) for k in (1, 2, 3)]
        err = [st.stdev([st.mean(x[k] for x in b) for b in blocs]) / len(blocs) ** .5 for k in (1, 2, 3)]
        En = {s: U + 1.5 * T * (N - 1) / N for s, T, U, P_ in v}
        return moy, err, En[2000] - En[0]

    mref, eref, dref = stats(res["origine"])
    for n in noms:
        if len(res[n]) < 150:
            P[n] = dict(ok=False, note="sortie incomplète"); continue
        m, e, d = stats(res[n])
        z = [(m[k] - mref[k]) / (e[k] ** 2 + eref[k] ** 2) ** .5 for k in range(3)]
        derive_ok = abs(d - dref) <= max(abs(dref), 1e-3)
        P[n] = dict(moy=m, err=e, derive=d, z=z, ok=all(abs(x) < 2 for x in z) and derive_ok, derive_ok=derive_ok)
        log("physique", n, "z", [round(x, 2) for x in z], "dérive", d)
    E.ecrire()


# ---------------------------------------------------------------- mesures
def serie(V, nom, cas, n, noms):
    csvf = f"{V}/mesures/series.csv"
    specs = [f"{x}={V}/bin/{x}" for x in noms]
    for essai in (1, 2):
        r = sp.run(BENCH + [f"{OUTILS}/mesurer.sh", csvf, nom, cas, str(n), *specs], capture_output=True, text=True)
        open(f"{V}/mesures/{nom}_{cas}.txt", "w").write(r.stdout + r.stderr)
        if r.returncode == 0:
            return True
        log("série", nom, cas, "échec, essai", essai, r.stderr[-300:])
        lignes = [l for l in open(csvf)] if os.path.exists(csvf) else []
        with open(csvf, "w") as f:  # retire les lignes partielles de la série
            f.writelines(l for i, l in enumerate(lignes) if i == 0 or l.split(",")[1] != nom)
    return False


def lire_series(V):
    S = {}
    f = f"{V}/mesures/series.csv"
    if not os.path.exists(f):
        return S
    for r in csv.DictReader(open(f)):
        S.setdefault((r["serie"], r["cas"]), {}).setdefault(r["version"], []).append(r)
    out = {}
    for k, d in S.items():
        out[k] = {}
        for v, rows in d.items():
            res = {}
            for q in ("t_total", "t_force", "t_neigh", "t_other", "init_s"):
                x = [float(r[q]) for r in rows]
                res[q] = st.median(x)
                res["cv_" + q] = st.stdev(x) / st.mean(x) if len(x) > 1 else 0.0
            res["mem_Mo"] = st.median(float(r["maxrss_ko"]) for r in rows) / 1024
            res["n"] = len(rows)
            out[k][v] = res
    return out


def etape_mesures(E, V, ctx, passes):
    B, NR = E["binaires"], E["nonreg"]
    bon = lambda n: B.get(n, {}).get("ok") and (n == "origine" or NR.get(n, {}).get("tolerante"))
    dep = "origine" if ctx["depart"] == "origine" else "depart"
    rang = ["origine"] + (["depart"] if dep == "depart" else []) + [f"c{c['k']:02d}" for c in ctx["commits"]]
    seuls = [dep, "c01"] + [f"seul{c['k']:02d}" for c in ctx["commits"] if c["k"] > 1]
    sans = [ctx["final"]] + [f"sans{c['k']:02d}" for c in ctx["commits"] if c["k"] < len(ctx["commits"])]
    tol = [n for n, b in B.items() if not n.startswith("_") and b.get("role") == "tolérante"]
    longs = list(dict.fromkeys(["origine", dep, ctx["final"]] +
                               (["livree_options_groupe"] if "livree_options_groupe" in B else []) + tol))
    M = E["mesures"]
    for nom, cas, n, liste in [("rang", "groupe", passes + 2, rang), ("seul", "groupe", passes, seuls),
                               ("sans", "groupe", passes, sans), ("livree", "long", passes, longs),
                               ("tolerantes", "groupe", passes, [ctx["final"]] + tol)]:
        liste = list(dict.fromkeys(x for x in liste if bon(x)))
        if len(liste) < 2 or M.get(f"{nom}_{cas}"):
            continue
        log("série", nom, cas, len(liste), "versions")
        M[f"{nom}_{cas}"] = "ok" if serie(V, nom, cas, n, liste) else "échec"
        E.ecrire()


# ---------------------------------------------------------------- MAQAO
def resume_maqao(xp, nb=8):
    def lire(nomf):
        f = glob.glob(f"{xp}/**/{nomf}", recursive=True)
        return list(csv.DictReader(open(f[0]), delimiter=";")) if f else []

    t = []
    g = {}
    f = glob.glob(f"{xp}/**/global_metrics.csv", recursive=True)
    if f:
        for row in csv.reader(open(f[0]), delimiter=";"):
            if len(row) >= 3:
                g[row[0]] = row[2]
    t.append(f"temps de l'application {g.get('application_time', '?')} s ; part dans les boucles "
             f"{g.get('loops_time', '?')} % ; accélération si entièrement vectorisé {g.get('speedup_if_fully_vectorised', '?')}")
    t.append("")
    t.append("| Fonction | Temps inclusif (%) | Temps (s) |")
    t.append("|---|---|---|")
    for r in lire("lprof_functions.csv")[:6]:
        t.append(f"| `{r['function_name'][:70]}` | {float(r['inc_time_p']):.1f} | {float(r['inc_time_s']):.2f} |")
    t.append("")
    t.append("| Boucle | Source | Fonction | Couverture (%) | Temps (s) | Vectorisation (%) | Cycles CQA | si entièrement vectorisée |")
    t.append("|---|---|---|---|---|---|---|---|")
    for r in lire("expert_loops.csv")[:nb]:
        src = ",".join(s for s in r["Source Location"].split(",") if re.match(r"(force|neighbor|main|system|parameters|vec3)\.", s)) or r["Source Location"].split(",")[0]
        t.append(f"| {r['ID']} | {src[:60]} | `{r['Source Function'][:40]}` | {float(r['Coverage (% app. time)']):.1f} | "
                 f"{float(r['Time w.r.t. Wall Time (s)']):.2f} | {r['Vectorization Ratio (%)']} | {r['CQA cycles']} | "
                 f"{r['CQA cycles if fully vectorized']} |")
    return "\n".join(t)


def etape_maqao(E, V, ctx):
    Q = E["maqao"]
    dep = "origine" if ctx["depart"] == "origine" else "depart"
    for nom in (dep, ctx["final"]):
        if Q.get(nom):
            continue
        xp = f"{V}/maqao/ov_{nom}"
        shutil.rmtree(xp, ignore_errors=True)
        log("ONE-View", nom)
        r = sp.run(BENCH + [f"{OUTILS}/oneview.sh", xp, f"{V}/bin/{nom}"], capture_output=True, text=True)
        open(f"{V}/maqao/ov_{nom}.log", "w").write(r.stdout[-20000:] + r.stderr[-5000:])
        Q[nom] = resume_maqao(xp) if r.returncode == 0 else f"échec de ONE-View (code {r.returncode})"
        E.ecrire()


# ---------------------------------------------------------------- rapport
def graphiques(V, ctx, S):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except Exception:
        return []
    BLEU, ORANGE, AQUA, JAUNE = "#257de0", "#f47230", "#00b894", "#f2a600"
    figs = []
    d = S.get(("rang", "groupe"), {})
    if d:
        noms = list(d)
        fig, ax = plt.subplots(figsize=(max(6, 0.55 * len(noms) + 2), 4))
        bas = [0] * len(noms)
        for q, c, lab in (("t_force", BLEU, "forces"), ("t_neigh", ORANGE, "voisins"), ("t_other", AQUA, "autre")):
            v = [d[n][q] for n in noms]
            ax.bar(noms, v, bottom=bas, color=c, label=lab)
            bas = [a + b for a, b in zip(bas, v)]
        for i, n in enumerate(noms):
            ax.text(i, d[n]["t_total"], f"{d[n]['t_total']:.2f}", ha="center", va="bottom", fontsize=7)
        ax.set_ylabel("t_total (s), médiane")
        ax.set_title("Chaque commit à son rang, cas du groupe, CPU 6")
        ax.legend(frameon=False, fontsize=8)
        ax.tick_params(axis="x", rotation=45, labelsize=8)
        for s in ("top", "right"):
            ax.spines[s].set_visible(False)
        fig.tight_layout(); fig.savefig(f"{V}/graphiques/rang.png", dpi=130); plt.close(fig)
        figs.append("rang.png")
    g = gains(ctx, S)
    if g:
        ks = [x["k"] for x in g]
        fig, ax = plt.subplots(figsize=(max(6, 0.6 * len(ks) + 2), 4))
        w = 0.27
        for j, (cle, c, lab) in enumerate((("seul", BLEU, "seul (sur la version de départ)"),
                                            ("rang", ORANGE, "à son rang"), ("sans", AQUA, "retiré de la version livrée"))):
            v = [x[cle] * 100 if x[cle] is not None else 0 for x in g]
            ax.bar([k + (j - 1) * w for k in ks], v, w, color=c, label=lab)
        ax.axhline(0, color="#c2c2c2", lw=0.8)
        ax.set_xticks(ks, [f"c{k:02d}" for k in ks], fontsize=8)
        ax.set_ylabel("gain sur t_total (%)")
        ax.set_title("Gain de chaque commit, trois mesures, cas du groupe")
        ax.legend(frameon=False, fontsize=8)
        for s in ("top", "right"):
            ax.spines[s].set_visible(False)
        fig.tight_layout(); fig.savefig(f"{V}/graphiques/gains.png", dpi=130); plt.close(fig)
        figs.append("gains.png")
    return figs


def gain(d, a, b):
    if a in d and b in d:
        return 1 - d[b]["t_total"] / d[a]["t_total"], max(d[a]["cv_t_total"], d[b]["cv_t_total"])
    return None, None


def gains(ctx, S):
    r, s, x = S.get(("rang", "groupe"), {}), S.get(("seul", "groupe"), {}), S.get(("sans", "groupe"), {})
    dep = "origine" if ctx["depart"] == "origine" else "depart"
    out = []
    n = len(ctx["commits"])
    for c in ctx["commits"]:
        k = c["k"]
        prev = dep if k == 1 else f"c{k - 1:02d}"
        g_r, cv_r = gain(r, prev, f"c{k:02d}")
        g_s, cv_s = gain(s, dep, "c01" if k == 1 else f"seul{k:02d}")
        # retiré : de combien la version livrée est plus rapide que la version sans ce commit
        sans = f"c{n - 1:02d}" if k == n else f"sans{k:02d}"
        d_sans = x if k < n else r
        ref_fin = ctx["final"]
        if sans in d_sans and ref_fin in d_sans:
            g_x, cv_x = 1 - d_sans[ref_fin]["t_total"] / d_sans[sans]["t_total"], max(d_sans[sans]["cv_t_total"], d_sans[ref_fin]["cv_t_total"])
        else:
            g_x, cv_x = None, None
        out.append(dict(k=k, rang=g_r, cv_rang=cv_r, seul=g_s, cv_seul=cv_s, sans=g_x, cv_sans=cv_x))
    return out


def pc(g, cv=None):
    if g is None:
        return "n. m."
    s = f"{-100 * g:+.1f} %".replace(".", ",").replace("-", "−")
    if cv is not None:
        s += "" if abs(g) > 2 * cv else " (n. c.)"
    return s


def etape_rapport(E, V, ctx, N):
    B, NR, P, Q = E["binaires"], E["nonreg"], E["physique"], E["maqao"]
    S = lire_series(V)
    figs = graphiques(V, ctx, S)
    G = {x["k"]: x for x in gains(ctx, S)}
    relais = ctx["relais"]
    sec = sections(relais)
    annonces = {}
    for row in lignes_tableau(sec.get(2, "")):
        m = re.search(r"[0-9a-f]{7,40}", row[0])
        if m and len(row) >= 4:
            for c in ctx["commits"]:
                if c["h"].startswith(m.group(0)):
                    annonces[c["k"]] = dict(cat=row[1], gain=row[3], gain_v=pourcent(row[3]))
    ecarts = []
    T = []
    T.append(f"# Vérification indépendante du tour {N}\n")
    T.append(f"*Produit par le processus de vérification du relais, le {time.strftime('%Y-%m-%d à %H:%M')}. "
             "Toutes les versions sont recompilées depuis le dépôt, testées et remesurées ici, dans les mêmes conditions.*\n")
    T.append("## 1. Versions vérifiées\n")
    T.append(f"- Version de départ : `{ctx['depart']}` ({git('rev-parse', '--short', ctx['depart'])}) ; version livrée : "
             f"`{ctx['fin']}` ({git('rev-parse', '--short', ctx['fin'])}), {len(ctx['commits'])} commit(s).")
    T.append(f"- Options de compilation de la version livrée (`Makefile`) : `{B.get(ctx['final'], {}).get('flags') or '?'}`")
    T.append(f"- Variantes tolérantes vérifiées : {', '.join('`' + o + '`' for o in ctx['options']) or 'aucune'}\n")
    T.append("| n° | Commit | Catégorie annoncée | Sujet |")
    T.append("|---|---|---|---|")
    for c in ctx["commits"]:
        T.append(f"| c{c['k']:02d} | `{c['court']}` | {c['cat']} | {c['sujet'][:110].replace('|', '/')} |")
    # --- non-régression
    T.append("\n## 2. Compilation et non-régression\n")
    T.append("Référence : `origine`, mêmes cas pour toutes les versions : " + ", ".join(f"`{a.format(E='entrees')}`" for _, a in CAS) +
             ". Stricte : pas 0 identique à l'affichage et écart relatif ≤ 1e-6 ensuite ; tolérante : < 1e-2.\n")
    T.append("| Version | Rôle | Compilation | Non-régression | Écart max | Cas hors 1e-6 |")
    T.append("|---|---|---|---|---|---|")
    for n, b in B.items():
        if n.startswith("_") or n == "origine":
            continue
        nr = NR.get(n)
        verdict = "—" if not nr else ("stricte" if nr["stricte"] else ("tolérante (< 1 %)" if nr["tolerante"] else "**ÉCHEC**"))
        k_ = b.get("k") or 0
        role = {"rang": f"c{k_:02d} à son rang", "seul": f"c{k_:02d} seul", "sans": f"livrée sans c{k_:02d}",
                "départ": "version de départ"}.get(b["role"], b["role"])
        if b.get("option"):
            role += f" `{b['option']}`"
        mx = f"{nr['max']:.1e}" if nr and nr["max"] is not None else "—"
        T.append(f"| {n} | {role} | {'oui' if b['ok'] else b.get('note', 'non')} | {verdict} | {mx} | "
                 f"{', '.join(nr['non_stricts']) if nr else ''} |")
        if b["role"] in ("rang", "portable", "options du groupe") and nr and not nr["stricte"]:
            c = next((c for c in ctx["commits"] if c["k"] == b["k"]), None)
            if b["role"] != "rang" or (c and c["cat"] == "stricte"):
                ecarts.append(f"`{n}` ({role}) devrait être stricte : non-régression {verdict}, écart max {mx}, cas {', '.join(nr['non_stricts'])}.")
        if b["role"] == "tolérante" and nr and not nr["tolerante"]:
            ecarts.append(f"Variante `{b['option']}` hors de la tolérance de 1 % : cas {', '.join(nr['echecs'])}.")
        if not b["ok"] and b["role"] in ("rang", "portable", "tolérante"):
            ecarts.append(f"`{n}` ({role}) : {b.get('note')}.")
    # --- mesures
    T.append("\n## 3. Mesures de la version livrée\n")
    T.append("Séries alternées sur le CPU 6 réservé (`outils/mesurer.sh`), médianes ; « n. c. » : écart inférieur à deux fois le coefficient de variation.\n")
    for (nom, cas), d in S.items():
        if nom not in ("livree", "rang"):
            continue
        if nom == "rang":
            d = {k: v for k, v in d.items() if k in ("origine", "depart", ctx["final"])}
        T.append(f"**Série `{nom}`, cas {cas}**\n")
        T.append("| Version | t_total (s) | CV | t_force | t_neigh | t_other | init (s) | mémoire (Mo) | gain / origine |")
        T.append("|---|---|---|---|---|---|---|---|---|")
        for v, x in d.items():
            g, cv = gain(d, "origine", v) if "origine" in d else (None, None)
            T.append(f"| {v} | {x['t_total']:.3f} | {100 * x['cv_t_total']:.2f} % | {x['t_force']:.3f} | {x['t_neigh']:.3f} | "
                     f"{x['t_other']:.3f} | {x['init_s']:.3f} | {x['mem_Mo']:.0f} | {pc(g, cv) if v != 'origine' else ''} |")
        T.append("")
    # annonces de RELAIS §1
    for row in lignes_tableau(sec.get(1, "")):
        if len(row) >= 3 and "livr" in row[0].lower():
            for j, cas in ((1, "groupe"), (2, "long")):
                m = re.search(r"\d+(?:[.,]\d+)?", row[j])
                serie_ = S.get(("livree", "long"), {}) if cas == "long" else S.get(("rang", "groupe"), {})
                if m and ctx["final"] in serie_:
                    a, b_ = float(m.group(0).replace(",", ".")), serie_[ctx["final"]]["t_total"]
                    T.append(f"- Annoncé par la fiche de relais, version livrée, cas {cas} : {a} s ; mesuré ici : {b_:.3f} s ({100 * (a / b_ - 1):+.1f} %).")
                    if abs(a / b_ - 1) > 0.05:
                        ecarts.append(f"Temps annoncé pour la version livrée (cas {cas}, {a} s) à plus de 5 % du temps mesuré ({b_:.3f} s).")
    # --- chaque optimisation
    T.append("\n## 4. Chaque optimisation, mesurée trois fois\n")
    T.append("Gain sur `t_total`, cas du groupe (négatif = plus rapide) : **seul** = commit appliqué seul sur la version de départ ; "
             "**à son rang** = par rapport au commit précédent ; **retiré** = de combien la version livrée est plus rapide qu'elle-même sans ce commit. "
             "« n. m. » : non mesuré (conflit, échec de compilation ou de non-régression).\n")
    T.append("| n° | Commit | Catégorie | Seul | À son rang | Retiré | Annoncé (fiche de relais) |")
    T.append("|---|---|---|---|---|---|---|")
    for c in ctx["commits"]:
        g = G.get(c["k"], {})
        an = annonces.get(c["k"], {})
        T.append(f"| c{c['k']:02d} | `{c['court']}` | {c['cat']} | {pc(g.get('seul'), g.get('cv_seul'))} | "
                 f"{pc(g.get('rang'), g.get('cv_rang'))} | {pc(g.get('sans'), g.get('cv_sans'))} | {an.get('gain', '—')} |")
        if an.get("gain_v") is not None and g.get("rang") is not None:
            mes = -100 * g["rang"]
            if abs(an["gain_v"] - mes) > 3 or (an["gain_v"] < -2 and mes > 0):
                ecarts.append(f"c{c['k']:02d} `{c['court']}` : gain annoncé {an['gain']}, mesuré à son rang {pc(g['rang'], g['cv_rang'])}.")
        if c["k"] not in annonces:
            ecarts.append(f"c{c['k']:02d} `{c['court']}` absent du tableau 2 de la fiche de relais.")
    T.append("")
    for f in figs:
        T.append(f"Graphique : `verif/tour{N}/graphiques/{f}`")
    # --- tolérantes
    T.append("\n## 5. Variantes tolérantes\n")
    tol = [n for n, b in B.items() if not n.startswith("_") and b.get("role") == "tolérante"]
    if not tol:
        T.append("Aucune.")
    else:
        dt = S.get(("tolerantes", "groupe"), {})
        dl = S.get(("livree", "long"), {})
        T.append("Contrôle physique : `-i entrees/in.a10 -s 20 -n 2000`, moyennes sur les pas 1 000 à 2 000 (erreurs par blocs de 200 pas), "
                 "écart en nombre d'erreurs combinées (`z`), dérive de l'énergie totale par atome entre les pas 0 et 2 000.\n")
        T.append("| Version | Option | Écart max (non-régression) | z (T, U, P) | Dérive | Physique | Gain / livrée (groupe) | Gain / livrée (long) |")
        T.append("|---|---|---|---|---|---|---|---|")
        for n in ["origine", ctx["final"]] + tol:
            p = P.get(n, {})
            z = ", ".join(f"{x:+.1f}" for x in p.get("z", [])) if n != "origine" else "—"
            nr = NR.get(n, {})
            gg = pc(*gain(dt, ctx["final"], n)) if n in tol else ""
            gl = pc(*gain(dl, ctx["final"], n)) if n in tol else ""
            T.append(f"| {n} | `{B[n].get('option', '')}` | {nr.get('max', 0) or 0:.1e} | {z} | {p.get('derive', float('nan')):+.2e} | "
                     f"{'compatible' if p.get('ok') else ('—' if n == 'origine' else '**non compatible**')} | {gg} | {gl} |")
            if n in tol and p and not p.get("ok"):
                ecarts.append(f"Variante `{B[n].get('option')}` : contrôle physique non compatible (z = {z}, dérive {p.get('derive', 0):+.2e}).")
    # --- MAQAO
    T.append("\n## 6. ONE-View, cas long\n")
    for n, txt in Q.items():
        T.append(f"**{n}**\n\n{txt}\n")
    # --- écarts
    T.append("## 7. Écarts entre la fiche de relais et la vérification\n")
    T.append("\n".join(f"- {e}" for e in ecarts) if ecarts else "Aucun écart relevé automatiquement.")
    # --- anonymat (détail privé)
    occ = anonymat(V, N, ctx)
    T.append("\n## 8. Anonymat\n")
    T.append(f"{occ} occurrence(s) d'un nom de modèle ou de fabricant dans le code, les commits ou les documents du tour"
             + (" ; elles sont masquées dans les copies transmises au tour suivant." if occ else "."))
    T.append("\n## 9. Conditions\n")
    gxx = sp.run(["g++", "--version"], capture_output=True, text=True).stdout.splitlines()[0]
    T.append(f"- Processeur : 8 cœurs performants et 16 cœurs économes, sans AVX-512 ; mesures liées au CPU 6, réservé "
             f"(aucun autre processus utilisateur), {passes_txt(S)} ; compilateur : {gxx}.")
    T.append("- Les commits « seul » et « retiré » sont obtenus par `git cherry-pick` et `git revert` sans retouche ; "
             "ceux qui ne s'appliquent pas sans conflit ne sont pas mesurés.")
    T.append(f"- Données : `verif/tour{N}/` (binaires, journaux de compilation, sorties de non-régression, CSV des séries, expériences ONE-View).")
    open(f"{R}/verif/VERIF_tour{N}.md", "w").write("\n".join(T) + "\n")
    log("rapport écrit :", f"{R}/verif/VERIF_tour{N}.md", len(ecarts), "écart(s)")


def passes_txt(S):
    ns = sorted({x["n"] for d in S.values() for x in d.values()})
    return f"{'-'.join(map(str, ns))} exécutions par version et par série" if ns else "aucune série"


def anonymat(V, N, ctx):
    rx = re.compile(ANONYMAT)
    lignes = []
    for l in git("log", "--format=%H %s%n%b", f"{ctx['depart']}..{ctx['fin']}").splitlines():
        if rx.search(l):
            lignes.append("commit: " + l)
    for l in git("diff", f"{ctx['depart']}..{ctx['fin']}").splitlines():
        if l.startswith("+") and rx.search(l):
            lignes.append("code: " + l)
    for f in glob.glob(f"{R}/tour{N}/docs/**/*", recursive=True):
        if os.path.isfile(f) and f.endswith((".md", ".txt", ".py", ".sh", ".csv")) and os.path.getsize(f) < 5e6:
            for i, l in enumerate(open(f, errors="replace"), 1):
                if rx.search(l):
                    lignes.append(f"{os.path.relpath(f, R)}:{i}: {l.strip()[:200]}")
    open(f"{V}/anonymat.txt", "w").write("\n".join(lignes) + "\n")
    return len(lignes)


# ---------------------------------------------------------------- principal
def main():
    p = argparse.ArgumentParser()
    p.add_argument("N", type=int)
    p.add_argument("--passes", type=int, default=5)
    p.add_argument("--refaire", default="")
    a = p.parse_args()
    N = a.N
    V = f"{R}/verif/tour{N}"
    for s in ("src", "bin", "logs", "mesures", "maqao", "graphiques"):
        os.makedirs(f"{V}/{s}", exist_ok=True)
    E = Etat(f"{V}/etat.json")
    for k in filter(None, a.refaire.split(",")):
        E.d.get("_fait", {}).pop(k, None)
        E.d.pop({"construction": "binaires"}.get(k, k), None)
    fin = f"tour{N}"
    depart = "origine" if N == 1 else f"tour{N - 1}"
    git("rev-parse", fin)
    commits = []
    for i, h in enumerate(git("rev-list", "--reverse", "--first-parent", f"{depart}..{fin}").split(), 1):
        sujet = git("log", "-1", "--format=%s", h)
        m = re.match(r"\s*\[(stricte|tol[ée]rante)\]", sujet, re.I)
        cat = ("stricte" if m.group(1).lower() == "stricte" else "tolérante") if m else "non indiquée"
        commits.append(dict(k=i, h=h, court=h[:7], sujet=sujet, cat=cat))
    if not commits:
        sys.exit("aucun commit dans ce tour")
    rf = f"{R}/tour{N}/docs/RELAIS.md"
    relais = open(rf).read() if os.path.exists(rf) else ""
    ctx = dict(depart=depart, fin=fin, commits=commits, relais=relais, final=f"c{len(commits):02d}",
               options=options_tolerantes(relais, commits))
    E["contexte"].update(depart=depart, fin=fin, options=ctx["options"], commits=commits)
    for nom, f in (("construction", lambda: etape_construction(E, V, ctx)), ("nonreg", lambda: etape_nonreg(E, V, ctx)),
                   ("physique", lambda: etape_physique(E, V, ctx)), ("mesures", lambda: etape_mesures(E, V, ctx, a.passes)),
                   ("maqao", lambda: etape_maqao(E, V, ctx)), ("rapport", lambda: etape_rapport(E, V, ctx, N))):
        if E.fait(nom):
            log("déjà fait :", nom); continue
        log("== étape", nom)
        f()
        E.marquer(nom)
    shutil.rmtree(f"{V}/src", ignore_errors=True)


if __name__ == "__main__":
    main()
