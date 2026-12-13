# Rapport — reprise de l'optimisation de sosieMD (tour 3)

## 1. Résultat en trois phrases

Avec les options du groupe (CPU 6), sosieMD passe de 8,097 s à 3,626 s
(`t_total`, cas du groupe) et de 36,154 s à 11,113 s (cas long) entre l'origine
et la version livrée, soit ×2,23 et ×3,25 ; le tour 2 avait déjà livré la
presque totalité de ce gain (3,635 s et 11,093 s), et ce tour n'a ajouté aucune
optimisation stricte rentable. La seule modification du tour est une correction
: le retrait de la variante tolérante `-DSOSIE_ELAGUE`, qui échouait la
non-régression tolérante sur 4 cas (écart max 3,2e-01) et dont le gain annoncé
(−2,5 % long) n'était pas confirmé par la mesure. Le travail d'analyse du tour
situe le goulot restant : la boucle de forces (65 % du temps) tourne à 19,1
cycles par groupe de 4 paires contre 12,67 selon CQA, l'écart étant mémoire
(1,22 défauts L1 par groupe, fenêtre de travail ~400 Ko contre 48 Ko de L1) ;
trois tentatives de masquage (prefetch, hoist, et le diviseur écarté par
micro-mesure) ont échoué, et le levier restant est structurel
(formulation par paires de cellules).

## 2. Conditions de mesure

- Machine : 8 cœurs performants, AVX2 et FMA, sans AVX-512 ; CPU 6 (cœur
  performance) réservé aux mesures (`taskset -c 6` via `outils/mesurer.sh`).
  Fréquence non fixée (turbo).
- Compilateur : GCC 16.2.1. Options du groupe (Makefile inchangé) :
  `-Ofast -g -march=native -funroll-loops -fno-inline-functions
  -fno-omit-frame-pointer`.
- Outils : `outils/mesurer.sh` (une chauffe puis exécutions alternées, 5 par
  version et par cas) ; médiane, moyenne, écart-type, coefficient de variation
  (CV) ; un gain n'est « concluant » que s'il dépasse deux fois le CV.
  `t_total`, `t_force`, `t_neigh`, `t_other` viennent de `PERF_SUMMARY` ;
  l'initialisation est le temps d'horloge moins `t_total` ; la mémoire est le
  RSS maximal.
- Cas : groupe = `-i outils/entrees/in.param_analyse -s 100` (4 M d'atomes,
  20 pas) ; long = le même avec `-n 60`.
- Bruit observé : CV 0,16-0,46 % sur les séries finales (le matin du tour,
  0,8-1,2 %). Aucune mesure pendant une compilation ou un profilage. Séries
  finales : `finale_tour3` (cas groupe et cas long, colonne `cas` de
  `docs/mesures/series.csv`).
- MAQAO 2026.1.0, ONE-View `-R1` sur le cas long (uarch RAPTOR_LAKE, CPU 6).

## 3. Versions et temps

Médianes ± écart-type, 5 exécutions par version et par cas.

**Options du groupe**

| Version | Cas | t_total (s) | t_force (s) | t_neigh (s) | t_other (s) | init (s) | mémoire (Mo) |
|---|---|---|---|---|---|---|---|
| origine | groupe | 8,097 ± 0,027 | 6,904 | 0,904 | 0,290 | 1,537 | 970,8 |
| reçue | groupe | 3,635 ± 0,017 | 2,788 | 0,550 | 0,298 | 1,028 | 1080,4 |
| livrée | groupe | 3,626 ± 0,010 | 2,788 | 0,538 | 0,299 | 1,020 | 1080,4 |
| origine | long | 36,154 ± 0,112 | 32,565 | 2,736 | 0,862 | 1,550 | 970,9 |
| reçue | long | 11,093 ± 0,033 | 8,609 | 1,613 | 0,870 | 1,016 | 1080,4 |
| livrée | long | 11,113 ± 0,018 | 8,623 | 1,613 | 0,876 | 1,020 | 1080,4 |

**Options libres** (meilleure option libre de chaque version ; détail dans
`docs/phase_D.md`)

