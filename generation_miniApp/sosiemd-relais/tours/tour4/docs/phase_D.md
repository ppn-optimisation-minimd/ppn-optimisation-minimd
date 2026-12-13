# Phase D — options de compilation libres

Présentée à part : rien de ce qui suit ne change le dépôt (ni le code, ni son
Makefile). Les binaires sont construits par `docs/scripts/phase_d.py` à partir
de `git archive` des étiquettes `origine`, `recu` et de `HEAD` (version
finale, `c96b7de`), en passant `CXX` et `CXXFLAGS` à `make` en ligne de
commande.

## Jeux d'options

| nom | compilateur | options |
|---|---|---|
| groupe | GCC 16.2.1 | `-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer` (référence) |
| inline | GCC | `-Ofast -g -march=native -funroll-loops` (mise en ligne et pointeur de cadre libres) |
| lto | GCC | inline + `-flto=auto` |
| pgo | GCC | lto + PGO (`-fprofile-generate`, entraînement sur `-s 50 -n 60` sur le CPU 4, puis `-fprofile-use`) |
| clang | clang 22.1.8 | `-O3 -ffast-math -g -march=native -funroll-loops` |
| clang_lto | clang | clang + `-flto=thin` |

Exactitude : les 18 binaires donnent, sur trois cas (`-s 10 -n 100`,
`-s 12 -n 200`, `-nx 10 -ny 12 -nz 14 -n 100`, fichier `in.param_analyse`),
exactement les valeurs affichées d'`origine` (écart relatif maximal 0), et les
mêmes T, U, P finaux qu'`origine` sur les cas mesurés (colonnes T, U, P de
`docs/mesures/series.csv`).

## Cas du groupe [D_options, groupe]

5 exécutions alternées des 18 binaires, CPU 6. Médiane ± écart-type (s) ;
entre parenthèses, écart à la construction « groupe » de la même version et
verdict au seuil 2 × CV (c : concluant, n.c. : non concluant).

| version | options | t_total | t_force | t_neigh | init |
|---|---|---|---|---|---|
| origine | groupe | 8,083 ± 0,015 | 6,855 ± 0,001 | 0,907 ± 0,005 | 1,547 ± 0,012 |
| origine | inline | 7,943 ± 0,016 (−1,7 % c) | 6,894 (+0,6 % c) | 0,734 (−19,0 % c) | 1,207 (−22,0 % c) |
| origine | lto | 7,819 ± 0,011 (−3,3 % c) | 6,768 (−1,3 % c) | 0,732 (−19,3 % c) | 1,201 (−22,4 % c) |
| origine | pgo | 8,051 ± 0,014 (−0,4 % c) | 6,968 (+1,7 % c) | 0,750 (−17,3 % c) | 1,347 (−12,9 % c) |
| origine | clang | 7,715 ± 0,015 (−4,5 % c) | 6,585 (−3,9 % c) | 0,728 (−19,7 % c) | 1,225 (−20,8 % c) |
| origine | clang_lto | **7,690 ± 0,023 (−4,9 % c)** | 6,550 (−4,4 % c) | 0,729 (−19,7 % c) | 1,225 (−20,8 % c) |
| recu | groupe | 3,819 ± 0,036 | 2,925 ± 0,028 | 0,544 ± 0,005 | 1,051 ± 0,017 |
| recu | inline | **3,797 ± 0,041 (−0,6 % n.c.)** | 2,911 (−0,5 % n.c.) | 0,543 (−0,2 % n.c.) | 1,066 (+1,4 % n.c.) |
| recu | lto | 3,814 ± 0,025 (−0,1 % n.c.) | 2,925 (0,0 % n.c.) | 0,550 (+1,0 % n.c.) | 1,089 (+3,6 % c) |
| recu | pgo | 3,854 ± 0,015 (+0,9 % n.c.) | 2,949 (+0,8 % n.c.) | 0,551 (+1,3 % n.c.) | 1,134 (+7,9 % c) |
| recu | clang | 3,908 ± 0,026 (+2,3 % c) | 2,983 (+2,0 % c) | 0,562 (+3,3 % c) | 1,083 (+3,0 % n.c.) |
| recu | clang_lto | 3,868 ± 0,064 (+1,3 % n.c.) | 2,957 (+1,1 % n.c.) | 0,563 (+3,5 % c) | 1,076 (+2,4 % n.c.) |
| finale | groupe | 3,383 ± 0,012 | 2,859 ± 0,012 | 0,498 ± 0,003 | 0,985 ± 0,002 |
| finale | inline | **3,374 ± 0,071 (−0,3 % n.c.)** | 2,845 (−0,5 % n.c.) | 0,498 (0,0 % n.c.) | 0,992 (+0,7 % n.c.) |
| finale | lto | 3,409 ± 0,039 (+0,7 % n.c.) | 2,884 (+0,9 % n.c.) | 0,501 (+0,7 % n.c.) | 0,990 (+0,5 % n.c.) |
| finale | pgo | 3,444 ± 0,050 (+1,8 % n.c.) | 2,942 (+2,9 % n.c.) | 0,464 (−6,9 % c) | 1,025 (+4,1 % c) |
| finale | clang | 3,442 ± 0,076 (+1,7 % n.c.) | 2,909 (+1,7 % n.c.) | 0,506 (+1,7 % n.c.) | 1,017 (+3,2 % c) |
| finale | clang_lto | 3,415 ± 0,071 (+0,9 % n.c.) | 2,886 (+0,9 % n.c.) | 0,504 (+1,3 % n.c.) | 1,005 (+2,0 % n.c.) |

