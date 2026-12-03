# sosieMD

Programme de dynamique moléculaire Lennard-Jones (unités réduites, masse 1,
boîte périodique 3D). C++17, **un seul thread / un seul processus**, double
précision, bibliothèque standard uniquement.

## Compiler

```sh
make            # produit ./sosieMD
make clean      # supprime l'exécutable et les objets
```

Options par défaut (remplaçables par `make CXXFLAGS=...`) :

```
-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
```

Le code compile **sans avertissement** avec `-Wall -Wextra` (ajoutés au build).

## Lancer

```
./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]
```

- `-i fichier` : fichier d'entrée (défaut `in.param_analyse`).
- `-n pas` : nombre de pas (remplace celui du fichier).
- `-s taille` : `nx = ny = nz = taille`.
- `-nx / -ny / -nz` : remplacent chaque dimension séparément, **l'emportent sur
  `-s`**. Sans `-s`, si `-nx` est donné seul, `ny` et `nz` prennent la même valeur.
- `-h` : aide.

Une option inconnue, une valeur invalide ou un fichier illisible arrêtent le
programme avec un message d'erreur clair et un code de retour non nul.

Exemples :

```sh
./sosieMD -s 10 -n 1        # 4000 atomes, 1 pas
./sosieMD -s 100            # 4 000 000 atomes, 20 pas (fichier)
./valider.sh                # rejoue le tableau de validation
```

## Fichier d'entrée

Les 2 premières lignes sont ignorées. Les 12 champs suivants (dans l'ordre, un
commentaire libre peut suivre les valeurs) :

1. unités (`lj`)  2. fichier de données (`none`)  3. type de force (`lj`)
4. `epsilon sigma`  5. `nx ny nz`  6. nombre de pas  7. `dt`  8. `T0`
9. `rho`  10. `K` (reneighboring)  11. `rc rs`  12. `A` (affichage)

Seuls `lj` / `none` / `lj` sont gérés ; toute autre valeur est une erreur.

## Organisation du code

| Fichier | Rôle |
|---|---|
| `main.cpp` | ligne de commande, lecture/validation du fichier d'entrée, `main()` |
| `md.h` | déclaration de `Simulation` (paramètres, `Atom`, `Pair`) |
| `md.cpp` | positions FCC, vitesses, liste de voisins, forces, intégration, sortie |
| `Makefile` | build (`all`), `clean` |
| `valider.sh` | rejoue le tableau de validation (exit non nul en cas d'échec) |

`Simulation::run()` :

1. `init_positions` — réseau FCC, `a = (4/rho)^(1/3)`, `N = 4·nx·ny·nz`.
2. `init_velocities` — générateur par atome (`s = k·2ny·2nx + j·2nx + i + 1`,
   5 tirages jetés puis 1 conservé par composante), soustraction de la vitesse
   moyenne, facteur unique pour `T = T0`.
3. `build_neighbor_list` + `compute_forces` — état initial (avant le pas 1).
4. Boucle de simulation (Verlet en vitesses), chronométrée pour `t_total`.

## Choix de conception

- **Données atomes en struct** (`Atom {x,y,z,vx,vy,vz,fx,fy,fz}`) : un atome
  tient dans ~2 lignes de cache, ce qui est lisible et favorable au calcul de
  forces (accès à toutes les composantes d'un atome à la fois).
- **Liste de voisins** : paires `(i, j)` avec décalage d'image périodique
  `(ox,oy,oz) ∈ {-1,0,1}` **figé à la construction** (minimum image). La
  distance est recalculée à chaque force avec `d = x[i]-x[j] - o·L`. Conforme à
  « l'image choisie pour chaque paire ne change pas entre deux constructions ».
- **Construction O(N)** : grille de cellules de côté `rc+rs` (côte ≥ `rc+rs`),
  recherche dans les cellules voisines (repliées, dédupliquées). Une paire à
  distance ≤ `rc+rs` est forcément dans des cellules adjacentes.
- **Forces sans racine carrée** : `q = (σ²/r²)³`, `F = 48εq(q-1/2)/r²`,
  énergie `4εq(q-1)`, viriel `F·r² = 48εq(q-1/2)`.
- **Chronométrage** : `std::chrono::steady_clock`. `t_total` = boucle seule
  (sans initialisation) ; `t_force`/`t_neigh` accumulés dans la boucle ;
  `t_comm = 0` (images gérées dans forces/liste) ; `t_other` = le reste.
- **Sortie** : en-têtes reproduits exactement ; lignes `%d %e %e %e %6.3f`.

## Limites / hypothèses

- **Boîte plus grande que la coupure** : la convention minimum-image suppose
  `L > 2·(rc+rs)` par dimension (toujours vrai dans les cas de validation :
  `L ≥ 16.9`, `rc+rs = 2.8`). Pour une boîte plus petite que la coupure, une
  paire aurait plusieurs images à distance ≤ `rc+rs` ; le code n'en retient
  qu'une (choix déterministe), ce qui n'est pas physiquement exact dans ce cas
  pathologique.
- **Pas d'optimisation fine** : conformément au cadre (priorité exactitude +
  lisibilité, « optimisation fine = étape ultérieure »), pas d'intrinsèques ni
  de vectorisation manuelle. Le calcul de forces est le point chaud (accès
  aléatoires aux atomes, inhérent aux paires).
- **`t_extra = 0`** (valeur imposée par la spécification).
- Un seul thread : aucune parallélisation (pas d'OpenMP/MPI/threads).

## Validation

`./valider.sh` rejoue le tableau de la spécification (7 contrôles : pas 0
identiques, autres pas écart relatif < 1e-5) et sort avec un code non nul en
cas d'échec. Résultat : **7/7 OK, valeurs exactes**.
