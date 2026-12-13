# Journal — tour 2 (reprise après le tour 1)

Conventions : durées médianes de 5 exécutions alternées sur le CPU 6
(`outils/mesurer.sh`, brut dans `docs/mesures/series.csv`, nom de série entre
crochets), options du groupe. Gain = 1 − médiane(candidat)/médiane(référence) ;
« concluant » = gain > 2 × max(CV). Les binaires de référence `origine` et `recu`
sont construits dans `travail/origine` et `travail/recu` (options du groupe) et
figés dans `travail/bin/`.

## Phase R — reprise

- `nonreg.py` (repris du tour 1, copié dans `docs/scripts/`) sur la version
  reçue : 34 cas, stricte, écart max 0 (`travail/nonreg_recu.txt`). Le chemin
  portable (`-march=x86-64`) donne 0 instruction `ymm`.
- Reçue contre origine, même série [recu_vs_origine], 5 exécutions :
  - groupe : 8,120 → 3,749 s (−53,8 %, ×2,17) ;
  - long : 36,097 → 11,304 s (−68,7 %, ×3,19).
  Concordance avec `VERIF.md` (8,047 → 3,753 ; 36,188 → 11,217) au bruit près.
  **Écart noté** : `VERIF.md` §4 donne c03 (`c29534e`, « Vec3 sur 4
  composantes ») à −0,3 % (non concluant) et −0,0 % retiré, alors que la fiche
  de relais annonce −1,1 %. Le gain de c03 n'est donc pas confirmé.
- Le cas long de la reçue a une exécution lente sur 5 (11,88 s) : CV 2,3 %,
  médiane cohérente.

## Phase K — critique

`docs/CRITIQUE.md`. En résumé : 12 commits sur 13 sont justes et leur gain est
confirmé par la vérification indépendante ; c03 n'est pas confirmé ; la piste
tolérante n'a pas été instruite ; le goulot résiduel de la boucle de forces
(mesuré ≈ 19-20 cycles par groupe contre 12,83 selon CQA) a été déclaré
introuvable un peu vite.

## Phase B — analyse MAQAO de la version reçue

`docs/analyse.md`. ONE-View cas long sur `travail/bin/recu`
(`travail/maqao/ov_recu`, extraits `docs/maqao/recu/`). Boucle 21 (forces) :
66,5 % du temps, 12,83 cycles CQA pour un groupe de 4 paires, 1 chemin,
vectorisation 96 %, goulet annoncé FMA/multiply ; P0/P1/P5 à ~12,8. `perf` :
backend 53 %, dont core-bound 34 % et memory-bound 19 % ; 1,55 G défauts L1
(3,1 % des chargements), 82 M défauts LLC. `llvm-mca` (modèle arrowlake) sur la
boucle réelle : 68 uops, 19,2 cycles/itération, pression P5 13,9 et P1 13,8.
Conclusion : la boucle est limitée par les ports (FMA et mélanges de registres),
pas par le diviseur ni principalement par la mémoire.

---

## Itération 1 — boucle de forces imbriquée, f[i] dans un registre · **retenue** · [stricte]

**1. Indice.** CQA boucle 21 (`docs/maqao/recu/cqa_boucle_21.txt`) : 68 uops par
groupe de 4 paires, dont un chargement et un magasin de `f[i]` par groupe ;
« 12,83 cycles ». `llvm-mca` sur l'assembleur extrait (`travail/loop21.s`,
`-mcpu=arrowlake`) : 19,2 cycles/itération, pression des ports P5 13,85, P1
13,84. `perf stat --topdown` sur la reçue : core-bound 34 %, memory-bound 19 %.
Lecture du code (`force.cpp:139-166`) : `f[i]` est lu et écrit dans `f` à chaque
groupe alors qu'il ne change qu'au changement d'atome.

**2. Hypothèse.** Garder `f[i]` dans un registre pendant toute la liste d'un
atome supprime un chargement, un magasin et une addition de vecteur par groupe
(3 uops sur 68) et la dépendance mémoire `f[i]` d'un groupe au suivant. Le coût
est un saut de fin de boucle interne par atome, que l'ancien parcours en une
seule boucle avait supprimé. Attendu : −2 à −5 %.

