# Optimisation 5 - Simplification du calcul de la force LJ

## Modifications

- Précalcul des constantes `c12`, `c6`, `e12` et `e6` en dehors des boucles
- Réorganisation du calcul de `sr6` et de la force
- Réduction du nombre de multiplications

## Résultats

Tests sur la version du groupe (`ec4ce7c`), avec 32 000 atomes, 400 itérations, 1 processus MPI et 1 thread OpenMP.

| Indicateur    | Baseline   | Optim 5    |
|---------------|-----------:|-----------:|
| Temps total   | 2.973622 s | 2.938693 s |
| Temps force   | 2.613835 s | 2.580714 s |
| Instructions  |      49.50 |      48.00 |
| Cycles L1     |       7.50 |       7.13 |
| Coverage      |     81.91% |     79.45% |
| Vectorisation |        23% |        25% |
| Efficacité    |        59% |        60% |

## Observations

- Résultats physiques affichés identiques
- Passage de 7 à 5 instructions pour le calcul de la force après la division
- Apparition de l'instruction `FNMSUB`
- Boucle toujours non vectorisée selon GCC

## Conclusion

Le temps force diminue de 1.27%.

L'optimisation est proposée au groupe, sous réserve de validation sur x86.

Tests réalisés sur ARM64 avec une revue assistée par LLM.