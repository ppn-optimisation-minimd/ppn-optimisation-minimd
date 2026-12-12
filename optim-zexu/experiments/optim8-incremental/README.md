# Optimisation 8 - Calcul des indices

Baseline : Optim 7 (`a446512`)

## Modification

- Remplacement de `int` par `std::ptrdiff_t` pour `jp0`, `jp1` et `jp`
- Conversion avant la multiplication par `PAD`
- Réduction des instructions entières signalées par CQA

## Configuration

- ARM64, MAQAO 2026.1.0, ARM_NEOVERSE_V2
- 1 processus MPI, 1 thread OpenMP
- 32000 atomes, 400 pas
- AVX=no, SIMD=no, DEBUG=yes, PAD4=yes
- LPROF : no-perf

## LPROF - Loop 56

| Métrique     | Optim 7 | Optim 8 |
| ------------ | ------- | ------- |
| Walltime     | 2.48 s  | 2.47 s  |
| Coverage     | 76.29%  | 78.96%  |
| Temps boucle | 1.90 s  | 1.95 s  |

## CQA - Loop 56

| Métrique      | Optim 7 | Optim 8 |
| ------------- | ------- | ------- |
| Instructions  | 46.50   | 44.50   |
| Vectorisation | 24%     | 25%     |
| Efficacité    | 59%     | 61%     |
| Front-end     | 5.81    | 5.56    |
| Cycles L1     | 6.97    | 6.91    |

| Chemin | Instr. O7 | Instr. O8 | Cycles O7 | Cycles O8 |
| ------ | --------- | --------- | --------- | --------- |
| Path 1 | 62        | 60        | 10.25     | 10.25     |
| Path 2 | 46        | 44        | 6.75      | 6.75      |
| Path 3 | 47        | 45        | 7.00      | 7.00      |
| Path 4 | 31        | 29        | 3.88      | 3.63      |

## Observations

- Remplacement de `LDR W` par `LDRSW`
- Disparition de deux instructions `SBFM` par chemin
- Réduction du nombre moyen d'instructions de 4.30%
- Réduction des cycles L1 estimés de 0.86%
- Résultats physiques affichés identiques
- Précision limitée de LPROF (503 échantillons)

## Conclusion

Calcul des adresses simplifié.
Légère amélioration des métriques statiques.
Aucun gain dynamique clair selon LPROF.