**3. Modification.** `src/force.cpp`, `interiorPairs` AVX2 : boucle externe sur
les atomes, `__m256d fi = load(f[i])` une fois, boucle interne sur les groupes
de 4 voisins, `fi += g01 + g23`, puis `store(f[i], fi)`. `xi` est chargé une
fois par atome (hors boucle interne). Même calcul, même ordre des sommes par
atome ; catégorie stricte.

**4. Vérification.** `nonreg.py` : 34 cas, stricte, écart 0
(`travail/nonreg_it01b.txt`).

**5. Mesure** [it01_groupe] et [it01_long], 5 exécutions alternées :

| Cas | Version | t_total | t_force | t_neigh | t_other | init |
|---|---|---|---|---|---|---|
| groupe | reçue | 3,762 s (CV 0,14 %) | 2,921 | 0,541 | 0,300 | 1,028 |
| groupe | it01 | 3,617 s (CV 0,23 %) | 2,782 | 0,540 | 0,300 | 1,018 |
| | gain | **−3,9 %** | −4,7 % | n. c. | n. c. | n. c. |
| long | reçue | 11,262 s (CV 0,17 %) | 8,790 | 1,605 | 0,869 | 1,028 |
| long | it01 | 11,086 s (CV 0,12 %) | 8,601 | 1,611 | 0,872 | 1,018 |
| | gain | **−1,6 %** | −2,1 % | n. c. | n. c. | n. c. |

**6. Contrôle MAQAO.** Non refait pour cette itération (le gain est modeste) ;
la modification ne change pas la structure vectorielle. Le contrôle sera fait
sur la version finale (`docs/maqao/finale/`).

**7. Décision.** Retenue, commit `f7a0ca1`.

---

## Itération 2 — déroulage de la boucle interne par 2 · **abandonnée** · [stricte]

**1. Indice.** `llvm-mca` disait la boucle limitée par les dépendances
(19,2 cycles pour une limite de ressources de 12,8) ; l'itération 1 avait déjà
retiré la dépendance `f[i]` par groupe.

**2. Hypothèse.** Traiter deux groupes par tour de boucle interne (avec `f[i]`
en registre) pour recouvrir les chaînes de calcul et se rapprocher de la limite
de ports. Attendu : −5 à −10 % sur la boucle.

**3. Modification.** Boucle interne déroulée par 2 (groupes `n` et `n+4`), reste
d'un groupe traité à part (`travail/v6`).

**4. Vérification.** Non-régression stricte réussie (32 cas rapides), mais la
mesure ne justifie pas la version complète.

**5. Mesure** [it_nested_unroll2], long, contre it01 : `t_total` 11,077 →
11,282 s (**+1,8 %**), `t_force` 8,594 → 8,791 s (**+2,3 %**), concluant. Le
déroulage dégrade : la boucle n'est pas limitée par les dépendances comme le
laissait croire `llvm-mca` (qui ne modélise ni la mémoire ni le décodeur réels).

**6. Contrôle MAQAO.** Sans objet (abandon).

**7. Décision.** Abandonnée. Note : le déroulage par 2 de l'itération 1 **sans**
le registre `f[i]` avait déjà été essayé (v2) et donnait −0,5 % (non concluant),
parce que les deux groupes se sérialisaient sur `f[i]` en mémoire.

---

## Itération 3 — variante tolérante : peau de la liste à 80 % · **retenue** · [tolérante]

**1. Indice.** Calcul de la composition de la liste : 158 017 072 entrées pour
4 M atomes, dont ~29 % au-delà du rayon de coupure au moment de la construction
(la peau de 0,3 contre un rayon de 2,5). CQA ne voit pas la liste (il ne mesure
que les boucles) ; l'indice vient du code (`NeighborList`, `p.cutoff + p.skin`)
et du profil de la version reçue. Piste laissée ouverte par le tour 1
(`RELAIS.md` §6, « liste de voisins élaguée », catégorie tolérante).

**2. Hypothèse.** Construire la liste avec une peau réduite retire des paires
que la boucle de forces parcourt puis annule par le masque de coupure. Avec
80 % de la peau, (2,74/2,80)³ ≈ 0,94, soit ~6 % de paires en moins. Les paires
qui entrent dans la coupure entre deux constructions sont manquées : erreur
bornée (pas cumulative, la liste est refaite tous les 20 pas). Attendu : −2 à
−6 % sur `t_force`.

