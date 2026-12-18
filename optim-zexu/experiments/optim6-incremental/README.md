# Optimisation 6 - Accumulateurs indépendants (incrémentale)

## Modifications

- Conservation de l'optimisation 5
- Deux groupes d'accumulateurs indépendants
- Déroulage de la boucle par 2

## Résultats

| Indicateur    | Optim 5    | Optim 5 + 6 |
|---------------|-----------:|------------:|
| Temps total   | 2.975437 s |  2.926533 s |
| Temps force   | 2.611145 s |  2.560000 s |
| Instructions  |      48.00 |       46.50 |
| Cycles L1     |       7.13 |        6.97 |
| Coverage      |     79.45% |      79.53% |
| Vectorisation |        25% |         24% |
| Efficacité    |        60% |         59% |

## Observations

- Conservation des instructions `FNMSUB`
- Registres d'accumulation indépendants
- Boucle toujours non vectorisée
- Résultats physiques affichés identiques

## Conclusion

Temps force : -1.96%.

Optimisation proposée.