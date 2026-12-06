# sosieMD

Mini-application de dynamique moléculaire : un fluide de Lennard-Jones (type argon) dans une
boîte périodique, partant d'un cristal cubique à faces centrées (CFC) qui fond. C++17,
bibliothèque standard seule, double précision, un seul thread. Le programme sert de banc
d'essai de performance ; la priorité est l'exactitude et la clarté du code.

## Compiler

```sh
make                      # produit ./sosieMD (g++, options imposées par le sujet)
make CXXFLAGS="-O2 -g"    # autres options de compilation ; -Wall -Wextra restent ajoutés
make check_forces         # programme de contrôle des forces (utilisé par valider.sh)
make clean
```

Options par défaut : `-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`.
La compilation ne produit aucun avertissement avec `-Wall -Wextra`.

## Lancer

```sh
./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]
./sosieMD -s 100          # cas de référence : 4 000 000 d'atomes, 20 pas
./valider.sh              # tous les contrôles (~30 s) ; ./valider.sh --rapide saute -s 100
```

| Option | Effet |
|---|---|
| `-i f` | fichier d'entrée (défaut `in.param_analyse`) |
| `-n p` | nombre de pas (remplace celui du fichier ; `-n 0` n'affiche que le pas 0) |
| `-s t` | nx = ny = nz = t |
| `-nx/-ny/-nz N` | remplacent chaque dimension et l'emportent sur `-s` ; sans `-s`, `-nx` donné seul fixe aussi ny et nz |
| `-h` | aide (code 0) |

Une option inconnue, une valeur manquante ou mal formée, un fichier illisible ou incomplet, ou
un mot-clé non géré (unités autres que `lj`, fichier de données autre que `none`, force autre
que `lj`) arrêtent le programme. Il affiche alors `sosieMD : erreur : …` sur la sortie d'erreur et sort avec le code 1.

### Fichier d'entrée

Les deux premières lignes sont ignorées. Les douze suivantes contiennent, dans l'ordre : unités,
fichier de données, type de force, `epsilon sigma`, `nx ny nz`, nombre de pas, `dt`, température
initiale, densité, `K`, `r_c peau`, `A`. Sur chaque ligne, les mots qui suivent le nombre de
valeurs attendu forment un commentaire libre. Les nombres sont lus strictement (`0.005x`, `nan`,
`inf` sont refusés). Les valeurs sont aussi vérifiées : dt, densité, ε, σ et r_c doivent être > 0, la peau et T ≥ 0, K ≥ 1, A ≥ 0, et les tailles ≥ 1.

### Sortie

```
# sosieMD : 4000000 atomes, 100 x 100 x 100 mailles CFC, boite 167.96 x 167.96 x 167.96
# dt 0.005, T0 1.44, densite 0.8442, epsilon 1, sigma 1, r_c 2.5, peau 0.3, K 20, A 100
# Timestep T U P Time
0 1.440000e+00 -6.773368e+00 -5.019670e+00  0.000
20 6.507359e-01 -5.592852e+00 8.000512e-01 10.181
# Energie conservee par atome (cinetique + LJ decale en r_c) : debut -4.172812532 fin -4.172535014 ecart max 2.775e-04
# Quantite de mouvement totale / N : 3.479e-17 5.898e-18 -7.958e-19
# Parametre d'ordre CFC (1 cristal, ~0 liquide) : debut 1.0000 fin 0.7672
# Memoire maximale (VmHWM) : 1072.6 Mio
# Performance Summary:
# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm t_other performance perf/thread grep_string t_extra
1 1 20 4000000 10.180793 7.268523 2.541577 0.000000 0.370692 7857934.371647 7857934.371647 PERF_SUMMARY 0.000000
```

Les lignes thermodynamiques suivent le format `"%i %e %e %e %6.3lf\n"`. Elles sont écrites au pas 0, à chaque
multiple de A (si A > 0), et au dernier pas. Les quatre lignes de diagnostic qui précèdent le
bilan sont des commentaires libres (voir « Contrôles »).

## Organisation du code

| Fichier | Lignes | Rôle |
|---|---|---|
| `src/params.hpp/.cpp` | 219 | lecture du fichier d'entrée et des options, vérifications, aide |
| `src/atoms.hpp/.cpp` | 135 | `Vec3`, boîte, atomes, réseau CFC, vitesses initiales, Σ m v² |
| `src/neighbor.hpp/.cpp` | 243 | cases, fantômes (images périodiques), listes de voisins |
| `src/force.hpp/.cpp` | 88 | potentiel LJ, forces, énergie, viriel |
| `src/simulation.hpp/.cpp` | 196 | état initial, boucle de Verlet, grandeurs affichées, chronomètres, bilan |
| `src/main.cpp` | 20 | point d'entrée, gestion des erreurs |
| `tests/check_forces.cpp` | 241 | contrôles indépendants des forces |
| `valider.sh` | 231 | rejoue tous les contrôles |

Un pas de temps (`Simulation::run`) se déroule ainsi :

1. demi-pas sur les vitesses, puis pas complet sur les positions (Verlet vitesse) ;
2. aux pas multiples de K : `NeighborList::build` (repliement dans la boîte, tri des atomes par
   case, création des fantômes, listes) ; aux autres pas : `update_ghosts` (positions des images) ;
3. `compute_forces` : remise à zéro, boucle sur les paires, renvoi des forces des fantômes vers
   leurs atomes ; l'énergie et le viriel ne sont calculés qu'aux pas affichés ;
4. second demi-pas sur les vitesses ; affichage si besoin.

## Modèle physique et formules

Unités réduites de Lennard-Jones : masse m = 1, k_B = 1. ε et σ n'interviennent que dans le
potentiel. La densité, le rayon de coupure et la peau sont exprimés dans la même unité de longueur.

- **Potentiel** : φ(r) = 4ε[(σ/r)¹² − (σ/r)⁶] pour r < r_c, nul au-delà. Il est tronqué sans décalage et sans
  correction de longue portée, ce qui correspond à « au-delà du rayon de coupure, on néglige l'interaction ».
- **Force** sur i due à j : **F**ᵢⱼ = 24ε [2(σ/r)¹² − (σ/r)⁶] / r² · (**x**ᵢ − **x**ⱼ), et **F**ⱼᵢ = −**F**ᵢⱼ.
- **Réseau** : maille cubique d'arête a = (4/ρ)^(1/3), avec 4 atomes en (0,0,0), (½,½,0), (½,0,½) et (0,½,½)·a.
  La boîte mesure (nx·a, ny·a, nz·a) et contient N = 4·nx·ny·nz atomes.
- **Vitesses initiales** : composantes gaussiennes (distribution de Maxwell-Boltzmann). La quantité de
  mouvement totale est ensuite annulée, puis les vitesses sont multipliées par le facteur qui donne exactement T₀.
- **Intégration** : Verlet vitesse, v ← v + (dt/2)F ; x ← x + dt·v ; F ← F(x) ; v ← v + (dt/2)F.
  Ce schéma est symplectique et réversible, avec une erreur d'ordre dt².
- **Température** : T = Σ m v² / (3N − 3). Le −3 retire les degrés de liberté de la quantité de
  mouvement totale, nulle et conservée.
- **Énergie potentielle par atome** : U = (1/N) Σ_{paires, r<r_c} φ(r).
- **Pression** (théorème du viriel) : P = (Σ m v² + Σ_{paires} **r**ᵢⱼ·**F**ᵢⱼ) / (3V).
  Le terme cinétique vaut (3N − 3)T, soit P = ρT(1 − 1/N) + W/(3V).
- **Énergie conservée** (diagnostic) : E = [½ Σ m v² + Σ_{r<r_c} (φ(r) − φ(r_c))] / N. Avec un
  potentiel tronqué, U saute de φ(r_c) chaque fois qu'une paire franchit r_c, alors que les forces
  ne voient que le potentiel décalé. C'est donc E, et non ½Σv² + U, qui est la constante du mouvement.
- **Paramètre d'ordre** (diagnostic) : moyenne sur d = x, y, z de |(1/N) Σᵢ exp(i·k·x_{i,d})|
  avec k = 4π/a. Il vaut 1 pour le cristal CFC parfait et ~1/√N pour un liquide. k étant un vecteur du
  réseau réciproque de la boîte, la mesure ne dépend pas du repliement périodique.

## Choix de conception

- **Images périodiques par atomes fantômes**. La boîte est découpée en cases de côté ≥ (r_c + peau)/2
  (au moins 1 par direction), entourées d'un halo d'épaisseur ⌈(r_c + peau)/case⌉. Chaque case du
  halo reçoit une copie translatée de la case intérieure dont elle est l'image (division entière
  par défaut, ce qui marche même si la boîte est plus petite que r_c). La boucle de force calcule
  donc simplement `xi − xj`, sans convention d'image minimale ni branche.