| Version | Cas | t_total (s) | note |
|---|---|---|---|
| origine | groupe | 7,678 ± 0,017 | clang + `-flto=thin` (+5,3 % vs groupe) |
| origine | long | 33,472 ± 0,023 | clang + `-flto=thin` (+7,0 % vs groupe) |
| livrée | groupe | 3,628 ± 0,005 | options du groupe (aucune libre meilleure) |
| livrée | long | 11,100 ± 0,012 | inline, à 0,03 s du groupe (n. c.) |

Gains : livrée contre origine −55,2 % (×2,23, groupe) et −69,3 % (×3,25,
long) ; livrée contre reçue −0,2 % (groupe) et +0,2 % (long), non concluant,
conforme (la correction ne touche pas le chemin par défaut). Avec les
meilleures options libres des deux côtés, le code gagne ×2,12 (groupe) et
×3,02 (long). La mémoire augmente de 11,3 % par rapport à l'origine
(Vec3 de 32 octets, complément des listes) : héritage du tour 1, inchangé.

## 4. Résumé de la critique du travail reçu

Une ligne par commit reçu (détail dans `docs/CRITIQUE.md`) ; les 13 commits du
tour 1 sont déjà critiqués dans `precedent/docs/CRITIQUE.md` (tous gardés,
gain de c03 `c29534e` signalé nul) et revalidés par ma non-régression stricte
(40/40) et ma mesure globale.

| Commit reçu | Verdict | Preuve |
|---|---|---|
| tour 1 (13 commits, 9d3ac3c → 414d60d) | gardés | `precedent/docs/CRITIQUE.md` ; nonreg stricte 40/40 ; reçue vs origine ×2,23/×3,25 confirmé |
| c01 `f7a0ca1` boucle de forces imbriquée, `f[i]` en registre | gardée | `precedent/VERIF.md` §4 : −3,7 % seul, −4,0 % à son rang (annoncé −3,9 %) ; nonreg écart 0 |
| c02 `0a4345c` `-DSOSIE_ELAGUE` (peau à 80 %) | **retirée** (`f646c8c`) | nonreg tolérante : 4 échecs (2,4e-2, 3,2e-1, 4,0e-2, 8,1e-2) identiques à `VERIF.md` §7 ; gain non concluant (+0,1 % n. c.) ; aucune peau 0,8/0,9/0,95 ne passe |
| c03 `6c03383` relecture (commentaire, README) | gardée | sans effet (nonreg écart 0 ; `VERIF.md` §4 +0,1 % n. c.) |

Critique de la démarche : le gain de c01 est réel et honnêtement mesuré ; le
point dur est c02, livrée hors spec (sa propre non-régression la contredit, le
script du tour 2 ne couvrait pas les cas où elle casse, et la fiche annonçait
« 5,0e-3 sur 34 cas » au lieu de 3,2e-01 sur 4 cas manquants). Le diagnostic
« plus de levier sur la boucle de forces » était trop fort : le goulot est
documenté (19,1 vs 12,67 cycles, 1,22 défauts L1/groupe) et structurel.

## 5. Itérations de ce tour

| # | Piste | Indice | Gain attendu | Gain mesuré | Catégorie | Décision |
|---|---|---|---|---|---|---|
| 0 | sauter les groupes entièrement hors coupure | CQA boucle 22 (facteur masqué à 0 hors coupure) | −3 à −5 % | calibration : 1,40 % des groupes hors coupure (liquide) → ~0,5 % de la boucle | stricte | abandonnée (par calibration, sous le bruit) |
| 1 | retrait de `-DSOSIE_ELAGUE` | nonreg tolérante (4 échecs), `VERIF.md` §7 | correction | sans effet sur le chemin par défaut (bit-identique) | correction | retenue `f646c8c` |
| 2 | prefetch logiciel de `f[j]` en tête de groupe | 1,22 défauts L1/groupe, lecture `f[j]` sans temps d'avance | −1 à −3 % | `t_force` −2,1 %, `t_total` −1,5 % (régression concluant) | stricte | abandonnée |
| 3 | hoist des lectures `f[j]` en tête de groupe | ~30 cycles d'avance potentiels | −1 à −3 % | `t_force` −2,0 %, `t_total` −1,6 % (régression concluant) ; 3 constantes hoïstées en pile | stricte | abandonnée |
| — | diviseur Newton-Raphson | CQA « 1 instruction coûteuse FP » | −0,5 à −1 % | micro-mesure : `vdivpd` 0,71 cycle (pas le goulet) | stricte | abandonnée (avant implémentation) |
| — | options libres (inline, LTO, PGO, clang, clang+LTO) | phase D | 0 à −2 % | neutre à −2,1 % (défavorable) sur la livrée | — | aucune retenue |

