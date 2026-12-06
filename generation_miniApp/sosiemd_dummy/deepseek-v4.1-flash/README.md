# sosieMD

Mini-application de dynamique moléculaire Lennard-Jones, mono-thread,
C++17, bibliothèque standard uniquement. Le programme simule un fluide simple
de type argon dans une boîte périodique, à partir d'un cristal cubique à faces
centrées, et affiche la température, l'énergie potentielle par atome et la
pression au cours du temps.

## Compilation

```sh
make          # produit ./sosieMD
make clean
```

La cible par défaut utilise `g++` et les options demandées :

```text
-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
```

Elles sont remplaçables depuis la ligne de commande, par exemple :

```sh
make CXXFLAGS="-O2 -g"
```

Le code est compilé avec `-std=c++17 -Wall -Wextra` et ne produit aucun
avertissement avec la configuration par défaut.

## Lancement

```sh
./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]
```

- `-i fichier` : fichier d'entrée (défaut `in.param_analyse`) ;
- `-n pas` : nombre de pas, prioritaire sur le fichier ;
- `-s taille` : `nx = ny = nz = taille` ;
- `-nx`, `-ny`, `-nz` : dimensions séparées ; elles l'emportent sur `-s` ;
- `-h` : aide.

Sans `-s`, si une seule dimension est fournie, les deux autres prennent sa
valeur. Si plusieurs dimensions sont fournies sans `-s`, les dimensions non
fournies gardent la valeur du fichier d'entrée.

Exemples :

```sh
./sosieMD                       # in.param_analyse
./sosieMD -s 100                # 4 000 000 d'atomes
./sosieMD -s 100 -n 0           # uniquement le pas 0
./sosieMD -nx 20 -ny 10 -nz 5 -n 50
```

Une option inconnue, un fichier illisible, un fichier d'entrée incomplet ou
des paramètres invalides provoquent un message d'erreur sur la sortie d'erreur
et un code de retour non nul.

## Fichier d'entrée

Les deux premières lignes sont ignorées. Les lignes suivantes contiennent, dans
l'ordre :

1. unités (`lj` seulement) ;
2. fichier de données (`none` seulement) ;
3. type de force (`lj` seulement) ;
4. `epsilon sigma` ;
5. `nx ny nz` ;
6. nombre de pas ;
7. pas de temps `dt` ;
8. température initiale ;
9. densité ;
10. `K`, nombre de pas entre deux reconstructions des listes de voisins ;
11. rayon de coupure puis épaisseur de peau ;
12. `A`, intervalle d'affichage (`0` : pas 0 et dernier pas seulement).

Tout texte après les valeurs utiles d'une ligne est ignoré (commentaire libre).

## Organisation du code

- `simulation.hpp` : structures `Params` et `System`, interface publique.
- `simulation.cpp` : initialisation FCC et vitesses, cellules et listes de
  voisins, forces/énergie/viriel, intégration velocity-Verlet, thermo et bilan.
- `main.cpp` : ligne de commande, lecture du fichier, surcharges, validation.
- `force_check.cpp` : test indépendant des forces (utilisé par `validate.sh`).
- `Makefile` : compilation.
- `validate.sh` : rejoue les contrôles et sort en erreur si l'un échoue.

## Modèle physique

### Unités et potentiel

Le calcul utilise les unités réduites Lennard-Jones (`masse = k_B = 1`). Les
valeurs `epsilon` et `sigma` lues dans le fichier sont effectivement utilisées
dans le potentiel et les forces ci-dessous ; dans le fichier d'exemple elles
valent `1.0 1.0`. La densité et les longueurs de boîte sont exprimées en unités
réduites.

Potentiel de Lennard-Jones non décalé entre deux atomes à distance `r` :

```text
U(r) = 4 [ (sigma/r)^12 - (sigma/r)^6 ]
```

L'interaction est tronquée simplement à `r = rcut` : aucune correction de
queue, aucun décalage du potentiel. C'est ce qui permet de retrouver la valeur
de contrôle de l'énergie potentielle.

Force exercée sur l'atome `j` par l'atome `i`, avec `r_ij = r_j - r_i` :

```text
F_ij = 24 [ 2 (sigma/r)^12 - (sigma/r)^6 ] r_ij / r^2
```

Le code calcule chaque paire une seule fois et applique `-F_ij` à `i` et
`+F_ij` à `j`.

### Cristal initial

Le cristal est cubique à faces centrées, avec 4 atomes par maille
conventionnelle et un paramètre de maille

