# Phase D — options de compilation libres

But : séparer ce qui vient du code de ce qui vient du compilateur. Le `Makefile`
du dépôt n'est pas modifié ; les options sont passées à `make` par
`docs/scripts/phase_d.py` (repris du tour 1). Toutes les mesures sont des
médianes de 5 exécutions alternées sur le CPU 6 ; les binaires sont construits
depuis `HEAD` (version livrée) et, pour l'origine, depuis l'étiquette `origine`.

## Variantes et résultats

Séries `phaseD_finale_groupe` et `phaseD_finale_long` (voir
`docs/mesures/series.csv`). Référence : options du groupe.

| Variante | Compilateur / options | groupe `t_total` | long `t_total` | verdict |
|---|---|---|---|---|
| groupe | `g++ -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer` | **3,636 s** | **11,113 s** | référence |
| inline | idem sans `-fno-inline-functions` | 3,635 s (+0,0 %) | 11,107 s (+0,0 %) | neutre |
| lto | inline + `-flto=auto` | 3,653 s (+0,5 %) | 11,162 s (+0,4 %) | plus lent |
| pgo | lto + PGO GCC (entraînement 500 000 atomes × 60 pas) | 3,648 s (+0,3 %) | 11,149 s (+0,3 %) | plus lent |
| clang | `clang++ -O3 -ffast-math -g -march=native -funroll-loops` | 3,701 s (+1,8 %) | 11,344 s (+2,1 %) | plus lent |
| clang_lto | clang + `-flto=thin` | 3,699 s (+1,7 %) | 11,346 s (+2,1 %) | plus lent |

**Conclusion.** Aucune option libre ne bat les options du groupe sur la version
livrée. Le code a déjà, à la main, ce que l'inlining et clang apportaient à
l'origine. C'est le même résultat que le tour 1, vérifié sur le code modifié.

## Origine avec options libres

Pour la comparaison du RAPPORT §3, l'origine est aussi mesurée avec sa meilleure
option libre, clang 22 + LTO (séries `finale2_libre_groupe` et
`finale2_libre_long`) :

| Version | options | groupe `t_total` | long `t_total` |
|---|---|---|---|
| origine | groupe | 8,094 s | 36,010 s |
| origine | clang + LTO | 7,659 s (−5,4 %) | 33,491 s (−7,0 %) |

Avec les meilleures options libres des deux côtés, le gain du code vaut ×2,11
sur le cas du groupe (7,659 → 3,635 s) et ×3,00 sur le cas long (33,491 →
11,143 s).

## Remarque sur `-fno-inline-functions`

Cette option du groupe empêche la mise en ligne des fonctions non déclarées
`inline` (par exemple `interiorPairs`, une fonction de modèle appelée une fois
par pas) ; elle ne change pas la performance mesurée ici (variante « inline »
neutre). Elle reste utile à MAQAO pour attribuer le temps aux bonnes fonctions.
