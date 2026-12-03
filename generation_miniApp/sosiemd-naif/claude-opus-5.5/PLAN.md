# Plan de sosieMD

## Choix de départ

- Atomes rangés par cellule, physiquement, à chaque construction de la liste :
  une cellule est alors un simple intervalle d'indices.
- Demi-liste de voisins (chaque paire une fois), au format CSR.
- Pas d'atomes fantômes : les rares paires qui traversent un bord de la boîte
  vont dans une liste à part, avec le décalage périodique figé à la construction.
  Valable aussi quand la boîte est plus petite que le rayon de coupure.

## Fichiers

| Fichier | Rôle |
|---|---|
| `Makefile` | compilation, `clean` |
| `src/vec3.hpp` | vecteur de trois `double` |
| `src/parameters.{hpp,cpp}` | fichier d'entrée et ligne de commande |
| `src/system.{hpp,cpp}` | état du système, positions et vitesses initiales |
| `src/neighbor.{hpp,cpp}` | cellules, tri des atomes, liste de voisins |
| `src/force.{hpp,cpp}` | force de Lennard-Jones, énergie, viriel |
| `src/main.cpp` | intégration, affichages, bilan |
| `valider.sh` | rejoue le tableau de validation |
| `README.md` | documentation |

## Étapes

- [x] 1. Lecture de l'entrée et options, cas d'erreur
- [x] 2. Positions et vitesses : T au pas 0
- [x] 3. Liste de voisins et forces : U et P au pas 0
- [x] 4. Un pas (`-s 10 -n 1`)
- [x] 5. 100 pas (`-s 10 -n 100`), reconstructions comprises
- [x] 6. `-s 20 -n 200`
- [x] 7. `-s 100` : valeurs, temps, mémoire
- [x] 8. Cas hors tableau : petites boîtes, boîtes non cubiques, autres rho/rc/K/A
- [x] 9. `valider.sh`, `README.md`, `-Wall -Wextra`
