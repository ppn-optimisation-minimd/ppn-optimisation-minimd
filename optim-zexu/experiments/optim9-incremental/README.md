# Optimisation 9 - Regroupement des divisions

## Baseline

Optimisation 8

## Modification

- Calcul des distances des deux voisins avant les conditions
- Regroupement des divisions pour faciliter la vectorisation

## Configuration

- 1 MPI, 1 OMP
- 32000 atomes, 400 iterations
- PAD4=yes
- MAQAO : ARM_NEOVERSE_V2, Loop 56

## Resultats LPROF

| Metrique         | Optim 8 | Optim 9 |
|------------------|---------|---------|
| Coverage (%)     | 78.96   | 78.32   |
| Temps boucle (s) | 1.95    | 2.19    |
| Walltime (s)     | 2.47    | 2.80    |

## Resultats CQA

| Metrique          | Optim 8 | Optim 9 |
|-------------------|---------|---------|
| Chemins           | 4       | 6       |
| Instructions      | 44.50   | 60.33   |
| Vectorisation (%) | 25      | 18      |
| Efficacite (%)    | 61      | 58      |
| Front-end         | 5.56    | 7.54    |
| Dispatch          | 6.88    | 8.46    |
| Cycles L1         | 6.91    | 8.58    |

## Observations

- Instructions FDIV toujours scalaires
- Augmentation du nombre de chemins et d'instructions
- Resultats physiques identiques a la precision affichee
- LPROF : 576 echantillons, precision limitee
- CQA : avertissements AArch64

## Conclusion

Pas de vectorisation des divisions.
Augmentation de la complexite de la boucle.
Degradation des performances selon CQA et LPROF.
