# Optimisation 2 - Réorganisation des opérations flottantes

Dans `force_lj.cpp`, plusieurs multiplications se suivent pour calculer `sr6` et `force`. L'objectif est de réduire les dépendances entre les multiplications pour permettre au processeur d'exécuter certaines opérations en parallèle.

Avant :

```cpp
const MMD_float sr2 = 1.0 / rsq;
const MMD_float sr6 = sr2 * sr2 * sr2 * sigma6[type_ij];
const MMD_float force = 48.0 * sr6 * (sr6 - 0.5) * sr2 * epsilon[type_ij];
```

Après :

```cpp
const MMD_float eps48 = 48.0 * epsilon[type_ij];
const MMD_float sr2 = 1.0 / rsq;
const MMD_float sr2_2 = sr2 * sr2;
const MMD_float sr2_sig = sr2 * sigma6[type_ij];
const MMD_float eps_sr2 = eps48 * sr2;
const MMD_float sr6 = sr2_2 * sr2_sig;
const MMD_float force = (sr6 * eps_sr2) * (sr6 - 0.5);
```

Le nombre de multiplications reste identique, mais certaines opérations ne dépendent plus directement les unes des autres.

## Tests

Même configuration que la baseline :

- 1 processus MPI
- 1 thread OpenMP
- 32 000 atomes
- 400 pas de simulation
- Compilation avec `-O3 -g`
- `AVX=no SIMD=no DEBUG=yes`

| Version          | Temps total (s) | Temps force (s) |
| ---------------- | --------------: | --------------: |
| Baseline 1       |        3.436281 |        2.762973 |
| Baseline 2       |        3.389772 |        2.720611 |
| Moyenne baseline |        3.413027 |        2.741792 |
| Optim 2 - test 1 |        3.390796 |        2.727677 |
| Optim 2 - test 2 |        3.396451 |        2.736215 |
| Moyenne Optim 2  |        3.393624 |        2.731946 |

Le temps total moyen diminue de 0.57 % et le temps de calcul des forces de 0.36 %.

Les valeurs affichées de température, d'énergie potentielle et de pression sont identiques pour tous les pas affichés. L'ordre des opérations flottantes étant modifié, des différences d'arrondi restent possibles.

## MAQAO

La boucle 65 reste la boucle la plus coûteuse.

| Indicateur                  | Baseline | Optim 2 |
| --------------------------- | -------: | ------: |
| Coverage LPROF              |  74.45 % | 76.72 % |
| Nombre de chemins           |        2 |       2 |
| Instructions chemin 1       |       21 |      21 |
| Instructions chemin 2       |       44 |      44 |
| Nombre moyen d'instructions |     32.5 |    32.5 |
| Taux de vectorisation       |     22 % |    22 % |
| Efficacité de vectorisation |     61 % |    61 % |
| Front-end (cycles)          |     4.06 |    4.06 |
| Dispatch (cycles)           |     3.88 |    3.88 |
| Overall L1 (cycles)         |     4.31 |    4.31 |

Les principaux résultats CQA restent identiques.

Dans l'assembleur de la baseline, le calcul de `sr6` contient trois multiplications successives :

```asm
FMUL D4, D0, D0
FMUL D4, D4, D0
FMUL D4, D4, D3
```

Après modification :

```asm
FMUL D4, D0, D4
FMUL D8, D0, D0
...
FMUL D2, D4, D8
```

Les deux premières multiplications sont indépendantes. La chaîne de dépendances pour le calcul de `sr6` passe donc de trois à deux niveaux.

Cependant, le nombre d'instructions reste identique et le coût estimé du deuxième chemin reste de 6 cycles.

## Conclusion

La modification de l'ordre des multiplications est bien visible dans l'assembleur. Cependant, aucun gain de performance clair n'est observé.

La diminution du temps de calcul des forces est faible par rapport aux variations entre les tests. Cette modification n'est donc pas retenue pour la suite.

Les mesures restent limitées à deux tests par version. LPROF ne dispose que de 601 échantillons pour Optim 2. Le fichier `cluster_elapsed_time.txt` est également manquant. Les cycles CQA sont estimés avec le modèle ARM NEOVERSE V2, qui ne correspond pas exactement au processeur utilisé.