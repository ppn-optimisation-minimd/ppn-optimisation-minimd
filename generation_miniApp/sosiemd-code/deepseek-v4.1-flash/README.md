# sosieMD

sosieMD reproduit, en un seul thread et un seul processus, le cas
Lennard-Jones de la variante `ref` de miniMD (projet Mantevo). Il lit le
meme format de fichier d'entree, cree le meme systeme cubique fcc, utilise
la meme integration velocity-Verlet et affiche les memes grandeurs T, U et
P. Les valeurs obtenues sont identiques a celles de `miniMD_openmpi` a la
precision d'affichage (`%e`, six chiffres significatifs) sur les cas de
validation.

## Compilation

```
make
```

La cible par defaut produit `./sosieMD` avec `g++`. Les options par defaut
sont :

```
-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
```

Elles peuvent etre remplacees depuis la ligne de commande :

```
make CXXFLAGS="-O2 -g"
```

`-std=c++17 -Wall -Wextra` sont ajoutes separement et restent actifs. Le
code compile sans avertissement avec `-Wall -Wextra`. Cible de nettoyage :

```
make clean
```

## Lancement

```
./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]
```

- `-i` : fichier d'entree (defaut `in.param_analyse`) ;
- `-n` : nombre de pas, remplace la valeur du fichier ;
- `-s` : remplace `nx`, `ny` et `nz` par la meme valeur ;
- `-nx`, `-ny`, `-nz` : remplacent chaque dimension separement et
  l'emportent sur `-s` ; sans `-s`, `-nx` donne seul impose aussi
  `ny = nz = nx` ;
- `-h` : aide.

Une option inconnue, une valeur manquante ou invalide, ou un fichier
d'entree illisible provoque un message clair sur la sortie d'erreur et un
code de retour non nul.

Exemple :

```
./sosieMD -i in.param_analyse -s 10 -n 100
```

## Format de sortie

Les lignes de resultats suivent exactement le format de miniMD :

```
# Timestep T U P Time
0 1.440000e+00 -6.773368e+00 -5.019973e+00  0.000
...
# Performance Summary:
# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm t_other performance perf/thread grep_string t_extra
1 1 100 4000 ... PERF_SUMMARY 0.000000
```

`MPI_proc` et `OMP_threads` valent 1, `t_extra` vaut 0, et
`t_other = t_total - t_force - t_neigh - t_comm`.

## Organisation du code

- `md.hpp` : structure `Config` et declaration de la classe `Simulation`.
- `md.cpp` : toute la physique et la simulation (environ 740 lignes) :
  - `make_box`, `create_atoms`, `create_velocity` : boite fcc et vitesses ;
  - `setup_neighbor`, `coord2bin`, `bindist`, `bin_atoms`,
    `build_neighbors` : bins et listes de voisins a demi-stencil ;
  - `borders`, `communicate`, `reverse_communicate` : images periodiques
    sous forme d'atomes fantomes ;
  - `sort_atoms` : tri periodique des atomes aux pas de reconstruction ;
  - `compute_forces` : forces LJ, energie potentielle et viriel ;
  - `initial_integrate`, `final_integrate` : velocity-Verlet ;
  - `temperature`, `energy_per_atom`, `pressure`, `thermo_line` :
    grandeurs physiques et affichage ;
  - `run` : boucle temporelle, chronometrage et bilan.
- `main.cpp` : ligne de commande, lecture et validation du fichier
  d'entree, application des surcharges.
- `Makefile`, `valider.sh`, `PLAN.md`, `README.md`.

## Ce qui est repris de miniMD

- `setup.cpp` : creation de la boite et des atomes sur reseau fcc, tirage
  des vitesses par generateur Park/Miller avec les memes graines, retrait
  de la vitesse du centre de masse, rescaling a la temperature demandee.
- `neighbor.cpp` : grille de bins (`nbin = 5/6 * n`), marges et stencil
  exacts, liste a demi-voisinage avec tri lexicographique dans le bin
  courant.
- `comm.cpp` : construction des atomes fantomes par slab, dimension par
  dimension, dans le meme ordre, avec les memes decalages d'une periode ;
  communication inverse des forces. Le cas mono-processus est traite
  directement, sans file de messages.
- `atom.cpp` : tri periodique des atomes (`sort_every = neigh_every`).
- `force_lj.cpp` : boucle `compute_halfneigh<EVFLAG, GHOST_NEWTON=1>` :
  memes expressions de force, d'energie et de viriel, meme ordre de
  sommation.
- `integrate.cpp` : velocity-Verlet avec `dtforce = dt/2` (masse 1).
- `thermo.cpp` : formules LJ (`dof = 3N-3`, `p_scale = 1/(3V)`,
  `e_scale = 0.5`, facteur 2 du demi-voisinage).
- `input.cpp` : ordre et interpretation des lignes du fichier d'entree.

## Ce qui est laisse de cote

Tout ce qui ne sert pas au cas LJ mono-thread mono-processus :

- potentiel EAM et unites `metal` ;
- lecture d'un fichier de donnees LAMMPS (`data file != none`) ;
- MPI, OpenMP, threads, GPU, intrinsics/SSE ;
- sortie YAML et options de miniMD absentes de la ligne de commande
  demandee (`--half_neigh`, `--ntypes`, `-b`, `--sort`, `-sse`,
  `--check_exchange`, `--safe_exchange`, `-gn`, etc.) ;