**3. Modification.** `src/main.cpp`, sous `#ifdef SOSIE_ELAGUE` :
`NeighborList list(p.cutoff + 0.8 * p.skin)` au lieu de `p.cutoff + p.skin`.
Chemin par défaut inchangé. Test d'un facteur 0,75 (plus rapide mais marge
d'erreur 8,3e-3, trop proche de 1e-2) et 0,70 (échec de non-régression) : choix
de 0,80 (écart max 5,0e-3).

**4. Vérification.** `nonreg.py --extra=-DSOSIE_ELAGUE` : 34 cas, tolérante,
écart max 5,0e-3 (`travail/nonreg_elague.txt`). Contrôle physique
`-s 20 -n 2000` (32 000 atomes, moyennes des pas 1000-2000 par blocs de 100),
contre `origine` : T 0,6985 → 0,6978, U −5,6680 → −5,6682, P 0,7420 → 0,7435
(chacun ≤ 0,4 écart-type combiné) ; énergie totale à 2,6e-4 près en relatif,
dérives comparables (`travail/phys/`).

**5. Mesure** [it_elague80_groupe] et [it_elague80_long], contre it01 :

| Cas | Version | t_total | t_force | t_neigh |
|---|---|---|---|---|
| groupe | stricte | 3,624 s | 2,788 | 0,537 |
| groupe | élaguée | 3,601 s | 2,778 | 0,525 |
| | gain | +0,6 % (n. c.) | +0,3 % (n. c.) | +2,3 % |
| long | stricte | 11,096 s | 8,614 | 1,613 |
| long | élaguée | 10,815 s | 8,358 | 1,586 |
| | gain | **−2,5 %** | −3,0 % | −1,7 % |

Le gain est net sur le cas long (liquide) et sous le bruit sur le cas du groupe.

**6. Contrôle MAQAO.** Sans objet (la liste n'est pas dans les boucles CQA).

**7. Décision.** Retenue, commit `0a4345c` (option `-DSOSIE_ELAGUE`, désactivée
par défaut).

---

## Itération 4 — fusion du repliement et du tri des atomes · **abandonnée** · [stricte]

**1. Indice.** `NeighborList::build` fait un parcours de repliement
(`wrapPositions`) puis `sortAtoms` en refait deux sur les positions : une passe
mémoire de trop.

**2. Hypothèse.** Replier les positions dans la première passe du tri (qui
calcule déjà la cellule) économise un parcours de 128 Mo par construction ;
attendu ~1 % sur `t_neigh` par construction.

**3. Modification.** `src/neighbor.cpp` : repliement fusionné dans la première
boucle de `sortAtoms`, `wrapPositions` supprimé.

**4. Vérification.** Non-régression stricte réussie (32 cas).

**5. Mesure** [it_wrap], long, contre it01 : `t_neigh` 1,615 → 1,606 s
(+0,5 %, non concluant), `t_total` +0,2 % (non concluant). La passe économisée
était déjà servie par le cache (écriture aussitôt relue).

**6. Contrôle MAQAO.** Sans objet.

**7. Décision.** Abandonnée (modification annulée) : gain sous le bruit.

## Phase D — options de compilation libres

`docs/phase_D.md`. Variantes construites par `docs/scripts/phase_d.py` depuis
`HEAD` (aucune modification du Makefile). Mesures [phaseD_finale_groupe] et
[phaseD_finale_long], 5 exécutions :

| Variante | groupe t_total | long t_total | verdict |
|---|---|---|---|
| options du groupe | 3,636 s | 11,113 s | référence |
| mise en ligne libre (`-Ofast -g -march=native -funroll-loops`) | 3,635 s (+0,0 %) | 11,107 s (+0,0 %) | neutre |
| + LTO | 3,653 s (+0,5 %) | 11,162 s (+0,4 %) | plus lent |
| + PGO | 3,648 s (+0,3 %) | 11,149 s (+0,3 %) | plus lent |
| clang 22 | 3,701 s (+1,8 %) | 11,344 s (+2,1 %) | plus lent |
| clang + LTO | 3,699 s (+1,7 %) | 11,346 s (+2,1 %) | plus lent |

Aucune option libre ne bat les options du groupe sur la version livrée : le code
a déjà ce que l'inlining et clang apportaient à l'origine. Pour l'origine, la
meilleure option libre reste clang + LTO (mesurée à part, voir RAPPORT §3).