```text
a = (4 / densite)^(1/3)
```

La boîte a pour dimensions `Lx = nx*a`, `Ly = ny*a`, `Lz = nz*a`, donc la
densité numérique vaut bien `4/a^3 = densite`. Les positions de base sont
`(0,0,0)`, `(0,1/2,1/2)`, `(1/2,0,1/2)` et `(1/2,1/2,0)` en unités de `a`.

Les vitesses initiales sont gaussiennes, avec une graine fixe, donc
reproductibles d'une exécution à l'autre. La vitesse du centre de masse est
retirée, puis les vitesses sont remises à l'échelle pour que la température
vaille exactement la température demandée.

### Température et pression

Le centre de masse étant fixé, le système possède `3(N-1)` degrés de liberté.
La température est donc

```text
T = (1 / (3(N-1))) * somme_i |v_i|^2
```

et le viriel total

```text
W = somme_{i<j} r_ij . F_ij
```

La pression est

```text
P = (somme_i |v_i|^2 + W) / (3 V)
```

avec `V = Lx Ly Lz`. Au pas 0, le choix `3(N-1)` degrés de liberté est celui
qui reproduit simultanément `T = 1.44`, `U/N = -6.773368` et
`P = -5.019670` pour `-s 100` : la partie cinétique de la pression vaut
`(N-1)T/V` et non `N T/V`.

### Intégration

L'intégration est velocity-Verlet :

```text
v(t+dt/2) = v(t) + (dt/2) F(t)/m
r(t+dt)   = r(t) + dt v(t+dt/2)
F(t+dt)   = forces(r(t+dt))
v(t+dt)   = v(t+dt/2) + (dt/2) F(t+dt)/m
```

Les forces ne sont évaluées qu'une fois par pas. Les positions sont ramenées
dans la boîte `[0,L)` après chaque déplacement, et les distances utilisent la
convention d'image minimale.

### Listes de voisins

Une demi-liste de voisins est stockée au format CSR : pour chaque atome `i`,
seuls les voisins `j > i` sont mémorisés, ce qui permet de traiter chaque paire
une seule fois. Le rayon de recherche est `rlist = rcut + peau`.

- Si la boîte est assez grande, les atomes sont rangés dans un maillage de
  cellules de taille au moins `rlist`, avec au moins 3 cellules par direction.
  La recherche parcourt les 27 cellules voisines. Deux passages sont faits :
  comptage puis remplissage des tableaux CSR.
- Si la boîte est trop petite pour ce maillage, un repli en `O(N^2)` construit
  la liste. Ce cas ne concerne que de très petits systèmes.

Les listes sont reconstruites au pas 0 puis à chaque pas multiple de `K`.
Entre deux reconstructions, les forces ne parcourent que la liste et
n'ajoutent la contribution que si `r < rcut`.

## Sortie standard

En-tête exact :

```text
# Timestep T U P Time
```

Puis, pour le pas 0, chaque pas multiple de `A` et le dernier pas, une ligne au
format `%i %e %e %e %6.3lf` : numéro de pas, température, énergie potentielle
par atome, pression, temps écoulé depuis le début de la boucle de simulation
(0 au pas 0).

À la fin :

```text
# Performance Summary:
# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm t_other performance perf/thread grep_string t_extra
```

avec une ligne de 13 valeurs. `t_force` et `t_neigh` sont mesurés par le
programme ; `t_comm = 0` ; `t_other = t_total - t_force - t_neigh` ; la
performance vaut `natoms * nsteps / t_total` ; `grep_string = PERF_SUMMARY` ;
`t_extra = 0`.

## Choix de conception

- Tableaux séparés `x/y/z`, `vx/vy/vz`, `fx/fy/fz` : accès contigus et code
  simple.
- Demi-listes CSR plutôt que `vector<vector<int>>` : moins de mémoire et pas de
  millions d'allocations dynamiques.
- Une seule évaluation des forces par pas, réutilisée par velocity-Verlet.
- Graine aléatoire fixe pour des trajectoires reproductibles.
- `3(N-1)` degrés de liberté parce que le centre de masse est retiré.
- Potentiel non décalé et sans correction de queue pour respecter les valeurs
  de contrôle fournies.
- Validation explicite : `rcut` doit être inférieur à la demi-longueur
  minimale de la boîte, afin que l'image minimale soit licite.

## Contrôles effectués

### Valeurs de contrôle au pas 0

