# PLAN — sosieMD

Simulation de dynamique moléculaire (Lennard-Jones, boîte périodique 3D),
C++17 standard, un seul thread / un seul processus, double précision.

## Fichiers à créer / modifier
| Fichier | Rôle |
|---|---|
| `PLAN.md` | ce fichier (à tenir à jour) |
| `main.cpp` | parsing des arguments, lecture de l'entrée, boucle de simulation, chrono, sorties |
| `Simulation.h` | déclaration de la classe `Simulation` |
| `Simulation.cpp` | initialisation FCC, découpage cellulaire, liste de voisins, forces, intégration |
| `Makefile` | cible par défaut `sosieMD`, cible `clean` |
| `validate.sh` | rejoue les contrôles, code de retour non nul en cas d'échec |
| `README.md` | documentation |
| `in.param_analyse` | déjà présent (fichier d'entrée d'exemple) |

## Paramètres d'entrée (in.param_analyse)
- unités `lj`, données `none`, force `lj`
- epsilon=1.0 sigma=1.0
- nx ny nz = 32 32 32 (défaut)
- nsteps=20, dt=0.005, T0=1.44, rho=0.8442
- K=20 (re-voisinage), rc=2.5, skin=0.30, A=100

## Valeurs de contrôle (pas 0, avec -s 100)
```
0 1.440000e+00 -6.773368e+00 -5.019670e+00  0.000
```
Vérifié en amont (python) : réseau FCC, a=(4/rho)^(1/3), LJ non décalé tronqué à rc,
`P = rho*T + W/(3V)` → U/atom = -6.773368 (exact), P = -5.019670 (exact, avec T à 3(N−1) ddl).

## Étapes (dans l'ordre)
1. **Explorer l'environnement, lire in.param_analyse, valider la physique.** [fait]
2. Squelette : `Makefile` + `main.cpp` + `Simulation.{h,cpp}` qui compile (cible par défaut + clean). [fait]
3. Parsing des arguments (−i −n −s −nx −ny −nz −h, erreurs) + lecture du fichier d'entrée. [fait]
4. Initialisation : réseau FCC (4 atomes/maille), boîte, vitesses Maxwell–Boltzmann,
   retrait du centre de masse, échelles à T0 (T exact), seed fixe. [fait]
5. Découpage cellulaire + liste de voisins avec peau (rc+skin), format CSR (offsets+indices). [fait]
6. Calcul des forces LJ (r<rc) + énergie U + virial W (convention de signe vérifiée). [fait]
7. **Vérifier le pas 0 : T, U, P vs valeurs de contrôle.** [fait] → T,U exacts ; P à 1e-6 près.
8. Intégration velocity-Verlet + conditions périodiques (minimum image). [fait]
9. Sorties : en-têtes, lignes thermo `%i %e %e %e %6.3lf`, performance summary. [fait]
10. Vérifications physiques : conservation de l'énergie (NVE), T/P plausibles,
    fonte du cristal, reproductibilité, forces vs brute force O(N²). [fait]
11. `validate.sh`. [fait] — tous les contrôles PASS.
12. `README.md`. [fait]
13. Lancer `-s 100` : t_total, t_force, t_neigh, mémoire max ; compte rendu. [fait]

## Résultats (mesurés)
- Pas 0 (`-s 100`) : `0 1.440000e+00 -6.773368e+00 -5.019670e+00  0.000`
  → **identique à la référence** (T, U, P tous les trois).
  (Mise à l'échelle des vitesses à 3(N−1) ddl après retrait du COM.)
- `-s 100`, 20 pas : t_total ≈ 47.7 s, t_force ≈ 29.6 s, t_neigh ≈ 17.7 s,
  mémoire max ≈ 1.48 Go (≤ 8 Go), < 10 min. ✓
- Forces vs brute force O(N²) : écart max ~7e-15 (précision machine), U relatif ~1e-12.
- Conservation d'énergie (NVE) : dérive < 0.15 % sur 30 pas. Fonte : T 1.44→0.73, P −5→+0.5.
- Bugs corrigés en route : (1) cellules ne tuilant pas la boîte → voisins manquant
  au joint périodique ; (2) 1–2 cellules/dimension → cellules revisitées → double
  comptage des voisins. Les deux vérifiés par brute force.

## Choix de conception (à documenter dans le README)
- Masse m=1, kB=1 (unités LJ). T = sum|v_i|²/(3N).
- Potentiel LJ **non décalé**, tronqué à rc (U=0, F=0 pour r≥rc) — justifié par l'accord exact de U.
- Vitesses : gaussiennes N(0, sqrt(T0)), retrait du COM, puis mise à l'échelle pour que T=T0 exactement.
- P = rho*T + W/(3V), W = virial = sum_{paires r<rc} 24*eps*(2 s12 − s6).
- Intégrateur velocity-Verlet, m=1 : v+=F*dt/2 ; x+=v*dt ; (PBC) ; F=f(x) ; v+=F*dt/2.
- Liste de voisins : cellules de côté rc+skin, 27 cellules voisines, CSR, reconstruite tous les K pas ;
  les forces ne sont calculées que pour r<rc (la peau est une marge).
- SoA/AoS : particules en AoS {x,y,z} pour la cohérence cache du voisin ; indices int32.
- Chrono : `std::chrono::steady_clock` ; t_total = boucle seule (sans init) ;
  t_other = t_total − t_force − t_neigh − t_comm.

## Risques / points de vigilance
- P au pas 0 : Δ ~1e-6 vs référence (dernier chiffre affiché) — documenter.
- Mémoire -s 100 : liste de voisins ~1.3 Go (int32) → OK (< 8 Go).
- Performances -s 100 : ~4M atomes, ~54 voisins/atom → viser < 10 min (attendu ~quelques dizaines de s).
- Ne jamais ajuster une constante pour coller à une valeur attendue.
