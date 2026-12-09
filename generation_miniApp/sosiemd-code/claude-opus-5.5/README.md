# sosieMD

sosieMD refait, sur un seul processus et un seul thread, la simulation Lennard-Jones de
[miniMD](https://github.com/Mantevo/miniMD) (variante *ref*, projet Mantevo). Il part du même
état initial et suit la même physique et la même intégration, puis affiche les mêmes grandeurs.
Les valeurs de T, U et P sont celles de `miniMD/miniMD_openmpi`. Le code a été écrit à partir de
la lecture de miniMD, sans en recopier les fichiers : 636 lignes de C++17, contre environ 6 600
pour miniMD.

## Compiler

    make                          # produit ./sosieMD (g++, C++17, bibliothèque standard seule)
    make clean                    # supprime build/ et sosieMD
    make clean && make CXXFLAGS="-O2 -g"   # autres options d'optimisation

Par défaut : `-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`.
Le Makefile ajoute toujours `-std=c++17 -Wall -Wextra`. La compilation ne produit aucun
avertissement, même avec `-Wpedantic -Wshadow`.

## Lancer

    ./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]

| option | effet |
|---|---|
| `-i fichier` | fichier d'entrée au format miniMD (défaut : `in.param_analyse`) |
| `-n pas` | nombre de pas (remplace celui du fichier ; 0 est accepté) |
| `-s taille` | nx = ny = nz = taille |
| `-nx/-ny/-nz N` | une dimension ; l'emporte sur `-s`. Sans `-s`, `-nx` donne aussi sa valeur à ny et nz quand `-ny` ou `-nz` ne sont pas donnés |
| `-h` | aide |

Une option inconnue, une valeur manquante ou invalide, un fichier illisible ou un paramètre
incohérent (K < 1, densité ≤ 0…) arrêtent le programme avec un message sur la sortie d'erreur
et le code de retour 1.

Le fichier d'entrée suit le format de miniMD. Les deux premières lignes sont ignorées ; les
douze suivantes donnent, dans l'ordre : unités (`lj` seulement), fichier de données (`none`
seulement), type de force (`lj` seulement), epsilon et sigma, nx ny nz, nombre de pas, dt,
température initiale, densité, K (reconstruction des voisins), rayon de coupure et peau, A
(affichage ; 0 = pas 0 et dernier pas). Chaque ligne peut se terminer par un commentaire libre.

Sortie standard : des lignes `#` d'information, puis l'en-tête `# Timestep T U P Time` et une
ligne `"%i %e %e %e %6.3lf"` pour le pas 0, chaque multiple de A et le dernier pas. Viennent
ensuite `# Performance Summary:`, l'en-tête des colonnes et la ligne
`1 1 nsteps natoms t_total t_force t_neigh t_comm t_other perf perf PERF_SUMMARY 0.000000`.

## Valider

    ./valider.sh                                   # les 4 cas de l'énoncé (environ 1 min)
    ./valider.sh "-s 5 -n 300" "-nx 3 -ny 5 -n 50"   # d'autres cas
    MINIMD=/chemin/miniMD ENTREE=essais/in.K1 TOL=1e-5 ./valider.sh ""

Le script compile sosieMD si besoin, lance les deux programmes avec les mêmes options et compare
T, U et P à chaque pas affiché. Au pas 0, les valeurs doivent être identiques telles
qu'affichées ; ensuite, l'écart relatif doit rester sous `TOL`. Il affiche un tableau (cas, pas,
grandeur, miniMD, sosieMD, écart) et sort avec 1 si un cas échoue, 2 si miniMD est introuvable.

`essais/` contient les fichiers d'entrée des essais complémentaires (voir « Résultats ») et
`faux_minimd.sh`, un miniMD volontairement faussé de 2e-5 qui sert à vérifier que le script
détecte bien un échec.

## Organisation du code

| fichier | lignes | rôle |
|---|---|---|
| `src/params.hpp/.cpp` | 150 | ligne de commande, fichier d'entrée, contrôles, `fail()` |
| `src/system.hpp/.cpp` | 171 | atomes : réseau FCC, vitesses initiales, température, demi-pas de Verlet, repliement dans la boîte, images périodiques |
| `src/neighbor.hpp/.cpp` | 151 | grille de cases, tri des atomes par case, demi-liste de voisins |
| `src/force.hpp/.cpp` | 65 | forces Lennard-Jones, énergie, viriel |
| `src/main.cpp` | 99 | initialisation, boucle, thermodynamique, chronomètres, bilan |