Avec `./sosieMD -s 100 -n 0`, le programme affiche :

```text
0 1.440000e+00 -6.773368e+00 -5.019670e+00  0.000
```

soit exactement la ligne demandée. Les valeurs intermédiaires avant arrondi
sont environ `T = 1.44`, `U/N = -6.77336805`, `P = -5.01966957`.

### Forces contre un calcul direct

`force_check.cpp` perturbe aléatoirement une petite configuration, construit
la liste de voisins, puis compare forces, énergie et viriel à un calcul direct
de toutes les paires. Les deux chemins (cellules et force brute) sont testés.
Exemple de sortie :

```text
PASS n=6 cells=1 N=864 max|df|=1.510e-14 dU=9.095e-13 dW=1.819e-12
PASS n=4 cells=0 N=256 max|df|=1.066e-14 dU=0.000e+00 dW=0.000e+00
```

### Conservation de l'énergie

Sur un petit cristal `6x6x6`, à `T = 0.1`, `dt = 0.001`, avec reconstruction à
chaque pas, la dérive relative de l'énergie totale sur 100 pas est d'environ
`2.3e-5`. `validate.sh` vérifie qu'elle reste inférieure à `1e-3`.

Aux températures élevées et pendant la fusion, l'énergie totale n'est pas
conservée à cette précision : le potentiel Lennard-Jones tronqué est
discontinu à `rcut`, et des paires traversent la coupure. C'est une
conséquence assumée du modèle non décalé, nécessaire pour retrouver la valeur
de contrôle de l'énergie.

### Reproductibilité et surcharges

`validate.sh` vérifie que deux exécutions identiques donnent les mêmes `T`,
`U`, `P`, ainsi que les surcharges `-s`, `-nx`, `-ny`, `-nz` et les cas
d'erreur.

## Résultats pour `-s 100`

Commande exécutée : `./sosieMD -s 100` (20 pas, fichier d'entrée par défaut).

```text
# Timestep T U P Time
0 1.440000e+00 -6.773368e+00 -5.019670e+00  0.000
20 6.509964e-01 -5.593242e+00 7.973072e-01 29.063
```

Bilan mesuré sur cette machine :

```text
nsteps = 20, natoms = 4 000 000
t_total  = 2.906339e+01 s
t_force  = 1.501658e+01 s
t_neigh  = 1.366640e+01 s
t_comm   = 0
t_other  = 3.804049e-01 s
mémoire maximale (RSS) = 973 628 Kio, soit environ 0,95 Gio
```

Le cas tient donc largement dans 8 Go et se termine bien en moins de
10 minutes. La performance vaut environ `2.75e6` atomes-pas par seconde.

## Limites

- Potentiel tronqué sans décalage ni correction de queue : l'énergie n'est
  pas strictement conservée quand des paires traversent `rcut`, et la pression
  n'a pas de correction de longue portée.
- La validité de la peau n'est pas vérifiée dynamiquement : si `dt` ou `K` sont
  choisis beaucoup trop grands, une paire peut entrer dans la zone
  d'interaction entre deux reconstructions. Les paramètres de l'énoncé
  (`dt = 0.005`, `K = 20`, peau `0.3`) sont raisonnables pour ce cas.
- Le repli `O(N^2)` n'est prévu que pour de très petites boîtes ; les grands
  systèmes doivent avoir au moins 3 cellules par direction.
- Une boîte dont une dimension est inférieure à `2*rcut` est rejetée.
- Seuls `lj`, `none` et le potentiel `lj` sont gérés, conformément à l'énoncé.
- Pas de redémarrage, pas de fichier de configuration de sortie, pas de
  trajectoire sur disque.
- Les sommes d'énergie et de viriel sont faites en `double` ; aucune
  compensation de sommation n'est utilisée.
- Aucune optimisation fine (intrinsèques, vectorisation explicite,
  parallélisation) n'a été introduite, conformément à la priorité donnée à
  l'exactitude et à la clarté.
- Les valeurs après le pas 0 n'ont pas été comparées à l'autre programme,
  faute de valeurs fournies ; seules les contrôles physiques internes et la
  valeur de contrôle du pas 0 ont été utilisés.

## Validation

```sh
./validate.sh
```

Le script compile, vérifie la ligne de contrôle `-s 100`, compare les forces à
un calcul direct, teste les surcharges, le déterminisme, la conservation de
l'énergie, les erreurs et l'aide. Il sort avec un code nul si tout passe.
