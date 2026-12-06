# sosieMD

Simulation de dynamique moléculaire de Lennard-Jones : des atomes identiques
dans une boîte périodique 3D. C'est le cœur d'un code MD (forces + intégration),
sans ses fonctionnalités annexes, destiné à servir de banc d'essai de
performance. C++17 standard, un seul thread, un seul processus, double précision.

## Compilation

```sh
make            # produit ./sosieMD
make clean      # nettoie
```

La cible par défaut utilise `g++` avec :

```
-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
```

et compile sans avertissement avec `-Wall -Wextra`. Les options d'optimisation
peuvent être remplacées depuis la ligne de commande :

```sh
make CXXFLAGS="-O2 -g"
```

## Lancement

```
./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]
```

- `-i` : fichier d'entrée (défaut : `in.param_analyse`).
- `-n` : nombre de pas (remplace celui du fichier).
- `-s` : impose `nx = ny = nz = taille`.
- `-nx`, `-ny`, `-nz` : remplacent chaque dimension séparément ; ils l'emportent
  sur `-s`. Sans `-s`, si `-nx` seul est donné, `ny` et `nz` prennent sa valeur.
- `-h` : aide.

Une option inconnue ou un fichier illisible arrête le programme avec un message
d'erreur sur `stderr` et un code de retour non nul.

Exemples :

```sh
./sosieMD                       # in.param_analyse (32^3, 20 pas)
./sosieMD -s 100 -n 0           # 4 000 000 atomes, pas 0 seulement
./sosieMD -s 16 -n 300          # simulation plus longue
```

## Vérification

```sh
./validate.sh
```

Rejoue les contrôles (build sans avertissement, valeurs du pas 0, forces contre
un calcul brute force O(N²), conservation de l'énergie, fonte du cristal,
reproductibilité, format de sortie, gestion des erreurs) et renvoie un code
non nul en cas d'échec.

## Organisation du code

| Fichier | Rôle |
|---|---|
| `main.cpp` | parsing des arguments, lecture de l'entrée, boucle de simulation, chrono, sorties standard |
| `Simulation.h` | déclaration de la classe `Simulation` et de la structure `Params` |
| `Simulation.cpp` | initialisation FCC, découpage cellulaire, liste de voisins, forces, intégration |
| `force_check.cpp` | test : compare `computeForces()` à un calcul O(N²) (utilisé par `validate.sh`) |
| `Makefile` | cibles `all` (par défaut) et `clean` |
| `validate.sh` | rejoue les contrôles |
| `in.param_analyse` | fichier d'entrée d'exemple |

## Modèle physique et formules

Unités de Lennard-Jones : masse `m = 1`, `kB = 1`.

**Potentiel** (couples, condition du minimum image, boîte périodique 3D) :

```
U(r) = 4 ε (σ²/r²)⁶ − 4 ε (σ²/r²)³      pour r < rc
U(r) = 0                                  pour r ≥ rc   (non décalé)
```

La force sur l'atome `i` due à `j` est `Fᵢⱼ = 24 ε (2 s₁₂ − s₆) / r²` appliquée
le long du vecteur `rᵢⱼ` (avec `s₆ = (σ²/r²)³`). On a vérifié par calcul direct
que le potentiel **non décalé**, tronqué à `rc`, reproduit exactement l'énergie
de contrôle du pas 0 ; c'est donc le choix retenu.

**Énergie et virial** (somme sur les paires avec `r < rc`, chaque paire comptée
une fois) :

```
U = Σ 4 ε (s₁₂ − s₆)
W = Σ 24 ε (2 s₁₂ − s₆)        (virial)
```

**Observables** (avec `ρ = N/V`) :

```
T   = Σᵢ |vᵢ|² / (3 N)
U/atom = U / N
P   = ρ T + W / (3 V)
```

`P` est la pression par l'équation d'état (terme cinétique + virial).

**Initialisation** : réseau cubique à faces centrées, 4 atomes par maille,
paramètre de maille `a = (4/ρ)^(1/3)` (densité exacte). Vitesses
Maxwell–Boltzmann (composantes gaussiennes `N(0, √T₀)`), centre de masse retiré,
puis mise à l'échelle pour que la température cinétique à `3(N−1)` degrés de
liberté (ce qu'il reste après retrait du COM) soit égale à `T₀`. Le générateur
aléatoire `std::mt19937` est initialisé avec un seed fixe : mêmes vitesses
d'une exécution à l'autre. Conséquence : la température rapportée (`3N` ddl)
vaut `T₀·(N−1)/N`, soit `1.440000` au pas 0 pour `-s 100` (N=4·10⁶).

**Intégration** : velocity-Verlet, `m = 1` :

```
v ← v + F dt/2        (demi-coup de force)
x ← x + v dt          (dérive) + repli périodique
F = F(x)              (nouvelles forces)
v ← v + F dt/2        (demi-coup de force)
```

La condition périodique est appliquée au dérivage (repli dans `[0, L)`) ;
les distances dans les forces utilisent le minimum image.

## Choix de conception

- **Découpage cellulaire** : les cellules tuile exactement la boîte (côté
  `L/ncells ≥ rc+skin`). Choisir le nombre de cellules par
  `floor(L/(rc+skin))` garantit que le joint périodique est aligné, sinon un
  atome près du bord manquerait ses voisins de l'autre côté (bogue corrigée).
- **Liste de voisins** : cellules voisines = les cellules distinctes à distance
  ≤ 1 dans chaque dimension (dédoublonnées — nécessaire quand une dimension ne
  contient que 1 ou 2 cellules). Format CSR (`offsets` + `indices`) reconstruit
  tous les `K` pas ; la peau `skin` sert de marge. Les forces ne sont
  calculées que pour `r < rc`.
- **Stockage AoS** (`{x,y,z}` par atome) pour la cohérence cache de l'accès aux
  voisins dans la boucle des forces ; indices en `int32`.
- **Chronométrage** : `std::chrono::steady_clock`. `t_total` ne couvre que la
  boucle de simulation (pas l'initialisation). `t_force`, `t_neigh` sont
  cumulés dans les fonctions concernées ; `t_comm = 0` ;
  `t_other = t_total − t_force − t_neigh − t_comm`.
- **Format de sortie** : les en-têtes et le bilan sont reproduits exactement ;
  les lignes de thermodynamique sont au format C `%i %e %e %e %6.3lf\n`.

## Limites

- Pas de parallélisation (1 thread, 1 processus) par conception.
- Pas de thermostat : le système est NVE ; la température dérive de la valeur
  initiale pendant la fonte (comportement attendu, cf. contrôle « fonte »).
- Le potentiel est tronqué non décalé ; au-delà de `rc` aucune contribution.
- La pression utilise la définition par l'équation d'état ; elle n'est pas
  lissée.
- Les valeurs du pas 0 (`-s 100`) sont identiques à la référence :
  `T = 1.440000e+00`, `U = -6.773368e+00`, `P = -5.019670e+00`.
