# sosieMD

Programme de dynamique moléculaire Lennard-Jones en C++17, mono-thread, en
double précision. Il lit un fichier de paramètres, construit un réseau FCC,
génère les vitesses initiales, entretient une liste de voisins et intégre les
équations du mouvement par le schéma de Verlet en vitesses.

## Compilation

```sh
make
```

La cible par défaut produit `./sosieMD` avec `g++` et les options demandées
(`-Ofast -g -march=native -funroll-loops -fno-inline-functions
-fno-omit-frame-pointer`), complétées par `-std=c++17 -Wall -Wextra`. Les
options peuvent être remplacées depuis la ligne de commande, par exemple :

```sh
make CXXFLAGS="-O2 -g -std=c++17 -Wall -Wextra"
```

Nettoyage :

```sh
make clean
```

## Exécution

```sh
./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]
```

- `-i` choisit le fichier d'entrée (défaut `in.param_analyse`).
- `-n` remplace le nombre de pas du fichier.
- `-s` impose la même taille dans les trois directions.
- `-nx`, `-ny`, `-nz` remplacent chaque dimension et l'emportent sur `-s`.
  Sans `-s`, si une seule de ces trois options est fournie, elle s'applique
  aux trois dimensions.
- `-h` affiche l'aide.

Exemples :

```sh
./sosieMD -s 10 -n 100
./sosieMD -s 20 -n 200
./sosieMD -s 100
```

Le fichier d'entrée doit contenir deux lignes d'en-tête ignorées, puis dans
l'ordre : unités (`lj`), fichier de données (`none`), style de force (`lj`),
`epsilon sigma`, `nx ny nz`, nombre de pas, `dt`, température initiale,
densité, intervalle de reconstruction `K`, `rc rs`, intervalle de sortie `A`.
Les commentaires après les valeurs sont acceptés (à partir de `#` ou `//`).

La sortie standard contient l'en-tête `# Timestep T U P Time`, les lignes de
thermodynamique, puis le bloc `# Performance Summary:` terminé par une ligne
contenant `PERF_SUMMARY`.

## Validation

```sh
./valider.sh
```

Le script rejoue le tableau de validation, compare exactement les valeurs du
pas 0 et vérifie un écart relatif inférieur à `1e-5` pour les autres pas. Il
sort avec un code non nul en cas d'échec.

## Organisation du code

- `src/config.hpp`, `src/config.cpp` : structure `Config`, lecture du fichier,
  contrôle des paramètres et messages d'erreur.
- `src/simulation.hpp`, `src/simulation.cpp` : réseau FCC, générateur
  congruentiel, vitesses, cellules, liste de voisins, forces, énergie, viriel
  et intégration.
- `src/main.cpp` : options de ligne de commande, boucle principale, sorties et
  chronométrage.
- `Makefile`, `valider.sh`, `PLAN.md`, `README.md`.

## Choix de conception

- **Réseau initial** : paramètre `a = (4/rho)^(1/3)`, boîte
  `nx*a × ny*a × nz*a`, atomes aux positions `(i*a/2, j*a/2, k*a/2)` pour
  `i+j+k` pair. L'ordre de parcours est `k`, `j`, `i` ; l'état initial du
  générateur est calculé directement par la formule de l'énoncé.
- **Vitesses** : cinq tirages jetés puis un tirage utile par composante, dans
  l'ordre `vx, vy, vz`. La moyenne est retirée composante par composante, puis
  toutes les vitesses sont multipliées par `sqrt(T0 / T)`, avec
  `T = sum(v²)/(3N-3)`.
- **Liste de voisins** : cellules de côté au moins `rc+rs`, recherche des
  cellules voisines dans un rayon de une cellule (table de voisinage
  dédupliquée lorsque le nombre de cellules par direction vaut 1 ou 2).
  La liste est stockée en CSR : pour chaque atome `i`, seuls les voisins
  `j > i` sont conservés. Le décalage d'image périodique `(-1, 0, +1)` est
  mémorisé avec chaque paire et reste figé jusqu'à la reconstruction suivante.
  Chaque paire n'est donc parcourue qu'une fois et la mémoire reste
  proportionnelle au nombre de paires.
- **Positions et images** : les positions ne sont repliées dans la boîte
  qu'avant une reconstruction de liste (au début et aux pas multiples de `K`).
  Entre deux reconstructions, les décalages d'image enregistrés sont utilisés
  tels quels, même si les coordonnées brutes sortent de la boîte.
- **Forces** : aucune énergie décalée à `rc`. Pour `r < rc`, avec
  `q = sigma^6/r^6`, la force sur `i` vaut
  `48*epsilon*q*(q-0.5)/r² * (xi-xj)`, l'énergie de paire vaut
  `4*epsilon*q*(q-1)` et la contribution au viriel vaut
  `48*epsilon*q*(q-0.5)`. Les contributions des paires sont ajoutées aux deux
  atomes.
- **Intégration** : Verlet en vitesses, avec une demi-impulsion au début et à
  la fin de chaque pas. Les forces initiales sont calculées avant le pas 1.
- **Chronométrage** : `t_total` couvre uniquement la boucle de simulation
  (pas 1 à `nsteps`), sorties de thermodynamique comprises. `t_force` et
  `t_neigh` mesurent respectivement les calculs de forces et les
  reconstructions (repliement des positions inclus). `t_comm` vaut toujours
  0, le repliement étant compté dans `t_neigh`. `t_other` est le complément
  pour que la somme vaille `t_total`, et `t_extra` vaut 0.

## Limites et choix explicites

- Le programme suppose `rc+rs <= L/2` dans chaque direction, condition
  habituelle pour que l'image minimale soit unique. Si la boîte est plus
  petite, le code utilise l'image périodique la plus proche et ne cherche pas
  les images multiples d'une même paire.
- Seuls `lj` pour les unités et le style de force, et `none` pour le fichier de
  données, sont acceptés, conformément à l'énoncé.
- Les indices d'atomes sont stockés sur 32 bits, ce qui couvre largement le cas
  à 4 000 000 d'atomes ; au-delà de `INT_MAX` atomes, le programme refuse de
  continuer avec un message d'erreur.
- La liste de voisins conserve sa capacité entre deux reconstructions ; la
  mémoire est donc linéaire en nombre de paires et n'est pas libérée à chaque
  pas.
- Le calcul de l'énergie potentielle et du viriel est fait à chaque calcul de
  forces, même lorsque le pas n'est pas affiché, pour garder le code simple.
- Sur le cas `-s 100` (4 000 000 d'atomes, 20 pas), la mémoire résidente
  maximale mesurée est d'environ 1,57 Go.
