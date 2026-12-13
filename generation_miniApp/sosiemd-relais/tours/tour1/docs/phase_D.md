# Phase D — options de compilation libres

Résultats rapportés à part : ils ne changent pas le Makefile du dépôt (options du
groupe), qui reste la référence de toutes les mesures des phases A à C.

## Méthode

- Construction : `docs/scripts/phase_d.py`. Les sources sont extraites par `git
  archive` (étiquette `origine`, et `HEAD` pour la version finale) dans
  `travail/phaseD/<version>_<variante>/`, puis compilées par
  `make -B CXX=… CXXFLAGS=…` : le Makefile, inchangé, reprend `CXXFLAGS` à
  l'édition de liens, ce que LTO et PGO demandent.
- Vérification : `docs/scripts/nonreg.py --binaire <binaire>` (référence :
  origine avec les options du groupe ; catégorie stricte). Les 12 binaires
  passent la version rapide (32 cas) ; les deux variantes retenues pour le
  tableau final passent aussi la version complète (34 cas).
- Mesure : série `phaseD_tri` (cas du groupe, 12 binaires alternés, 5 exécutions
  chacun, CPU 6) pour choisir, puis série `finale` (cas du groupe et cas long)
  pour le tableau des 4 combinaisons (`docs/RAPPORT.md`, §3).

| Variante | Compilateur | Options |
|---|---|---|
| groupe | g++ 16.2 | `-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer` |
| inline | g++ 16.2 | `-Ofast -g -march=native -funroll-loops` (mise en ligne et pointeur de cadre libres) |
| lto | g++ 16.2 | inline + `-flto=auto` |
| pgo | g++ 16.2 | lto + PGO : `-fprofile-generate -fprofile-update=single`, entraînement sur `-s 50 -n 60` (500 000 atomes, cas différent des cas mesurés, CPU 4), puis `-fprofile-use` |
| clang | clang 22.1 | `-O3 -ffast-math -g -march=native -funroll-loops` (`-Ofast` est déclaré obsolète par clang ; même sens) |
| clang_lto | clang 22.1 | clang + `-flto=thin` (éditeur de liens système avec le greffon LLVM ; `lld` absent) |

Techniques en une ligne :
- **mise en ligne** (`inline`) : le compilateur recopie le corps d'une petite
  fonction à l'endroit de l'appel, ce qui supprime l'appel et permet d'optimiser
  l'ensemble ; `-fno-inline-functions` l'interdit pour les fonctions non
  déclarées `inline`.
- **LTO** (optimisation à l'édition de liens) : le compilateur voit tout le
  programme d'un coup au lieu d'un fichier à la fois (mise en ligne entre
  fichiers, par exemple `dot` ou `wrapCoordinate`).
- **PGO** (optimisation guidée par un profil) : une première compilation
  instrumentée compte, sur une exécution d'entraînement, les passages dans chaque
  branche et boucle ; la seconde compilation s'en sert (ordre du code, mise en
  ligne, déroulage).

## Résultats de la série de tri (cas du groupe, médianes de 5, CPU 6)

| Version | Variante | t_total (s) | CV | t_force | t_neigh | t_other | init | mémoire (Mo) |
|---|---|---|---|---|---|---|---|---|
| origine | groupe | 8,047 | 0,08 % | 6,852 | 0,903 | 0,290 | 1,546 | 971 |
| origine | inline | 7,898 (−1,9 %) | 0,07 % | 6,884 | 0,724 | 0,290 | 1,192 | 971 |
| origine | lto | 7,775 (−3,4 %) | 0,06 % | 6,766 | 0,722 | 0,289 | 1,175 | 971 |
| origine | pgo | 7,983 (−0,8 %) | 0,17 % | 6,953 | 0,736 | 0,293 | 1,328 | 971 |
| origine | clang | 7,686 (−4,5 %) | 0,46 % | 6,624 | 0,722 | 0,344 | 1,201 | 971 |
| origine | **clang_lto** | **7,667 (−4,7 %)** | 0,49 % | 6,610 | 0,716 | 0,344 | 1,198 | 971 |
| finale¹ | **groupe** | **3,760** | 0,61 % | 2,922 | 0,538 | 0,299 | 1,050 | 1 080 |
| finale¹ | inline | 3,754 (−0,2 %, n. c.) | 0,65 % | 2,919 | 0,540 | 0,298 | 1,044 | 1 080 |
| finale¹ | lto | 3,809 (+1,3 %) | 0,61 % | 2,966 | 0,545 | 0,298 | 1,067 | 1 080 |
| finale¹ | pgo | 3,811 (+1,4 %) | 0,50 % | 2,976 | 0,537 | 0,301 | 1,107 | 1 080 |
| finale¹ | clang | 4,338 (+15,4 %) | 0,37 % | 3,480 | 0,554 | 0,303 | 1,092 | 1 080 |
| finale¹ | clang_lto | 4,326 (+15,1 %) | 0,53 % | 3,472 | 0,554 | 0,301 | 1,086 | 1 080 |

¹ « finale » de la série de tri = commit `9a503a9` (it12) ; le commit livré
(`414d60d`) n'y change que des commentaires, le README et la réserve de la
liste (code machine de la boucle de forces identique). Les écarts sont relatifs
à la variante « groupe » de la même version ; seuil de conclusion 2 × CV
(≈ 1,2 % pour la version finale).

## Lecture

- **Origine.** Toutes les options libres gagnent un peu. La mise en ligne gagne
  surtout sur la construction de la liste (t_neigh 0,903 → 0,724 s ; supposé, non
  vérifié dans le code machine : mise en ligne des petites fonctions de
  `neighbor.cpp` et de `system.cpp`) et l'initialisation (1,55 → 1,19 s) ; la boucle de forces
  ne change presque pas (elle est limitée par ses sauts mal prédits, voir
  `analyse_B.md`). clang fait la meilleure boucle de forces (6,61 s). PGO, entraîné
  sur un autre cas, ne gagne presque rien.
- **Version finale.** Aucune option libre ne gagne : le code est écrit avec des
  fonctions intrinsèques et ses fonctions utiles sont déjà `inline` ; LTO et PGO
  perdent 1,3 à 1,4 % (concluant, cause non recherchée). clang perd 15 % sur
  t_force : en `-ffast-math`, il réassocie la somme ajoutée à f[i] en une chaîne
  de 4 fma qui part de la valeur lue dans f[i]
  (`vfmadd213pd (%rcx,%rbx,1),…` puis 3 `vfmadd231pd` sur le même registre,
  puis l'écriture) : la chaîne de dépendance d'un groupe de 4 voisins au suivant
  passe de « transfert mémoire + 1 addition » à « transfert mémoire + 4 fma »,
  alors que GCC calcule d'abord la somme des quatre forces puis fait une seule
  addition. Compteurs (CPU 4) : cycles 25,5 G (GCC) contre 29,1 G (clang), pour
  moins d'instructions (82,0 G contre 83,9 G) et autant d'erreurs de prédiction.
- **Conséquence pour le dépôt.** Les options du groupe sont les meilleures pour
  la version finale ; une écriture qui empêcherait la réassociation (somme dans un
  registre avant l'ajout à f[i], ce que GCC fait déjà) pourrait rendre clang
  compétitif : piste non essayée, notée dans `RELAIS.md`.

Combinaisons retenues pour le tableau final : origine × groupe, origine ×
clang_lto (meilleure option libre), finale × groupe, finale × inline (meilleure
option libre, non concluante).
