# PLAN — sosieMD

## Objectif

Implémenter une mini-application de dynamique moléculaire Lennard-Jones en C++17,
mono-thread, avec listes de voisins et cellules, sorties compatibles avec le
format demandé, et vérifier les valeurs de contrôle au pas 0.

## Fichiers à créer

- `simulation.hpp` : structures `Params` et `System`, déclarations.
- `simulation.cpp` : initialisation du cristal FCC, vitesses déterministes,
  cellules + listes de voisins CSR, forces/viriel/énergie, intégration
  velocity-Verlet, thermo et bilan de performance.
- `main.cpp` : analyse de la ligne de commande, lecture du fichier d'entrée,
  surcharges, validation, appel de la simulation.
- `Makefile` : cible par défaut `sosieMD`, options demandées, `clean`.
- `force_check.cpp` : contrôle indépendant des forces contre un calcul direct.
- `validate.sh` : contrôles automatiques, code de retour non nul en cas d'échec.
- `README.md` : compilation, exécution, modèle physique, choix, limites.
- `PLAN.md` : ce document, mis à jour au fil de l'avancement.

## Étapes

1. [x] Lire l'énoncé, l'exemple `in.param_analyse`, fixer les formules.
2. [x] Créer `simulation.hpp` et `simulation.cpp`.
3. [x] Créer `main.cpp` (CLI + fichier d'entrée).
4. [x] Créer `Makefile`, compiler sans avertissement.
5. [x] Vérifier le pas 0 avec `-s 100` contre les valeurs de contrôle.
6. [x] Vérifier la conservation de l'énergie et la stabilité sur un petit cas.
7. [x] Vérifier les surcharges CLI et les erreurs.
8. [x] Écrire `validate.sh` et l'exécuter.
9. [x] Lancer le cas `-s 100`, mesurer temps et mémoire.
10. [x] Rédiger `README.md` et le compte rendu.

## Choix notables

- Convention LJ réduite : epsilon = sigma = masse = k_B = 1 dans le calcul interne
  (les valeurs epsilon/sigma lues servent à construire le potentiel).
- Cristal FCC : paramètre de maille `a = (4/rho)^(1/3)`, 4 atomes par maille,
  boîte `Lx = nx*a`, etc.
- Potentiel LJ non décalé, coupure simple à `rcut` (pas de correction de queue),
  pour reproduire la valeur de contrôle.
- Listes de voisins demi-listes (`j > i`) en CSR, reconstruites aux pas multiples
  de K, avec cellules de taille >= `rcut + skin` ; repli en O(N^2) si la boîte
  est trop petite pour au moins 3 cellules par direction.
- Intégration velocity-Verlet, une seule évaluation des forces par pas.
- Vitesses initiales gaussiennes déterministes (graine fixe), centre de masse
  retiré, puis remise à l'échelle pour que T soit exactement la valeur demandée.
