# Optimisation 4 - Remplacement du branchement par un masque

## Modifications

- Remplacement du `if` de coupure par un masque de valeur 0 ou 1
- Utilisation de `rsq_safe` pour le calcul de `sr2`
- Objectif : réduire les branchements et faciliter la vectorisation

## Résultats

Tests sur la version du groupe, incluant des optimisations assistées par LLM, avec 32 000 atomes, 400 itérations, 1 processus MPI et 1 thread OpenMP.

| Indicateur    |  Baseline  |   Optim 4  |
|---------------|-----------:|-----------:|
| Temps total   | 2.972308 s | 3.025919 s |
| Temps force   | 2.617517 s | 2.669568 s |
| Coverage      |  79.10%    | 81.68%     |
| Vectorisation | 23%        | 21%        |
| Efficacité    | 59%        | 59%        |

## Observations

- Résultats physiques affichés identiques
- Présence de branchements `B.LS` et `B.GT` dans le code assembleur
- GCC indique toujours `control flow in loop`
- Analyse des chemins d'exécution incomplète dans CQA

## Conclusion

Le temps force augmente de 1.99% et la vectorisation ne s'améliore pas.

L'optimisation n'est pas retenue.