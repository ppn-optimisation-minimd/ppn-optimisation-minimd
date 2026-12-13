# sosieMD

Dynamique moléculaire d'un fluide de Lennard-Jones en boîte périodique : C++17,
bibliothèque standard, double précision, un seul thread.

## Compiler

    make
    make clean

Les options de compilation se remplacent par `make CXXFLAGS="-O2 -Wall -Wextra"`.
`make` ne voit pas qu'elles ont changé : faire `make clean` avant (ou `make -B`).
`-std=c++17` est toujours ajouté.

## Lancer

    ./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]

| Option | Effet |
|---|---|
| `-i` | fichier d'entrée (défaut : `in.param_analyse`) |
| `-n` | nombre de pas |
| `-s` | nombre de mailles dans les trois directions |
| `-nx`, `-ny`, `-nz` | une direction, l'emporte sur `-s` ; sans `-s`, `-nx` seul vaut pour les trois |
| `-h` | aide |

Une erreur donne un message sur la sortie d'erreur et le code de retour 1.

`./valider.sh` compile si nécessaire, rejoue le tableau de validation et donne
pour chaque cas les écarts, les durées et la mémoire maximale. Le cas `-s 100`
demande environ 1 Go et une dizaine de secondes.

## Organisation

| Fichier | Contenu |
|---|---|
| `src/main.cpp` | intégration, affichages, chronométrage, bilan |
| `src/parameters.*` | fichier d'entrée, options, contrôle des valeurs |
| `src/system.*` | état du système, positions et vitesses initiales |
| `src/neighbor.*` | repliement, cellules, tri des atomes, liste de voisins |
| `src/force.*` | force de Lennard-Jones, énergie, viriel |
| `src/vec3.hpp` | vecteur de trois `double`, complété à 32 octets |
| `valider.sh` | validation |

Déroulement d'un pas (`simulate` dans `main.cpp`) : `advancePositions`, puis
`NeighborList::build` si le pas est multiple de K, puis le calcul des forces,
puis `advanceVelocities`. Entre deux calculs de forces, la fin d'un pas
(`advanceVelocities`) et le début du suivant (`advancePositions`) ne font pas de
parcours à part : `computeForcesAndAdvance` les fait atome par atome, dès que la
force de l'atome est complète, pendant le calcul des forces. Seuls les pas
affichés (`computeForcesAndSums`) gardent les deux passes séparées, parce que
l'affichage demande les vitesses de fin de pas.

## Choix de conception

**Tri des atomes.** À chaque construction, les atomes sont renumérotés par
cellule (tri par dénombrement). Une cellule, ou une rangée de cellules, est alors
un simple intervalle d'indices, sans liste chaînée, et des atomes proches dans
l'espace le restent en mémoire. Les forces étant recalculées juste après, leur
tableau sert d'espace de travail au tri.

**Cellules.** Leur côté est d'environ (rc+rs)/2, agrandi à basse densité pour
qu'il n'y ait jamais plus de cellules que d'atomes : la mémoire dépend du nombre
d'atomes, pas du volume.

**Demi-liste.** Chaque paire figure une fois, au format CSR (`first`,
`neighbors`), et la force est appliquée aux deux atomes. L'unicité vient du
demi-voisinage : chaque cellule n'explore que les décalages (dz, dy, dx) positifs
dans l'ordre lexicographique, plus, dans la cellule elle-même, les atomes suivants.

**Images périodiques.** Il n'y a pas d'atomes fantômes. Les cellules explorées
hors de la boîte sont ramenées dedans, avec un décalage entier de boîtes. Les
paires de décalage non nul vont dans une liste à part, `imagePairs` (i, j, numéro
du décalage), de l'ordre de 2 % des paires pour 4 millions d'atomes. L'image est
donc figée jusqu'à la construction suivante. Le procédé convient aussi à une
boîte plus petite que le rayon de coupure : un atome peut être voisin de
plusieurs images d'un autre, ou des siennes.

**Énergie et viriel.** Une version de la boucle de forces (paramètre de patron
`withSums`) ne les calcule qu'aux pas affichés.

**Forces nulles à l'entrée.** Le calcul des forces les ajoute paire par paire
dans `f`, qu'il attend nul : la remise à zéro est faite au passage par celui qui
lit `f` en dernier (`computeForcesAndAdvance`, ou `advancePositions` après un pas
affiché), et par `NeighborList::build`, qui se sert de `f` comme espace de
travail.