- listes de voisins completes et variantes de calcul des forces.

Les types d'atomes ne sont pas stockes : `epsilon` et `sigma` sont
identiques pour tous les types dans ce cas, donc le type n'influence ni
les forces ni l'energie. Cela supprime aussi l'appel a `rand()` de
`Atom::addatom`, sans effet sur la trajectoire.

## Choix de conception

- **Reproduire l'ordre, pas seulement la physique.** La dynamique
  moleculaire est sensible aux erreurs d'arrondi. Plutot qu'un calcul
  direct des images periodiques, les fantomes sont construits dans le
  meme ordre que `comm.cpp`, puis les forces sont calculees dans le meme
  ordre que `force_lj.cpp`. C'est ce qui permet d'obtenir exactement les
  memes chiffres affiches, y compris apres 200 pas.
- **Cas general des images multiples.** Le nombre d'echanges par dimension
  vaut `int(cutoff / longueur) + 1` comme dans miniMD. Les images a
  plusieurs periodes sont donc gerees. Verifie sur `-s 1`, ou deux images
  sont necessaires.
- **Tableaux separes** `x, y, z, vx, vy, vz, fx, fy, fz` au lieu du
  tableau interleave `PAD=3` de miniMD, pour la lisibilite. L'ordre des
  boucles et des operations est conserve.
- **Chronometrage** avec `std::chrono::steady_clock`, accumule par
  region comme dans `timer.cpp`.
- **`A = 0`** (aucune sortie intermediaire) est implemente selon l'enonce
  (pas 0 et dernier pas). La version `ref` de miniMD plante dans ce cas
  (division par zero dans `integrate.cpp`), donc ce point ne peut pas etre
  compare a l'executable fourni.
- **Capacite des listes de voisins.** miniMD detecte le debordement apres
  avoir ecrit ; sosieMD detecte avant d'ecrire et agrandit la liste, ce
  qui evite un depassement memoire. La liste finale est identique.

## Validation

```
./valider.sh
```

Le script compile implicitement rien : lancez `make` avant. Il compare
sosieMD a miniMD sur `-s 10 -n 1`, `-s 10 -n 100`, `-s 20 -n 200` et
`-s 100` (pas par defaut du fichier). Le chemin de miniMD se change avec
`MINIMD` :

```
MINIMD=/chemin/vers/miniMD_openmpi ./valider.sh
```

Resultats obtenus (T, U, P identiques a la precision d'affichage sur tous
les pas) :

| cas | pas | T miniMD / sosieMD | U miniMD / sosieMD | P miniMD / sosieMD |
| --- | --- | --- | --- | --- |
| -s 10 -n 1 | 0 | 1.440000e+00 / 1.440000e+00 | -6.773368e+00 / -6.773368e+00 | -5.019973e+00 / -5.019973e+00 |
| -s 10 -n 1 | 1 | 1.438102e+00 / 1.438102e+00 | -6.770515e+00 / -6.770515e+00 | -5.001541e+00 / -5.001541e+00 |
| -s 10 -n 100 | 0 | 1.440000e+00 / 1.440000e+00 | -6.773368e+00 / -6.773368e+00 | -5.019973e+00 / -5.019973e+00 |
| -s 10 -n 100 | 100 | 7.208599e-01 / 7.208599e-01 | -5.701261e+00 / -5.701261e+00 | 5.236926e-01 / 5.236926e-01 |
| -s 20 -n 200 | 0 | 1.440000e+00 / 1.440000e+00 | -6.773368e+00 / -6.773368e+00 | -5.019707e+00 / -5.019707e+00 |
| -s 20 -n 200 | 100 | 7.522746e-01 / 7.522746e-01 | -5.750134e+00 / -5.750134e+00 | 2.187181e-01 / 2.187181e-01 |
| -s 20 -n 200 | 200 | 7.571498e-01 / 7.571498e-01 | -5.758905e+00 / -5.758905e+00 | 1.900173e-01 / 1.900173e-01 |
| -s 100 | 0 | 1.440000e+00 / 1.440000e+00 | -6.773368e+00 / -6.773368e+00 | -5.019670e+00 / -5.019670e+00 |
| -s 100 | 20 | 6.431060e-01 / 6.431060e-01 | -5.584275e+00 / -5.584275e+00 | 8.210238e-01 / 8.210238e-01 |

Ecart relatif : 0 a la precision d'affichage dans tous les cas.

Mesures sur `-s 100` (4 000 000 d'atomes, 20 pas, une execution) :

| grandeur | miniMD | sosieMD |
| --- | --- | --- |
| t_total (s) | 14.452 | 14.757 |
| t_force (s) | 11.114 | 11.550 |
| t_neigh (s) | 2.754 | 2.601 |
| memoire RSS max | 2.49 Go | 2.30 Go |

Les temps varient d'une execution a l'autre ; l'ordre de grandeur est le
meme.

## Limites

- Un seul thread et un seul processus, comme demande.
- Seuls les unites `lj`, le fichier de donnees `none` et le style de force
  `lj` sont acceptes.
- Les types d'atomes sont ignores (parametres LJ uniformes).
- `A = 0` suit l'enonce, mais n'est pas comparable a miniMD ref qui plante.
- Aucune optimisation fine (SIMD, intrinsics, blocking) n'est faite ; le
  code privilegie l'exactitude et la lisibilite.