Les atomes réels occupent `x[0, nlocal)`. Leurs images périodiques (*ghosts*) sont rangées à la
suite, de sorte que la liste de voisins et les forces n'ont jamais à traiter la périodicité.
Déroulement :

    initialisation : réseau + vitesses ; reconstruction ; forces ; affichage du pas 0
    pour chaque pas :
        v += f dt/2 ; x += v dt                       (System::first_half_step)
        si pas multiple de K : reconstruction         (wrap, sort_atoms, build_images, build)
        sinon               : positions des images    (update_images)
        forces ; forces des images rendues aux atomes (LennardJones::compute, fold_image_forces)
        v += f dt/2                                   (System::second_half_step)
        affichage si pas multiple de A ou dernier pas

Les chronomètres correspondent à ceux de miniMD. `t_force` mesure le calcul des forces.
`t_neigh` couvre le tri par case, le classement en cases et la liste de voisins. `t_comm` couvre
la gestion des images : repliement, création, mise à jour, report des forces. `t_other` vaut
`t_total` moins les trois autres. miniMD compte le tri dans `t_comm`.

## Ce que chaque partie reprend de miniMD

| sosieMD | miniMD | repris à l'identique |
|---|---|---|
| `params.cpp` | `input.cpp`, options de `ljs.cpp` | format du fichier, `cutneigh = coupure + peau`, priorité des options |
| `create_system` | `create_box`, `create_atoms`, `create_velocity`, `random` (`setup.cpp`) | maille `(4/ρ)^(1/3)` ; sites `0.5·a·(i,j,k)` avec `i+j+k` pair ; générateur de Park-Miller (Schrage) dont la graine est le numéro du site `k·2ny·2nx + j·2nx + i + 1`, en gardant les 6e, 12e et 18e tirages ; vitesse moyenne retirée ; mise à l'échelle par `sqrt(T/T₀)` |
| `wrap`, `build_images`, `update_images`, `fold_image_forces` | `Atom::pbc`, `Comm::borders`, `communicate`, `reverse_communicate` (un seul processus) | tranches `[0, rc]` décalées de +L et `[L−rc, L]` de −L, bornes incluses ; dimensions x, y puis z, en recopiant aussi les images déjà créées (arêtes et coins) ; répétition `int(rc/L + 1)` fois si la boîte est plus petite que rc ; même ordre d'opérations pour les positions des images |
| `Neighbor` | `Neighbor::setup`, `coord2bin`, `binatoms`, `build` ; `Atom::sort` | `nbin = int(5/6·n)` ; même grille et même arrondi de la case d'une position ; même stencil, facteur 0,999 compris ; même demi-liste « ghost newton » (dans la case de i : `j > i` pour deux atomes, ordre z, y, x pour une image) ; test `r² ≤ rc²` ; tri des atomes par case à chaque reconstruction |
| `LennardJones::compute` | `ForceLJ::compute_halfneigh<EVFLAG, 1>` | `r² < rc²`, `sr6 = σ⁶/r⁶`, `F/r = 48 ε sr6 (sr6 − 0,5)/r²`, énergie `4 ε sr6 (sr6 − 1)`, viriel `r²·F/r`, troisième loi de Newton y compris sur les images ; énergie et viriel calculés seulement aux pas affichés |
| `first/second_half_step` | `Integrate::initialIntegrate`, `finalIntegrate`, `run` | velocity Verlet, masse 1, reconstruction tous les K pas (`pas % K == 0`) |
| `temperature`, `print_thermo` | `Thermo::temperature`, `energy`, `pressure` | `T = Σv² · 1/(3N−3)`, `U = E/N`, `P = (T(3N−3) + W) / (3V)` |

**Laissé de côté** : potentiel EAM, unités metal, lecture d'un fichier de données LAMMPS, MPI
(grille de processus, `exchange`, messages), OpenMP, sortie YAML, et toutes les options absentes
de la ligne de commande ci-dessus (`-t`, `--teams`, `-b`, `--half_neigh`, `-gn`, `--sort`,
`--ntypes`, `-f`, `-u`, `-p`, `-o`, `--check_exchange`…). Sont aussi écartés : les variantes
de force (liste complète, `compute_original`, version multithread), `xold`, et le second calcul
des forces après la boucle (sosieMD calcule directement l'énergie et le viriel au dernier pas,
sur les mêmes positions). Enfin, les **types d'atomes** sont absents : miniMD tire un type au
hasard (`rand() % 4`) pour chaque atome, mais tous les couples de types ont les mêmes ε et σ,
donc ces types n'ont aucun effet.