- **Tri des atomes par case** à chaque reconstruction (tri par dénombrement, O(N)). Les voisins
  sont ainsi proches en mémoire, et chaque case occupe une plage contiguë d'indices.
- **Liste « demi » au format CSR** (`offsets`, `neighbors`), chaque paire une seule fois, 3e loi de
  Newton. Une paire (i, j) est retenue si la case de j suit celle de i dans l'ordre (z, y, x) de la
  grille étendue, ou si les deux atomes partagent une case avec j > i. Cet ordre est invariant par
  translation : pour une paire qui traverse un bord, exactement l'une des deux copies
  (i, image de j) et (j, image de i) satisfait le critère. Chaque paire physique apparaît donc une
  fois, et le gabarit se réduit aux décalages lexicographiquement positifs. Les forces accumulées sur les
  fantômes sont renvoyées à leurs atomes après la boucle.
- **Taille des cases** : (r_c + peau)/2. J'ai mesuré, à résultats identiques, que des cases de
  taille r_c + peau construisent les listes plus vite mais ralentissent la boucle de force (moins bonne
  localité), et que des cases de taille (r_c + peau)/3 font l'inverse. Le temps total est minimal avec /2.
- **Reconstructions** aux pas K, 2K, … (convention de miniMD), plus une à l'initialisation.
- **Énergie et viriel** calculés seulement aux pas affichés (paramètre de patron `WithSums`).
- **Mémoire** : la réservation de la liste vaut 1,3 fois le nombre de voisins attendu dans un fluide
  homogène. Les pages réservées mais non écrites ne comptent pas dans la mémoire résidente.
