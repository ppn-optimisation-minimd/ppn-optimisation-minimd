# Optimisation 1 - Calcul invariant

Le calcul `type_i * ntypes` dans `force_lj.cpp` ne dépend pas de k. L'objectif est de sortir ce calcul de la boucle interne pour éviter une multiplication à chaque itération.

Avant :

```cpp
const int type_ij = type_i*ntypes+type_j;
```

Après, avant la boucle k :

```cpp
const int type_i_off = type_i * ntypes;
```

Dans la boucle :

```cpp
const int type_ij = type_i_off + type_j;
```

## Tests

Même configuration que la baseline :

- 1 processus MPI, 1 thread OpenMP
- 32000 atomes
- 400 pas de simulation
- Compilation : `-O3 -g`
- `AVX=no SIMD=no DEBUG=yes`

| Version          | Total (s) | Force (s) |
| ---------------- | --------: | --------: |
| Baseline 1       |  3.706311 |  2.845054 |
| Baseline 2       |  3.380333 |  2.719344 |
| Moyenne baseline |  3.543322 |  2.782199 |
| Optim 1 - test 1 |  3.375252 |  2.709907 |
| Optim 1 - test 2 |  3.793548 |  2.990490 |
| Moyenne optim 1  |  3.584400 |  2.850199 |

Les valeurs affichées de température, d'énergie potentielle et de pression sont identiques pour tous les pas affichés.

Le temps total moyen augmente de 1.16 % et le temps de calcul des forces de 2.44 %. Les temps varient cependant entre les tests.

## MAQAO

La boucle 65 reste la boucle la plus coûteuse.

|                            | Baseline | Optim 1 |
| -------------------------- | -------: | ------: |
| Coverage (%)               |    74.45 |   73.78 |
| Nombre de chemins          |        2 |       2 |
| Instructions (moyenne)     |     32.5 |    32.5 |
| Vectorisation (%)          |       22 |      22 |
| Efficacité vectorielle (%) |       61 |      61 |
| Cycles estimés             |     4.31 |    4.31 |

La comparaison de l'assembleur montre la différence suivante :

Avant :

```asm
ADD W0, W0, W6
```

Après :

```asm
ADD W0, W6, W0
```

Seul l'ordre des opérandes change pour cette instruction. Les adresses de saut changent également, mais le nombre d'instructions et les cycles estimés restent identiques.

## Conclusion

GCC semble déjà sortir le calcul `type_i * ntypes` de la boucle interne avec `-O3`.

Aucun gain de performance clair n'est observé. Cette modification n'est donc pas retenue pour la suite.

Les mesures restent limitées à deux tests par version. Le nombre d'échantillons LPROF est faible (779 pour la baseline et 618 pour Optim 1). Les cycles CQA sont estimés avec le modèle ARM NEOVERSE V2. Des problèmes liés à l'architecture aarch64 et au fichier `cluster_elapsed_time.txt` sont également présents.