Diagnostic (ne passe pas la physique) : retirer les opérations mémoire `f[j]`
accélère `t_force` de 17 % (0,434 → 0,362 s sur 3 pas) ; l'écriture dispersée
`f[j]` vaut ~3,2 cycles par groupe. Aucune tentative ne la masque sans coût
compensatoire.

## 6. La correction, expliquée

**Retrait de `-DSOSIE_ELAGUE` (correction, `f646c8c`).**
*Problème.* La variante tolérante du tour 2 construisait la liste de voisins
avec `cutoff + 0,8·skin` au lieu de `cutoff + skin` : les paires qui entrent
dans le rayon de coupure entre deux reconstructions (toutes les 20 pas) sont
manquées. Sur l'ensemble pertinent de cas (40, dont 6 absents du script du
tour 2 : cas longs 200-300 pas de `in.a10`/`in.param`, boîte non cubique
14×10×7), elle dépasse la tolérance de 1e-2 sur 4 cas, dont un à 3,2e-01.
*Changement.* Suppression du `#ifdef` dans `main.cpp` (la liste est toujours
construite avec `cutoff + skin`) ; rien d'autre. Le chemin par défaut
n'est pas modifié : sorties bit-identiques à 40 pas, non-régression stricte
40/40, et la série finale montre livrée = reçue au bruit près. *Pourquoi le
retrait plutôt qu'une peau moins réduite.* À 0,9 et 0,95 le cas
`noncub_a10_14107` échoue encore (7,1e-02 à 0,95) ; le gain potentiel
(quelques % de `t_neigh` et `t_force`) n'achète pas la tolérance, et le gain
annoncé n'était de toute façon pas confirmé (+0,1 % n. c. par la vérification
indépendante).

## 7. Ce que MAQAO a apporté, pièce par pièce

**Utile.**
- *CQA par boucle (`expert_loops.csv`, `cqa_boucle_*.txt`)* : a désigné la
  boucle 22 (`force.cpp`) à 65,4 % du temps et chiffré ses uops par groupe,
  ses 11 mélanges port unique et sa pression des ports. C'est ce qui a orienté
  la phase C (aller chercher le coût réel au désassembleur et aux compteurs).
- *Couverture par boucle et temps inclusif des fonctions* : confirment la
  répartition `computeForces` 70 %, `NeighborList::build` 16 %, `main` 7 %.
- *« Speedup if no scalar integer » (1,06)* et « slow data structures access »
  (4 accès à pas non unitaire) : ont pointé le coût d'adressage des accès
  dispersés (non concrétisé, piste 3 du relais).

**Trompeur ou inutilisable.**
- *Les cycles CQA* : 12,67 par groupe, alors que la mesure donne 19,1. CQA
  modélise la ressource de ports sans les dépendances ni la mémoire ; il sert à
  comparer deux versions, pas à prédire un temps.
- *« Performance is limited by execution of FP multiply or FMA »* sur la boucle
  de forces : partiellement vrai, mais l'écart principal (6,4 cycles) est
  mémoire, pas FMA. Le conseil « réduire les FMA » n'était pas la bonne porte
  d'entrée.
- *`total_dram_read`/`write` = 0* en `-R1` : aucune information de trafic
  mémoire ; `perf` a fourni les défauts L1/LLC.
- *Modèle de processeur RAPTOR_LAKE* alors que la machine est plus récente :
  les ports et le diviseur (modélisé à 8 cycles, mesuré à 0,71) sont
  indicatifs.