Mémoire maximale : 970,8 Mo (`origine`), 1080,4 Mo (`recu`, finale), quelles
que soient les options.

## Cas long [D_options, long]

5 exécutions alternées de 11 binaires (les meilleures options du cas du groupe
pour `origine` et `recu`, toutes pour la version finale), CPU 6.

Le premier tour est perturbé : la série a démarré juste après la reprise de la
machine (charge moyenne 3,4 sur une minute) ; `origine` y prend 50,7 s et
`origine` clang_lto 55,3 s, contre 33,4–36,3 s aux tours 2 à 5. Sur les
5 tours, les écarts-types d'`origine` montent à 6,5 et 9,7 s et rien n'est
concluant. Le tableau donne donc les tours 2 à 5 (n = 4, moins que les 5
demandés : à lire comme indicatif). Avec les 5 tours, les médianes sont de
0,02 à 0,08 s plus hautes pour `origine` et de 0,04 à 0,27 s plus hautes pour
`recu` et la finale (par exemple 11,659 s pour `recu` groupe, 10,172 s pour la
finale groupe) ; aucune conclusion ne change.

| version | options | t_total | t_force | t_neigh | init |
|---|---|---|---|---|---|
| origine | groupe | 36,130 ± 0,116 | 32,502 | 2,743 | 1,585 |
| origine | clang_lto | **33,604 ± 0,144 (−7,0 % c)** | 30,274 (−6,9 % c) | 2,188 (−20,2 % c) | 1,212 (−23,5 % c) |
| recu | groupe | 11,391 ± 0,342 | 8,818 | 1,626 | 1,050 |
| recu | inline | **11,300 ± 0,310 (−0,8 % n.c.)** | 8,758 (−0,7 % n.c.) | 1,621 (−0,3 % n.c.) | 1,051 (+0,1 % n.c.) |
| recu | clang_lto | 11,482 ± 0,274 (+0,8 % n.c.) | 8,876 (+0,7 % n.c.) | 1,670 (+2,8 % c) | 1,060 (+1,0 % n.c.) |
| finale | groupe | **10,040 ± 0,312** | 8,537 | 1,475 | 0,984 |
| finale | inline | 10,044 ± 0,171 (0,0 % n.c.) | 8,557 (+0,2 % n.c.) | 1,461 (−0,9 % n.c.) | 0,966 (−1,8 % n.c.) |
| finale | lto | 10,303 ± 0,295 (+2,6 % n.c.) | 8,793 (+3,0 % n.c.) | 1,484 (+0,6 % n.c.) | 0,975 (−0,9 % n.c.) |
| finale | pgo | 10,252 ± 0,155 (+2,1 % n.c.) | 8,837 (+3,5 % n.c.) | 1,388 (−5,9 % c) | 1,011 (+2,7 % n.c.) |
| finale | clang | 10,457 ± 0,102 (+4,2 % n.c.) | 8,936 (+4,7 % n.c.) | 1,492 (+1,2 % n.c.) | 0,994 (+1,1 % n.c.) |
| finale | clang_lto | 10,515 ± 0,327 (+4,7 % n.c.) | 8,987 (+5,3 % n.c.) | 1,502 (+1,9 % n.c.) | 0,996 (+1,2 % n.c.) |

Les CV des versions rapides (`recu`, finale) restent de 1,5 à 3 % sur ce
cas, même sans le premier tour : le bruit de la machine a monté pendant la
session (voir `JOURNAL.md`, it3 et it4).

Meilleures options libres retenues pour le tableau du rapport : clang_lto pour
`origine`, inline pour `recu`, et, pour la version finale, inline (cas du
groupe, −0,3 % n.c.) — aucune n'est meilleure que les options du groupe de
façon concluante.

## Lecture

- Sur `origine`, les options libres gagnent : `-fno-inline-functions` empêche
  la mise en ligne des petites fonctions de `Vec3` et du tri dans la
  construction de liste (t_neigh et init −19 à −22 % dès « inline ») ; clang
  produit en plus une boucle de forces plus rapide (−4 %).
- Sur `recu` et la version finale, aucune option libre ne gagne de façon
  concluante : les parties chaudes sont écrites en fonctions intrinsèques, dans
  des fonctions `inline` d'un même fichier ou des patrons, que GCC met en ligne
  même avec `-fno-inline-functions` ; il n'y a plus grand-chose à mettre en
  ligne ni à réordonner pour le compilateur. clang est un peu plus lent sur
  la boucle de forces (+1 à +2 %, supposé : ordonnancement différent des
  mêmes intrinsèques ; non analysé).
- PGO n'aide pas la boucle de forces (+0,8 à +2,9 %) ; il accélère la
  construction de la version finale (t_neigh −6,9 %), mais ralentit init
  (+4 %, init contient la création du système, entraînée sur un autre cas).
- Conclusion : les options du groupe sont, pour la version finale, aussi
  bonnes que les meilleures options libres essayées (écart sous le bruit).