## Choix de conception

- **Images périodiques plutôt qu'image minimale.** Avec les images, sosieMD retrouve exactement
  l'ensemble de paires de miniMD, y compris quand la boîte est plus petite que 2·rc (un atome
  voit alors plusieurs images d'un même voisin, voire les siennes ; `-s 1` à `-s 3` concordent).
  Chaque image mémorise sa source et son décalage. Une image d'image (arête, coin) a pour source
  une image : les positions sont donc mises à jour dans l'ordre de création et les forces
  reportées dans l'ordre inverse.
- **Même grille, même stencil, mêmes arrondis que miniMD.** La liste de voisins sert K pas
  d'affilée : une paire qui n'y figure pas n'interagit pas avant la reconstruction suivante. Il
  faut donc retenir exactement les mêmes paires que miniMD, y compris dans les cas limites :
  facteur 0,999 du stencil, comparaisons `≤` et `<`, atome posé sur une frontière de case
  (fréquent sur le réseau initial).
- **Structures compactes.** Les cases et la liste de voisins sont rangées en format CSR (un
  tableau d'indices et un tableau de débuts, remplis par un tri par dénombrement). miniMD
  utilise des tableaux à capacité fixe par case et par atome. À la première construction, la
  liste est réservée d'après le nombre de paires attendu (demi-sphère de rayon `cutneigh` à la
  densité moyenne, plus 20 %), ce qui évite les copies dues à la croissance d'un `std::vector` :
  le pic mémoire à `-s 100` passe de 1,45 Go à 1,07 Go. Si l'estimation est trop basse, la
  liste grandit normalement.
- **Tri des atomes par case** à chaque reconstruction, comme miniMD (`sort_every = K`), et aussi
  dès l'initialisation, ce que miniMD ne fait pas. Ce tri améliore la localité mémoire et ne
  change que l'ordre des sommes, donc les arrondis.
- **Disposition des données** : `std::vector<std::array<double,3>>` (x, y, z contigus, comme
  `PAD = 3` dans miniMD). Les fonctions chaudes (`compute`, `build`, `bin_atoms`, demi-pas,
  images) restent des fonctions séparées et apparaissent telles quelles dans un profil.
- **Pas d'optimisation fine** : ni intrinsèques, ni vectorisation manuelle, ni parallélisme.

## Écarts volontaires avec miniMD (l'énoncé prime)

- **A = 0** : miniMD s'arrête sur une division par zéro (SIGFPE). sosieMD affiche le pas 0 et
  le dernier pas, qui concordent avec miniMD lancé avec A = nombre de pas.
- **`-ny` ou `-nz` sans `-nx`** : miniMD les ignore (par exemple `-s 6 -nz 3` donne 6×6×6) ;
  sosieMD les applique (6×6×3, identique à miniMD lancé avec `-nx 6 -ny 6 -nz 3`).
- **`-n 0`** : miniMD l'ignore et garde le nombre de pas du fichier ; sosieMD fait 0 pas.
- **Colonne Time de la dernière ligne** quand le dernier pas n'est pas un multiple de A :
  miniMD affiche une valeur fausse, mesurée après la boucle (par exemple 1.2 s pour un pas
  de 0.4 ms) ; sosieMD affiche le temps réellement écoulé.
- **Entrées invalides** (K = 0, taille ≤ 0, valeur illisible, unités autres que `lj`…) : arrêt
  avec un message, là où miniMD plante, ignore la valeur ou continue.
- **Atome sorti de plus d'une boîte entre deux reconstructions** (simulation instable) : arrêt
  avec un message. Dans ce cas, le comportement de miniMD est indéfini (case hors grille).
- `t_extra` vaut 0 ; le tri est compté dans `t_neigh` et non dans `t_comm`.

## Résultats

