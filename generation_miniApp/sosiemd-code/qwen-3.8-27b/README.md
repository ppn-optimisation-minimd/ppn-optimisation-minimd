# sosieMD

Réplique sur **un seul thread et un seul processus** du cas Lennard-Jones de
[miniMD](miniMD/) (Mantevo, variante ref). Même état initial, même physique,
même intégration, mêmes grandeurs affichées (T, U, P) : les valeurs produites
sont celles de `miniMD/miniMD_openmpi`.

C++17, bibliothèque standard uniquement, double précision. Ni MPI, ni OpenMP,
ni threads, ni GPU.

## Compiler

```sh
make            # produit ./sosieMD
make clean      # supprime l'exécutable
```

La cible par défaut utilise `g++` et les options demandées
(`-Ofast -g -march=native -funroll-loops -fno-inline-functions
-fno-omit-frame-pointer`, plus `-std=c++17 -Wall -Wextra`). Elles se remplacent
par `make CXXFLAGS="..."`. La compilation ne produit aucun avertissement avec
`-Wall -Wextra`.

## Lancer

```
./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]
```

- `-i` : fichier d'entrée (défaut : `in.param_analyse`).
- `-n` : nombre de pas (remplace celui du fichier).
- `-s` : remplace `nx ny nz` par la même valeur.
- `-nx -ny -nz` : remplacent chaque dimension ; l'emportent sur `-s`. Sans
  `-s`, si `-nx` seul est donné, `ny` et `nz` prennent sa valeur.
- `-h` : aide.

Une option inconnue ou un fichier illisible arrête le programme avec un message
d'erreur et un code de retour non nul.

Exemples :

```sh
./sosieMD -s 10 -n 100
./sosieMD -s 20 -n 200
./sosieMD -s 100          # 4 000 000 atomes, ~20 s
./sosieMD -nx 24 -ny 16 -nz 8 -n 50
```

## Valider

```sh
./valider.sh
```

Compare `sosieMD` à `miniMD` sur les cas `-s 10 -n 1`, `-s 10 -n 100`,
`-s 20 -n 200` et `-s 100` : au pas 0, T/U/P doivent être identiques aux
valeurs affichées par miniMD ; aux autres pas affichés, l'écart relatif doit
être < 1e-5. Le script sort avec un code non nul si un cas échoue. Le chemin de
l'exécutable miniMD se change par la variable d'environnement `MINIMD`
(défaut : `miniMD/miniMD_openmpi`).

## Organisation du code

Tout tient dans `sosieMD.cpp` (~650 lignes), dans l'ordre d'exécution :

| Section | Contenu | Reprend de miniMD |
|---|---|---|
| `Params` / `parse_input` | lecture du fichier d'entrée (2 lignes d'entête ignorées, 12 champs, commentaire libre toléré après les valeurs) | `input.cpp` (cas LJ seulement) |
| `usage` + `main` (analyse) | options de la ligne de commande et leurs priorités | `input.cpp` (seules `-i -n -s -nx -ny -nz -h`) |
| `random_pm` | générateur de Park-Miller | `setup.cpp` |
| `Sim::setup` | boîte, densité, constantes, grille de cellules et empreintes | `ljs.cpp`, `neighbor.cpp` |
| `Sim::create_atoms` | réseau FCC, vitesses aléatoires par atome, centre de masse à zéro, recalage à la température demandée | `setup.cpp` |
| `Sim::pbc` | ramène les positions dans la boîte (un seul rebord, comme miniMD) | `atom.cpp` |
| `Sim::build_neigh` | liste de voisins par cellules (reconstruite au pas 0 puis tous les K pas) | `neighbor.cpp` |
| `Sim::compute_force` | forces LJ à coupure, 3e loi de Newton, énergie et virial | `force_lj.cpp` |
| `Sim::initial_integrate` / `final_integrate` | Velocity-Verlet (demi-pas de vitesse / dérive / demi-pas) | `integrate.cpp` |
| `Sim::temperature` / `pressure` | T = somme(v²)/(3N−3), P = (T(3N−3)+virial)/(3V) | `thermo.cpp` |
| `main` (boucle + sortie) | boucle de simulation, affichage (pas 0, multiples de A, dernier pas), bilan `PERF_SUMMARY` | `ljs.cpp`, `timer.cpp` |

Les atomes sont stockés en tableaux plans `x, v, f` de taille `3*natoms`
(composante `d` de l'atome `i` en `a[i*3+d]`), comme miniMD.

## Ce qui est repris de miniMD

- **État initial** : réseau FCC de pas `alat = (4/rho)^(1/3)`, un atome par
  maille paire `(i+j+k)`, `natoms = 4*nx*ny*nz` ; vitesses issues de
  Park-Miller avec une graine propre à chaque atome
  (`n = k*(2ny)*(2nx) + j*(2nx) + i + 1`) et 5 appels jetés entre chaque
  composante ; annulation du centre de masse puis recalage à `t_request`.
- **Physique** : potentiel LJ `4*eps*(sr12 − sr6)` coupé à `rcut`, images
  périodiques par la **méthode de l'image minimale** (au lieu des atomes
  fantômes : en un seul processus, les ghosts de miniMD sont reconstruits à
  chaque pas à partir des positions locales, donc l'image minimale leur est
  exactement équivalente) ; force `48*sr6*(sr6−0.5)*sr2*eps`, énergie par
  paire `4*sr6*(sr6−1)*eps`, virial `rsq*force`.
