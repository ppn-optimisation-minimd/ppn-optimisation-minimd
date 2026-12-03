# PLAN — sosieMD

Programme de dynamique moléculaire Lennard-Jones, C++17, un thread, double précision.

## Fichiers à créer

| Fichier | Rôle |
|---|---|
| `PLAN.md` | ce fichier, mis à jour à chaque étape |
| `Makefile` | cible par défaut `sosieMD`, options imposées, cible `clean` |
| `main.cpp` | ligne de commande, lecture du fichier d'entrée, orchestration, sortie |
| `md.h` | déclaration de la classe `Simulation` |
| `md.cpp` | implémentation : positions, vitesses, liste de voisins, forces, intégration |
| `valider.sh` | rejoue le tableau de validation, code non nul en cas d'échec |
| `README.md` | compiler, lancer, organisation, choix de conception, limites |

## Choix de conception (résumé)

- **Données atomes en SoA** : tableaux séparés `x,y,z,vx,vy,vz,fx,fy,fz` (cache-friendly).
- **Liste de voisins** : paires `(i, j)` avec décalages d'image périodique `(ox,oy,oz)`
  stockés une fois à la construction ; la distance est recalculée à chaque force avec
  `d = x[i]-x[j] + o·L`. Image fixe entre deux reconstructions (conforme à la spec).
- **Construction O(N)** : grille de cellules de taille `rc+rs`, recherche dans les 27
  cellules voisines (avec repliement périodique et déduplication des cellules).
- **Verlet en vitesses** tel que spécifié.
- **Mesure du temps** : `std::chrono::steady_clock` ; `t_total` = boucle seule,
  `t_force`/`t_neigh` accumulés dans la boucle, `t_comm = 0`, `t_other` = reste.

## Étapes (dans l'ordre)

1. [x] Écrire PLAN.md
2. [x] Makefile + squelette compilable sans avertissement (-Wall -Wextra)
3. [x] Ligne de commande + lecture fichier d'entrée (afficher les valeurs parsées)
4. [x] Positions FCC + vitesses → T au pas 0 = 1.440000e+00 ✓
5. [x] Liste de voisins + forces → U, P au pas 0 exacts ✓
6. [x] Un pas (`-s 10 -n 1`) → T, U, P au pas 1 exacts ✓
7. [x] 100 pas (`-s 10 -n 100`) → pas 100 exact ✓
8. [x] `-s 20 -n 200` → pas 100 et 200 exacts ✓
9. [x] `-s 100` → pas 0 et 20 exacts ✓ (4 000 000 atomes, 2.78 Go pic)
10. [x] `valider.sh` rejouant le tableau complet (7/7 OK)
11. [x] `README.md`
12. [x] Compte rendu final + mesure mémoire max sur `-s 100`

## Journal

- Squelette compilé sans avertissement (-Wall -Wextra).
- Bug corrigé : tableaux de force `fx,fy,fz` non alloués (segfault) → alloués dans `init_positions`.
- Bug corrigé : l'offset d'image ne doit PAS être déduit de l'index de cellule
  (faux aux bordures) ; calculé comme minimum-image depuis les positions à la
  construction. `cell_neigh` ne fournit que des candidats.
- Bug corrigé : quand une dimension a < 3 cellules, les 27 décalages tombent sur
  des cellules déjà vues → déduplication (`cell_neigh_count`).
- T/U/P exacts à tous les pas du tableau de validation (écart nul à 6 décimales).
- Linearité vérifiée : coût par atome·pas ≈ 5e-7 s pour -s 20 et -s 100.
- Perf : -s 100 → t_total ≈ 39 s (t_force ≈ 35 s, t_neigh ≈ 4 s), pic 2.78 Go.
  L'objectif « ~15 s » suppose une version optimisée ; l'optimisation fine est
  expressément reportée à une étape ultérieure par la spécification.
- Refonte SoA → struct `Atom` (x,y,z,vx,vy,vz,fx,fy,fz) : plus lisible et plus
  cache-friendly pour le calcul de forces. -s 100 : t_total 39.5 s → 27.5 s
  (t_force 35 s → 23 s), mémoire identique (2.78 Go), valeurs inchangées (7/7 OK).
- Linearité vérifiée : coût/atom·pas ≈ 4.3e-7 s stable de N=32000 à N=256000
  (5.5e-7 à N=4000, surcoût fixe).