**Intégration dans la boucle de forces.** Dans la liste intérieure, tout voisin
j de l'atome i vérifie j > i (atomes triés par cellule, demi-voisinage tourné
vers les cellules suivantes, paires à travers les bords à part). Les paires de
bord étant calculées en premier, la force de i est complète à la fin de sa
liste, et ni `f[i]` ni `x[i]` ne sont plus lus ensuite : `computeForcesAndAdvance`
met alors à jour `v[i]` et `x[i]` et remet `f[i]` à zéro, avec les mêmes
opérations que la passe d'intégration.

## Version vectorielle (AVX2)

Compilé avec AVX2 et FMA (`-march=native` sur x86-64 récent), `force.cpp` et
`neighbor.cpp` utilisent des fonctions intrinsèques (`<immintrin.h>`), sous
`#if defined(__AVX2__) && defined(__FMA__)`. Sinon (par exemple
`-march=x86-64`, ou un processeur ARM), un chemin scalaire portable fait le même
calcul ; la non-régression teste les deux. Ce que cela impose aux données :

- `Vec3` occupe 32 octets (`alignas(32)`, 4e composante toujours nulle) : une
  position se lit en une instruction. Mémoire : environ 11 % de plus.
- La liste de chaque atome est complétée à un multiple de 4, et à au moins 4,
  par des places qui désignent l'atome lui-même ; `imagePairs` est complétée à
  un multiple de 4 par des paires (0, 0, image nulle). Ces places sont à distance
  nulle et ne contribuent à rien.
- La boucle de forces parcourt un atome à la fois, sa liste par groupes de quatre
  voisins, sans saut dépendant des données : la coupure et les places de
  complément sont des masques. Les différences de positions sont transposées
  en colonnes (x, y, z de quatre paires) ; la force sur i y est accumulée dans
  trois registres pendant la liste, et sommée une fois par atome.
- La construction prépare une fois par cellule la liste des candidats de son
  demi-voisinage, que chaque atome parcourt quatre par quatre (`findAmong`).
  Pour une cellule dont le demi-voisinage est dans la boîte, les rangées de
  cellules à explorer sont à une distance fixe dans la numérotation, calculée
  une fois par construction : aucun calcul d'image.

Les arrondis diffèrent de la version scalaire (ordre des opérations, forme du
facteur de force) ; les résultats restent dans la tolérance de 10⁻⁶.

**Durées.** `t_force` couvre toutes les paires, y compris celles des bords, et,
aux pas non affichés, l'intégration faite dans la boucle de forces. `t_neigh`
comprend le repliement des positions, le tri et la remise à zéro de `f`.
`t_other` ne compte plus que l'intégration des pas affichés (et du premier
demi-pas) et l'affichage.
`t_comm` vaut 0, la gestion des images n'étant pas séparée.

## Choix faits là où la spécification laisse le champ libre

- Fichier d'entrée invalide (valeur manquante, K < 1, densité négative, etc.) :
  erreur. Une option répétée : la dernière l'emporte.
- `-nx` et `-ny` sans `-nz` ni `-s` : nz garde la valeur du fichier.
- `-n 0` est accepté : seul le pas 0 est affiché, et la performance vaut 0.
- Si la simulation diverge (position infinie, ou à plus de 10⁹ boîtes), le
  programme s'arrête avec une erreur à la construction de liste suivante.
- L'ordre des atomes en mémoire est libre et change à chaque construction.

## Limites

- Les indices d'atomes sont des `int` : 4·nx·ny·nz doit être inférieur à 2³¹.
- Les arrondis dépendent du compilateur et de ses options. Le système étant
  chaotique, ces écarts grandissent avec le nombre de pas : sur une très longue
  simulation, deux programmes corrects finissent par donner des valeurs différentes.
- Une liste trop rarement reconstruite (K grand, rs petit) manque des paires :
  c'est le comportement demandé, il n'y a pas de contrôle des déplacements.
- À la limite exacte r = rc+rs, l'arrondi décide si la paire est dans la liste.
- Une paire à distance nulle (deux atomes confondus) est ignorée : force et
  énergie nulles, comme les places de complément de la liste (la version
  d'origine donnait une force infinie).
