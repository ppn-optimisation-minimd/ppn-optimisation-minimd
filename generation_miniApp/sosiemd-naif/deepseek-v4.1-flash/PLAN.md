# Plan de développement de sosieMD

## Objectif
Écrire un programme C++17 de dynamique moléculaire Lennard-Jones, mono-thread,
en double précision, avec liste de voisins et complexité linéaire en nombre
d'atomes.

## État

Toutes les étapes prévues sont terminées et validées avec `valider.sh` :

- [x] Squelette Makefile / sources, lecture du fichier et ligne de commande.
- [x] Réseau FCC, vitesses congruentielle, centrage et rescale ; pas 0.
- [x] Cellules, liste de voisins, forces, énergie potentielle et viriel.
- [x] Un pas Verlet : `-s 10 -n 1` validé.
- [x] `-s 10 -n 100` validé.
- [x] `-s 20 -n 200` validé.
- [x] `-s 100` validé.
- [x] Bilan de performance, `valider.sh`, `README.md`, mesures mémoire.
- [x] Compilation sans avertissement avec `-Wall -Wextra`.
- [x] Vérification des erreurs d'entrée et des options de ligne de commande.

## Fichiers réalisés

- `Makefile` : compilation g++, options demandées, cible `clean`.
- `README.md` : compilation, exécution, organisation, choix et limites.
- `PLAN.md` : ce plan.
- `valider.sh` : rejoue le tableau de validation.
- `src/config.hpp` / `src/config.cpp` : paramètres et lecture du fichier.
- `src/simulation.hpp` / `src/simulation.cpp` : positions, vitesses, forces,
  cellules, liste de voisins, intégration.
- `src/main.cpp` : ligne de commande, boucle de simulation, sorties, chronométrage.

## Choix fixés

- Liste de voisins en CSR : pour chaque atome, seuls les voisins d'indice
  supérieur sont stockés, avec le décalage d'image périodique figé au moment de
  la construction. Chaque paire n'est ainsi parcourue qu'une fois.
- Cellules de taille >= rc+rs, recherche des cellules voisines dans un rayon de
  une cellule (dédupliquées quand le nombre de cellules par direction est 1 ou
  2).
- Les positions sont repliées dans la boîte uniquement lors des reconstructions.
- `rc+rs <= L/2` dans chaque direction est supposé pour l'image minimale ; les
  boîtes plus petites utilisent seulement l'image la plus proche.

## Validations exécutées

| Options | Pas | Résultat |
|---|---:|---|
| `-s 10 -n 1` | 0 et 1 | valeurs attendues obtenues |
| `-s 10 -n 100` | 100 | valeur attendue obtenue |
| `-s 20 -n 200` | 100 et 200 | valeurs attendues obtenues |
| `-s 100` | 0 et 20 | valeurs attendues obtenues |

Le script `valider.sh` vérifie les tolérances de l'énoncé et se termine par
`All validation cases passed`.
