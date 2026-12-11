# Optimisation 3 - Réduction des accès aux paramètres

Les paramètres `cutforcesq`, `sigma6` et `epsilon` sont vérifiés avant les boucles.

Si les paramètres sont identiques pour tous les types d'atomes, leurs valeurs sont chargées avant les boucles. Le calcul de `type_ij` et les accès aux tableaux deviennent inutiles dans la boucle interne.

Si les paramètres sont différents, le calcul original est conservé.

## Tests

Configuration : 1 MPI, 1 OpenMP, 32 000 atomes, 400 pas, `-O3 -g`.

| Version          | Temps total (s) | Temps force (s) |
| ---------------- | --------------- | --------------- |
| Baseline 1       | 3.691523        | 2.967356        |
| Baseline 2       | 3.380564        | 2.717169        |
| Baseline 3       | 3.384240        | 2.714124        |
| Optim 3 - test 1 | 3.354801        | 2.687349        |
| Optim 3 - test 2 | 3.321801        | 2.656458        |
| Optim 3 - test 3 | 3.319435        | 2.653982        |
| Moyenne baseline | 3.485442        | 2.799550        |
| Moyenne Optim 3  | 3.332012        | 2.665930        |
| Variation        | -4.40 %         | -4.77 %         |

La diminution du temps force sur la médiane est de 2.23 %.

Les résultats physiques affichés restent identiques.

## MAQAO

|                         | Baseline | Optim 3 |
| ----------------------- | -------- | ------- |
| Loop ID                 | 65       | 70      |
| Coverage                | 74.45 %  | 73.56 % |
| Instructions (chemin 1) | 21       | 17      |
| Instructions (chemin 2) | 44       | 37      |
| Instructions (moyenne)  | 32.5     | 27      |
| Vectorisation           | 22 %     | 24 %    |
| Efficacité              | 61 %     | 62 %    |
| Front-end               | 4.06     | 3.38    |
| Cycles L1               | 4.31     | 4.06    |

Dans l'assembleur, les instructions liées au calcul de `type_ij` et au chargement des paramètres disparaissent de la boucle rapide. Les paramètres sont directement utilisés depuis les registres `D9`, `D12` et `D13`.

## Conclusion

- Nombre moyen d'instructions : -16.92 %
- Cycles estimés : -5.80 %
- Temps force moyen : -4.77 %
- Temps force médian : -2.23 %

Cette optimisation est une candidate à retenir.

Les mesures restent limitées à trois tests par version et à 628 échantillons LPROF pour Optim 3. Les cycles CQA sont estimés avec le modèle ARM NEOVERSE V2. Le cas des paramètres différents reste à tester.