- **Générateur aléatoire** : `std::mt19937_64`, graine fixe 12345, et Box-Muller écrit à la main. La suite de
  `mt19937_64` est fixée par la norme, alors que l'algorithme de `std::normal_distribution` dépend
  de la bibliothèque standard.
- **Chronomètres** : t_force = `compute_forces` (remise à zéro, paires, renvoi des forces des
  fantômes) ; t_neigh = `build` ; t_comm = 0 ; t_other = t_total − t_force − t_neigh, soit
  l'intégration, la mise à jour des fantômes entre reconstructions et les affichages. t_total
  couvre la boucle seule, l'initialisation (réseau, vitesses, première liste, forces du pas 0) en est exclue.
- **Options de taille** : la consigne ne dit pas ce que donne `-nx a -ny b` sans `-s`. J'applique
  la règle « chaque option remplace sa dimension » : nz vient alors du fichier. La règle
  « ny = nz = nx » ne s'applique que si `-nx` est donné seul.
- **Simulation instable** : une position non finie ou hors boîte, détectée au repliement, arrête le
  programme avec un message plutôt que de lire hors des tableaux. Le test porte sur les bits du
  nombre, car `-Ofast` (`-ffinite-math-only`) peut supprimer `std::isfinite`. Pour la même raison,
  `nan` et `inf` sont refusés dès la lecture du fichier.

