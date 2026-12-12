# Optimisation 6 - Accumulateurs indépendants

## Modifications

- Deux groupes d'accumulateurs indépendants
- Déroulage de la boucle par 2

## Résultats

| Indicateur    | Baseline   | Optim 6    |
|---------------|-----------:|-----------:|
| Temps total   | 3.093308 s | 3.068837 s |
| Temps force   | 2.688925 s | 2.702869 s |
| Instructions  |      49.50 |      49.00 |
| Cycles L1     |       7.50 |       7.59 |
| Coverage      |     81.91% |     78.25% |
| Vectorisation |        23% |        23% |
| Efficacité    |        59% |        59% |

## Observations

- Registres d'accumulation indépendants
- Boucle toujours non vectorisée
- Résultats physiques affichés identiques

## Conclusion

Temps force : +0.52%.

Aucun gain stable. Optimisation non retenue.
