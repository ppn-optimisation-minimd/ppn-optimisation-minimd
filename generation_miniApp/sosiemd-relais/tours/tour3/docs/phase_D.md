# Phase D — options de compilation libres

But : séparer ce qui vient du code de ce qui vient du compilateur. Le `Makefile`
du dépôt n'est pas modifié ; les options sont passées à `make` par
`docs/scripts/phase_d.py`. Toutes les mesures sont des médianes de 5 exécutions
alternées sur le CPU 6 ; les binaires sont construits depuis `HEAD` (version
livrée, `f646c8c`) et, pour l'origine, depuis l'étiquette `origine`.

## Variantes et résultats

Séries `phaseD_groupe` et `phaseD_long` (voir `docs/mesures/series.csv`).
Référence : options du groupe. Gain = 1 − médiane(variante)/médiane(référence),
« n. c. » = non concluant (écart < 2 × max(CV)).

| Variante | Compilateur / options | groupe `t_total` | long `t_total` | verdict (livrée) |
|---|---|---|---|---|
| groupe | `g++ -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer` | **3,628 s** | **11,103 s** | référence |
| inline | idem sans `-fno-inline-functions` | 3,628 s (n. c.) | 11,100 s (n. c.) | neutre |
| lto | inline + `-flto=auto` | 3,650 s (+0,6 %) | 11,149 s (+0,4 %) | plus lent |
| pgo | lto + PGO GCC (entraînement 500 000 atomes × 60 pas, CPU 4) | 3,641 s (+0,3 %) | 11,134 s (+0,3 %) | plus lent |
| clang | `clang++ -O3 -ffast-math -g -march=native -funroll-loops` | 3,693 s (+1,8 %) | 11,322 s (+2,0 %) | plus lent |
| clang_lto | clang + `-flto=thin` | 3,705 s (+2,1 %) | 11,305 s (+1,8 %) | plus lent |

**Conclusion.** Aucune option libre ne bat les options du groupe sur la version
livrée (inline est à 0,03 s au cas long, non concluant). Le code a déjà, à la
main, ce que l'inlining et clang apportaient à l'origine. C'est le même résultat
que le tour 2.

## Origine avec options libres

Pour la comparaison du RAPPORT §3, l'origine est aussi mesurée avec ses options
libres (mêmes séries) :

| Variante | groupe `t_total` | long `t_total` |
|---|---|---|
| origine groupe | 8,109 s | 36,008 s |
| origine inline | 7,973 s (+1,7 %) | 35,709 s (+0,8 %) |
| origine lto | 7,860 s (+3,1 %) | 35,529 s (+1,3 %) |
| origine pgo | 8,042 s (+0,8 %) | 34,927 s (+3,0 %) |
| origine clang | 7,749 s (+4,4 %) | 33,760 s (+6,2 %) |
| origine clang_lto | **7,678 s** (+5,3 %) | **33,472 s** (+7,0 %) |

Avec la meilleure option libre des deux côtés (clang+LTO pour l'origine, groupe
pour la livrée), le code gagne ×2,12 (groupe) et ×3,02 (long) ; avec les options
du groupe des deux côtés, ×2,23 (groupe) et ×3,25 (long). Les options du groupe
restent les meilleures sur la version livrée.