- *Pistes génériques* (« AoS → SoA », « vectoriser ») : la boucle est déjà à
  97,8 % vectorisée ; le conseil AoS → SoA est inapplicable ici (écritures
  dispersées dans `f`).

**Manquant (cherché avec un autre outil).**
- Compteurs matériels : `perf stat` (1,22 défauts L1/groupe, 8,4 M défauts
  LLC sur 2 pas).
- Micro-mesures : débit du diviseur (0,71 cycle, `travail/micro/`) pour écarter
  l'hypothèse « division ».
- Diagnostic de code modifié (exp2) : coût de l'écriture `f[j]` (~3,2
  cycles/groupe, 17 % de `t_force`), invisible par MAQAO.

## 8. Ce qui reste à gagner, et ce qui n'a pas été essayé

- **Boucle de forces (65 %)** : limitée par les ports (FMA et mélanges) et par
  la mémoire (fenêtre de travail 27 cellules ≈ 400 Ko > L1 48 Ko). Mesure :
  19,1 cycles par groupe de 4 paires. Le levier identifié mais non
  concrétisé (chantier important) : **formulation par paires de cellules**
  (parcours par paires de cellules, accumulation dans un tampon local, fenêtre
  2 cellules ≈ 16 Ko dans la L1) ou liste complète (double le nombre de
  divisions). Gain attendu −10 à −20 % de `t_total`. Les tentatives
  incrémentales (prefetch, hoist, saut hors coupure) ont échoué ce tour.
- **Construction de la liste (16 %)** : `findAmong` balaie ~150 candidats par
  atome pour ~38 retenus ; un découpage sphérique par atome (pas une simple
  taille de cellule) pourrait gagner −1 à −3 %. Le tour 2 a montré que
  changer la taille de cellule coûte cher.
- **Intégration (7 %)** : déjà à ~62 Go/s (limite de bande passante d'un
  cœur). Seule une réduction des octets (vitesses en simple précision,
  tolérante) pourrait gagner ~1 %, non essayée.
- **Options libres** : aucune ne bat les options du groupe sur la version
  livrée (phase D).

## 9. Limites

- Une seule machine, un seul compilateur pour les mesures officielles ;
  fréquence non fixée (turbo), mémoire et L3 partagées avec les autres cœurs.
- Aucune variante tolérante livrée ce tour, donc pas de contrôle physique
  2 000 pas requis ; la non-régression stricte (40 cas) est la seule borne.
- Le chemin portable (`-march=x86-64`, sans AVX2) est testé (40 cas, 0
  instruction `ymm`) ; aucune machine ARM n'est disponible.
- La formulation cell-pair n'a pas été implémentée (chantier) ; le gain
  annoncé (−10 à −20 %) est une estimation par Amdahl sur les parts de temps,
  pas une mesure.
- Les cycles/ports CQA sont ceux d'un Raptor Lake ; les explications qui en
  dépendent sont indicatives (diviseur modélisé à 8 cycles, mesuré à 0,71).
- Le bruit du cas long est très faible dans les séries finales (CV 0,16-0,31
  %), mais le matin du tour il était de 0,8-1,2 % sur le cas du groupe : les
  « gains » de < 0,5 % y sont non concluants.

## 10. Traces

- Journal des itérations : `docs/JOURNAL.md`.
- Critique du travail reçu : `docs/CRITIQUE.md`.
- Analyse MAQAO de la version reçue : `docs/analyse.md` ; extraits
  `docs/maqao/recu/`.
- Phase D : `docs/phase_D.md`.
- Mesures brutes : `docs/mesures/series.csv` ; non-régression finale stricte :
  `docs/mesures/nonreg_final_strict.txt` ; non-régression tolérante de la
  version reçue (les 4 échecs) : `docs/mesures/nonreg_recu_tol.txt`.
- Graphique : `docs/graphique_versions.png`, données
  `docs/mesures/graphique_versions.csv`, script `docs/scripts/graphique.py`.
- Fiche de relais : `docs/RELAIS.md`.
- Binaires de référence et expériences : `travail/` (binaires figés dans
  `travail/bin/`, expériences force kernel dans `travail/exp{1,2,3}`,
  micro-benches dans `travail/micro/`, calibration dans `travail/calib/`).