## Contrôles effectués (`valider.sh`)

`valider.sh` recompile, lance tous les contrôles ci-dessous et sort avec un code non nul en cas d'échec.
Dernière exécution complète : **0 échec**.

1. **Compilation** sans avertissement (`-Wall -Wextra`).
2. **Ligne de commande** : `-h`, 9 cas d'erreur (code ≠ 0 et message), 5 combinaisons de tailles.
3. **Format** : en-têtes exacts, pas affichés (A = 100, 10, 0 ; `-n 0`), format des lignes, bilan
   (1 1 nsteps natoms…, t_force + t_neigh + t_comm + t_other = t_total, performance =
   perf/thread = natoms·nsteps/t_total, bilan en dernière ligne).
4. **`check_forces`** (programme indépendant de la boucle de production), sur quatre configurations
   désordonnées : boîte 6×6×6, boîte non cubique peu dense, ε = 1.7, σ = 1.1, r_c = 2.8, peau = 0.5,
   et une boîte plus petite que r_c, où un atome interagit avec ses propres images :
   - forces, énergie et viriel égaux à une somme directe O(N²) sur toutes les images (écart relatif ≤ 2e-14) ;
   - nombre de paires à moins de r_c, et taille de la liste (paires à moins de r_c + peau), exactement égaux aux décomptes de la somme directe ;
   - somme des forces nulle ; F = −dU/dx par différences finies (écart ≤ 2e-9) ;
   - après des déplacements < peau/2 sans reconstruction, forces toujours exactes ;
   - mesure des paires manquées avec K = 20 et peau 0.3 (voir « Limites »).
5. **Pas 0 contre une somme indépendante sur le réseau CFC** écrite en awk, pour 4 jeux
   (ρ, r_c, T, ε, σ) : T, U et P concordent à 1e-6 près.
6. **Reproductibilité** : deux exécutions donnent des valeurs identiques.
7. **Listes de voisins en dynamique** : (K = 1, peau 0.3), (K = 1, peau 0) et (K = 10, peau 1.0) donnent
   la même trajectoire (écart relatif < 1e-6 sur 200 pas). Les paramètres du banc d'essai
   (K = 20, peau 0.3) restent à moins de 1e-3.
8. **Conservation de l'énergie** (énergie décalée E) :
   - erreur d'ordre dt² : rapport 3.77 entre dt = 0.004 et dt = 0.002 aux mêmes instants
     (4.28 entre 0.002 et 0.001, mesuré à la main) ;
   - 4000 pas avec listes exactes : écart max 1.1e-4 par atome, dérive finale 2.5e-5 ;
   - 4000 pas avec K = 20 et peau 0.3 : dérive −5.0e-4 par atome (paires manquées) ;
   - quantité de mouvement totale ~1e-16 par atome.
9. **Fusion** (2048 atomes, 2000 pas) : le paramètre d'ordre passe de 1 à 0.015 ≈ 1/√N, T de 1.44
   à 0.69 et P de −5.0 à +0.78. Sur une série plus longue, le système traverse d'abord un état
   désordonné métastable (ordre 0.3 à 0.5, T ≈ 0.75), puis fond vers t ≈ 2 à 5 : T retombe à 0.70
   (chaleur latente) et U remonte. Le liquide final (T ≈ 0.70, U ≈ −5.67, P ≈ +0.74 à
   ρ = 0.8442) est proche du point triple du fluide LJ. Avec les corrections standard de longue
   portée, calculées à part (U_lr = −0.452, P_lr = −0.762), on obtient U ≈ −6.12 et P ≈ 0, ordre de
   grandeur attendu pour ce liquide.
10. **Cas -s 100** : pas 0 identique aux valeurs de contrôle, t_total < 600 s, mémoire < 8 Gio.