**Validation** (`./valider.sh`, entrée `in.param_analyse`) : les 27 valeurs comparées (3 grandeurs à chaque pas affiché ; le pas 0 de `-s 10 -n 100` est celui de `-s 10 -n 1`) sont
identiques aux 7 chiffres affichés, soit un écart relatif nul à cette précision.

| cas | pas | T miniMD = sosieMD | U miniMD = sosieMD | P miniMD = sosieMD |
|---|---|---|---|---|
| -s 10 -n 1 | 0 | 1.440000e+00 | -6.773368e+00 | -5.019973e+00 |
| -s 10 -n 1 | 1 | 1.438102e+00 | -6.770515e+00 | -5.001541e+00 |
| -s 10 -n 100 | 100 | 7.208599e-01 | -5.701261e+00 | 5.236926e-01 |
| -s 20 -n 200 | 0 | 1.440000e+00 | -6.773368e+00 | -5.019707e+00 |
| -s 20 -n 200 | 100 | 7.522746e-01 | -5.750134e+00 | 2.187181e-01 |
| -s 20 -n 200 | 200 | 7.571498e-01 | -5.758905e+00 | 1.900173e-01 |
| -s 100 | 0 | 1.440000e+00 | -6.773368e+00 | -5.019670e+00 |
| -s 100 | 20 | 6.431060e-01 | -5.584275e+00 | 8.210238e-01 |

Les essais complémentaires suivants sont aussi identiques aux 7 chiffres à chaque pas affiché :
- petites boîtes `-s 1`, `-s 2`, `-s 3` (300 pas) ;
- boîte non cubique `-nx 3 -ny 5 -nz 7` ;
- `-s 10 -n 500` avec A = 10 ;
- les fichiers de `essais/` : ε = 0,8 et σ = 1,1 à densité 0,6 ; K = 1 ; peau nulle ; K = 150
  (liste périmée) ; densité 1,2 ; densité 0,3 ; coupure 4,0 ;
- le cas par défaut sans argument (131 072 atomes).

**Performance et mémoire, `-s 100`** (4 000 000 d'atomes, 20 pas, une seule machine, deux
exécutions concordantes) :

| | t_total | t_force | t_neigh | t_comm | initialisation | mémoire max (RSS) |
|---|---|---|---|---|---|---|
| miniMD_openmpi | 13,9 s | 10,7 s | 2,70 s | 0,20 s | ≈ 20 s | 2 272 Mo |
| sosieMD | 10,4 s | 7,3 s | 2,65 s | 0,10 s | 2,2 s | 1 068 Mo |

## Limites

- **Divergence des trajectoires longues.** La dynamique est chaotique : un écart d'arrondi
  (ordre des sommes, contractions FMA permises par `-Ofast`) croît d'un facteur 10 à 100
  par unité de temps. Avec dt = 0,005, sosieMD et miniMD sont identiques aux 7 chiffres jusqu'à
  environ 1 000 pas, puis l'écart dépasse 1e-5 vers 1 300 pas (`-s 10` et `-s 20`). Avec
  dt = 0,01 (`essais/in.dt01`), le seuil est franchi entre les pas 600 et 700. Il ne s'agit
  pas d'une différence de physique : sosieMD compilé en `-O2` s'écarte de sosieMD en `-Ofast` au même pas et dans les
  mêmes proportions (2,6e-7 au pas 600 contre 7,9e-7 face à miniMD). Seule une reproduction au
  bit près, avec le même ordre d'opérations et les mêmes choix du compilateur, l'éviterait.
- Quand P (ou une autre grandeur) passe près de 0, l'écart relatif n'a plus de sens, même si
  l'écart absolu reste minuscule.
- sosieMD refuse les systèmes où `8·nx·ny·nz ≥ 2³¹ − 1` : les graines du générateur sont des
  `int`, que miniMD laisserait déborder sans prévenir. La mémoire vaut environ 270 octets par
  atome à la densité 0,8442 (1 068 Mo pour 4 millions d'atomes), soit environ 30 millions
  d'atomes dans 8 Go.
- Sous `-Ofast`, l'arithmétique suppose qu'il n'y a ni NaN ni infini ; une simulation qui
  explose est détectée (atome hors de la boîte ou de la grille), mais sans garantie.
- La pression ne contient pas de correction de queue, et le potentiel n'est pas décalé à la
  coupure ; c'est aussi le cas de miniMD.
- Testé avec g++ 16.2.1 sous Linux uniquement.