- **Liste de voisins** : grille de `(5/6)*n` cellules par direction (comme
  miniMD, pour le cas LJ où 5 mailles correspondent à 3 cellules), portée
  d'empreinte `next` avec le facteur 0.999 de miniMD, coupure
  `rcut + skin`. Chaque paire est notée une fois (demi-liste), la 3e loi de
  Newton fait le reste dans `compute_force`.
- **Intégration** : Velocity-Verlet, `dtforce = dt/2`, ordre
  `v += dtforce*f ; x += dt*v ; (pbc) ; f = F(x) ; v += dtforce*f`,
  reconvoisinage au pas 0 puis tous les `K` pas.
- **Grandeurs** : `T = somme(v²)/(3N−3)`, `U = énergie totale / natoms`,
  `P = (T*(3N−3) + virial) / (3V)` ; affichage au pas 0, aux pas multiples de
  `A`, et au dernier pas s'il ne l'est pas.
- **Sortie** : mêmes en-têtes, même format des lignes de données
  (`%i %e %e %e %6.3lf`), même bilan `PERF_SUMMARY` (colonne `t_comm = 0` :
  les images périodiques ne sont pas séparées du reste).

## Ce qui est laissé de côté

- MPI, OpenMP, threads, GPU (hors périmètre : 1 thread / 1 process).
- Potentiel EAM, unités `metal`, lecture d'un fichier de données (`datafile`
  différent de `none`), sortie YAML, et les options de miniMD absentes de la
  ligne de commande.
- Atomes fantômes explicites (remplacés par l'image minimale).
- Tri des atomes (`atom.sort`) : sans effet sur T, U, P, il n'est pas fait.
- Types d'atomes : le cas LJ n'en a qu'un ; tous les atomes partagent
  `epsilon`/`sigma`.

## Choix de conception

- **Un seul fichier source** : plus court et plus lisible que les ~15 fichiers
  de miniMD, sans recopie (le code a été réécrit en suivant les formules).
- **Image minimale au lieu de ghosts** : plus court, pas d'échange de bordure,
  et exactement équivalent pour ce qui est mesuré (T, U, P).
- **Demi-liste de voisins** (chaque paire stockée une fois) : la force est
  appliquée aux deux atomes via la 3e loi de Newton ; c'est ce que fait miniMD
  (`halfneigh`).
- **Deux chemins dans `build_neigh`** :
  - *rapide* (cas normal) : empreinte « avant » comme miniMD (`halfneigh +
    ghost_newton`) — chaque paire de cellules distinctes n'est parcourue qu'une
    fois, dans la même cellule on ne garde que `j > i`. Pas de marqueur, pas de
    division (le repli périodique est fait par une addition/soustraction, les
    coordonnées de cellule sont précalculées au binage).
  - *robuste* (grille trop petite, `nbin ≤ 2*next+1` dans une direction) :
    empreinte complète avec dédoublon des cellules par marqueur. Il n'est
    activé que pour les très petites boîtes (le repli périodique ferait
    autrement visiter une cellule deux fois).
- **Nommage de la colonne Time** : temps écoulé depuis le début de la boucle
  de simulation (0 au pas 0), conformément au texte de l'énoncé.
- **`t_comm = 0`** : les images périodiques sont incluses dans le calcul des
  forces, pas séparées.
- **`nstat = 0`** : affichage du pas 0 et du dernier pas seulement — même
  comportement que miniMD (vérifié : valeurs identiques).
- **Erreurs** : option inconnue ou fichier illisible → message clair sur
  `stderr` et code de retour non nul (miniMD ignore certaines options ; le
  texte de l'énoncé prévaut).

## Limites

- Cas LJ uniquement, un seul type d'atome, boîte cubique.
- Le chemin rapide de la liste de voisins suppose `nbin > 2*next` par
  direction (vrai dès `nx,ny,nz ≥ 5` pour ce cas) ; sinon le chemin robuste
  prend le relais (plus lent mais correct).
- Performance : sur `-s 100`, sosieMD est un peu plus lent que miniMD en
  total (~15,5 s contre ~14 s), surtout à cause de la reconstruction des
  listes (l'image minimale + repli périodique à chaque paire contre la grille
  étendue sans repli de miniMD). La mémoire est équivalente (~2,5 Go,
  bien sous la limite des 8 Go).

## Mesures (in.param_analyse, machine de développement)

`-s 100` (4 000 000 atomes, 20 pas) :

|            | t_total (s) | t_force (s) | t_neigh (s) | mémoire max |
|---|---|---|---|---|
| sosieMD    | 15,50       | 10,15       | 4,95        | 2 512 764 ko |
| miniMD     | 13,92       | 10,71       | 2,70        | 2 492 408 ko |

T, U, P identiques au pas 0, écart relatif < 1e-5 (en pratique nul aux
chiffres affichés) à chaque pas affiché, sur `-s 10 -n 1`, `-s 10 -n 100`,
`-s 20 -n 200` et `-s 100`.