Les contrôles ont eux-mêmes été vérifiés par **injection d'erreurs** dans une copie du code :
intégrateur d'ordre 1, 3N degrés de liberté, coupure à r_c + peau, case (1,2,2) oubliée dans le
gabarit, paires de même case oubliées, translation des fantômes fausse, fantômes non mis à jour,
forces des fantômes non renvoyées, facteur 4 de l'énergie, viriel faux, halo trop mince. Les
11 erreurs sont toutes détectées. Seule l'omission de la case de coin (2,2,2) passe : elle ne
contient une paire à moins de r_c + peau qu'avec une probabilité ~1e-4 par atome, si bien que son
effet est presque nul.

Hors `valider.sh`, `check_forces` et des runs de `sosieMD` (boîtes 1³, 2³, 3×5×2, 8³) compilés avec
`-fsanitize=address,undefined` ne produisent aucun signalement.

### Valeurs de contrôle (pas 0, -s 100)

| | T | U | P |
|---|---|---|---|
| attendu | 1.440000e+00 | −6.773368e+00 | −5.019670e+00 |
| sosieMD | 1.440000e+00 | −6.773368e+00 | −5.019670e+00 |
| somme directe (Python) | 1.44 | −6.773368053 | −5.019669574 |

Aucune constante n'a été ajustée. T est exacte par construction, U et P découlent du réseau.
Le dernier chiffre de P départage les conventions : avec 3N degrés de liberté on obtiendrait
−5.019669e+00. Le choix 3N − 3, fait pour des raisons physiques, est donc aussi celui du programme de référence.

### Performance (-s 100, Intel Core Ultra 9 275HX, 1 cœur)

t_total 10.2 s (t_force 7.27 s, t_neigh 2.54 s pour une seule reconstruction, t_other 0.37 s),
7.9 millions d'atomes·pas/s, 11.6 s au total avec l'initialisation. Mémoire résidente maximale :
1072.6 Mio (VmHWM, confirmé par `/usr/bin/time` : 1 098 292 Ko), dont 595 Mio pour la liste
de voisins (~39 voisins par atome). Profil `perf` (-s 60, 40 pas, deux reconstructions) :
`compute_forces` 74 %, `NeighborList::build` 20 %.

## Limites

- **K est imposé** et aucune reconstruction de sécurité n'est faite. Avec les paramètres du
  banc d'essai (K = 20, peau 0.3, départ à T = 1.44), des atomes rapides parcourent plus de
  peau/2 entre deux reconstructions. `check_forces` mesure ainsi 1.1e-5 des paires en interaction
  manquées (au plus 10 par pas sur 2048 atomes), soit une dérive d'énergie de −5e-4 par atome
  sur t = 20. Une peau plus grande ou un K plus petit supprime l'effet (contrôle 7).
- Potentiel tronqué non décalé, sans correction de longue portée. U et P sont ceux du modèle tronqué.
  La force n'est pas nulle en r_c, ce qui ajoute un petit bruit d'intégration à chaque franchissement.
- Reproductibilité garantie sur une même machine et un même compilateur. Ailleurs, `log`, `sin`
  et `cos` de la libm, ainsi que les réassociations permises par `-Ofast`, peuvent changer les
  derniers bits, et la dynamique chaotique les amplifie après quelques centaines de pas.
- Une instabilité numérique n'est détectée qu'à la reconstruction suivante. Entre-temps, des
  lignes non finies peuvent être affichées.
- La construction des listes est encore coûteuse (une reconstruction ≈ 7 pas de force).
  Pistes pour l'étape d'optimisation : test de distance sans branche, parcours des cases par rangées, disposition SoA et vectorisation de la boucle de force.
- Taille maximale : N ≤ INT_MAX/4 (indices `int`). Le pic mémoire est mesuré par `VmHWM` (Linux seulement).
- Un seul thread, par consigne.
