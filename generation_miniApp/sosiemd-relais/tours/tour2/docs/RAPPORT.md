# Rapport — reprise de l'optimisation de sosieMD (tour 2)

## 1. Résultat en trois phrases

Avec les options du groupe (CPU 6, cas du groupe), sosieMD passe de 8,094 s
(`origine`) à 3,619 s (version livrée), soit −3,9 % de plus que la version reçue
(3,765 s) et ×2,24 par rapport à l'origine ; sur le cas long, 36,010 s →
11,078 s (×3,25, dont −1,9 % dus à ce tour). Le gain de ce tour vient d'avoir
gardé `f[i]` dans un registre pendant la liste de voisins d'un atome (boucle de
forces imbriquée, −4,7 % de `t_force` sur le cas du groupe) ; une variante
tolérante (`-DSOSIE_ELAGUE`, peau de liste à 80 %) ajoute encore −2,5 % sur le
cas long. Aucune option de compilation libre ne bat les options du groupe sur la
version livrée.

## 2. Conditions de mesure

- Machine : Intel Core Ultra 9 275HX (Arrow Lake ; AVX2 et FMA, sans AVX-512),
  CPU 6 (cœur performance) réservé aux mesures, `taskset -c 6`. Fréquence non
  fixée (turbo).
- Compilateur : GCC 16.2.1. Options du groupe (Makefile inchangé) :
  `-Ofast -g -march=native -funroll-loops -fno-inline-functions
  -fno-omit-frame-pointer`.
- Outils : `outils/mesurer.sh` (une chauffe puis exécutions alternées, 5 par
  version et par cas) ; médiane, moyenne, écart-type, coefficient de variation
  (CV) ; un gain n'est « concluant » que s'il dépasse deux fois le CV. `t_total`,
  `t_force`, `t_neigh`, `t_other` viennent de `PERF_SUMMARY` ; l'initialisation
  est le temps d'horloge du processus moins `t_total` ; la mémoire est le RSS
  maximal.
- Cas : groupe = `-i outils/entrees/in.param_analyse -s 100` (4 M d'atomes,
  20 pas) ; long = le même avec `-n 60`.
- Bruit observé : CV de `t_total` entre 0,04 % et 0,5 % sur les séries finales
  (une exécution isolée de la version reçue à 11,88 s dans la première série,
  écartée par la médiane). Aucune mesure n'a été prise pendant une compilation
  ou un profilage. Les séries finales : `finale2_groupe`, `finale2_long`,
  `finale2_libre_groupe`, `finale2_libre_long` (`docs/mesures/series.csv`).
- MAQAO 2026.1.0, ONE-View `-R1` sur le cas long (uarch RAPTOR_LAKE, CPU 6).

## 3. Versions et temps

Médianes ± écart-type, 5 exécutions par version et par cas.

**Options du groupe**

| Version | Cas | t_total (s) | t_force (s) | t_neigh (s) | t_other (s) | init (s) | mémoire (Mo) |
|---|---|---|---|---|---|---|---|
| origine | groupe | 8,094 ± 0,022 | 6,897 ± 0,022 | 0,905 ± 0,003 | 0,289 | 1,545 | 970,9 |
| reçue | groupe | 3,765 ± 0,004 | 2,922 ± 0,004 | 0,544 ± 0,002 | 0,299 | 1,025 | 1080,4 |
| livrée | groupe | 3,619 ± 0,004 | 2,783 ± 0,005 | 0,538 ± 0,001 | 0,300 | 1,023 | 1080,4 |
| livrée + élaguée | groupe | 3,597 ± 0,006 | 2,774 ± 0,004 | 0,526 ± 0,002 | 0,298 | 1,013 | 1081,3 |
| origine | long | 36,010 ± 0,026 | 32,415 ± 0,029 | 2,720 ± 0,008 | 0,862 | 1,539 | 970,9 |
| reçue | long | 11,292 ± 0,020 | 8,810 ± 0,019 | 1,607 ± 0,004 | 0,872 | 1,028 | 1080,4 |
| livrée | long | 11,078 ± 0,017 | 8,596 ± 0,010 | 1,611 ± 0,008 | 0,872 | 1,017 | 1080,4 |
| livrée + élaguée | long | 10,807 ± 0,011 | 8,357 ± 0,009 | 1,580 ± 0,003 | 0,872 | 1,012 | 1081,3 |

**Options libres** (meilleure option libre de chaque version : clang 22 + LTO
pour l'origine ; mise en ligne libre pour la reçue et la livrée, seule variante
non dégradée)

| Version | Cas | t_total (s) | t_force (s) | t_neigh (s) | t_other (s) | init (s) | mémoire (Mo) |
|---|---|---|---|---|---|---|---|
| origine | groupe | 7,659 ± 0,032 | 6,595 ± 0,020 | 0,715 ± 0,002 | 0,345 | 1,191 | 970,7 |
| reçue | groupe | 3,773 ± 0,018 | 2,931 ± 0,018 | 0,544 ± 0,001 | 0,298 | 1,032 | 1080,4 |
| livrée | groupe | 3,635 ± 0,002 | 2,800 ± 0,001 | 0,539 ± 0,002 | 0,299 | 1,026 | 1080,4 |
| origine | long | 33,491 ± 0,098 | 30,226 ± 0,020 | 2,198 ± 0,084 | 1,043 | 1,192 | 970,8 |
| reçue | long | 11,392 ± 0,070 | 8,895 ± 0,049 | 1,622 ± 0,007 | 0,879 | 1,036 | 1080,4 |
| livrée | long | 11,143 ± 0,006 | 8,650 ± 0,004 | 1,613 ± 0,003 | 0,881 | 1,026 | 1080,4 |

Gains : livrée contre reçue −3,9 % (groupe) et −1,9 % (long) aux options du
groupe ; livrée contre origine −55,3 % (×2,24) et −69,2 % (×3,25). Avec les
meilleures options libres des deux côtés, le code gagne ×2,11 (groupe) et ×3,00
(long). Les options du groupe restent les meilleures sur les versions reçue et
livrée (l'inlining libre est neutre à +0,4 %). La mémoire augmente de 11,3 % par
rapport à l'origine (Vec3 de 32 octets et complément des listes) : c'est un
héritage du tour 1, non modifié ici.

## 4. Résumé de la critique du travail reçu

Une ligne par commit reçu ; preuve principale. Détail dans `docs/CRITIQUE.md`.

| Commit reçu | Verdict | Preuve |
|---|---|---|
| c01 `9d3ac3c` force sans branchement | gardée | gain confirmé (VERIF −4,2 % ; `perf` : −85 % d'erreurs de prédiction) |
| c02 `90056f0` noyau AVX2 | gardée | confirmé (VERIF −33,0 %), gain réel mais < promesse CQA |
| c03 `c29534e` Vec3 sur 4 composantes | gardée, gain nul | VERIF −0,3 % puis −0,0 % (non concluant), contrairement à −1,1 % annoncé |
| c04 `60a1882` listes multiples de 4 | gardée | confirmé (VERIF −3,0 %) ; complétion correcte sur petites boîtes |
| c05 `f3b7a53` candidats par cellule | gardée | confirmé (VERIF −2,4 %) ; liste identique |
| c06 `ec341af` balayage AVX2 | gardée | confirmé (VERIF −2,6 %) ; compaction `pshufb` correcte |
| c07 `8657493` fusion des demi-pas | gardée | confirmé (VERIF −2,3 %) ; cas « pas affiché » correct |
| c08 `31f576e` f remis à zéro par l'intégration | gardée | confirmé (VERIF −2,0 %) ; contrat tenu par les trois chemins |
| c09 `bfdc6c3` préparation sans resize | gardée | confirmé (VERIF −4,2 %, −4,8 % retiré) |
| c10 `747dd76` noyau fnmadd | gardée | confirmé (VERIF −9,4 %) |
| c11 `f2d9598` facteur w = σ²/r² | gardée | confirmé (VERIF −4,0 %) ; le masque subsiste pour U et le viriel |
| c12 `9a503a9` bords AVX2 | gardée | confirmé (VERIF −1,1 %) |
| c13 `414d60d` relecture | gardée | sans effet (VERIF +0,0 %) |

Critique de la démarche : qualité des commits élevée, mais c03 est surévalué ;
la piste tolérante n'a pas été étudiée ; le goulot résiduel de la boucle de
forces a été déclaré introuvable sans compteurs (CQA annonce 12,83 cycles, la
mesure 19-20 ; `perf` : core-bound 34 %, memory-bound 19 %).

## 5. Itérations de ce tour

| # | Piste | Indice | Gain attendu | Gain mesuré | Catégorie | Décision |
|---|---|---|---|---|---|---|
| 1 | boucle imbriquée, `f[i]` dans un registre | CQA boucle 21 (68 uops, f[i] RMW/groupe), `llvm-mca`, topdown | −2 à −5 % | groupe −3,9 %, long −1,6 % | stricte | retenue `f7a0ca1` |
| 2 | déroulage interne ×2 | `llvm-mca` (latence supposée) | −5 à −10 % | long +2,3 % (`t_force`) | stricte | abandonnée |
| 3 | peau de liste à 80 % | calcul des paires hors coupure, piste du tour 1 | −2 à −6 % | long −2,5 %, groupe −0,6 % | tolérante | retenue `0a4345c` |
| 4 | fusion repliement + tri | passe mémoire en trop | ~−1 % de `t_neigh` | +0,5 % (non concluant) | stricte | abandonnée |
| — | cellules plus petites (0,35·marge) | moins de candidats par atome | −1 à −4 % | long : `t_neigh` +68 %, `t_total` +12,7 % | stricte | abandonnée (essai hors journal initial, `docs/mesures/series.csv` série `it_cells`) |
| — | options libres (inline, LTO, PGO, clang) | phase D | 0 à −2 % | neutre à −2 % (défavorable) | — | aucune retenue |

## 6. Les optimisations retenues, expliquées

**Itération 1 — boucle de forces imbriquée (stricte, `f7a0ca1`).**
*Problème.* La boucle de forces parcourait toute la liste de voisins en une
seule boucle ; à chaque groupe de 4 voisins, elle lisait `f[i]` en mémoire,
ajoutait la somme des quatre forces, puis la réécrivait. Or `i` ne change
qu'entre deux atomes (tous les ~10 groupes). On payait donc un chargement, un
magasin et une addition de vecteur par groupe, et surtout une dépendance
mémoire `f[i]` entre groupes consécutifs.
*Changement.* Deux boucles : l'une sur les atomes, l'autre sur les groupes de la
liste de l'atome. `f[i]` est chargé une fois avant la boucle interne, modifié
dans un registre `__m256d fi`, et réécrit une fois après. `x[i]` est aussi
chargé une fois par atome.
*Pourquoi c'est plus rapide.* On retire 3 uops sur les 68 du groupe (un
chargement, un magasin, une addition) et la dépendance mémoire qui sérialisait
les groupes d'un même atome. Le saut de fin de boucle interne, présent une fois
par atome, coûte moins que les ~10 allers-retours mémoire économisés. Mesure :
`t_force` −4,7 % (groupe), −2,1 % (long).

**Itération 3 — peau de liste à 80 % (tolérante, `0a4345c`).**
*Problème.* La liste de voisins est construite avec le rayon de coupure plus une
peau de 0,3 (pour ne pas la reconstruire à chaque pas). Au moment de la
construction, ~29 % des paires de la liste sont déjà au-delà du rayon de
coupure : la boucle de forces les calcule puis les annule par un masque.
*Changement.* Sous `-DSOSIE_ELAGUE`, la liste est construite avec 80 % de la
peau (`cutoff + 0,8·skin`), ce qui retire ~6 % des paires.
*Pourquoi c'est plus rapide.* Moins de paires parcourues et moins de voisins à
trier et à écrire. Le prix est une approximation : une paire qui entre dans le
rayon de coupure entre deux reconstructions est manquée jusqu'à la suivante ;
l'erreur est bornée (la liste est refaite tous les 20 pas), et le contrôle
physique la trouve négligeable (moyennes de T, U, P à moins de 0,4 écart-type de
l'origine sur 2 000 pas).

## 7. Ce que MAQAO a apporté, pièce par pièce

**Utile.**
- *CQA par boucle (`expert_loops.csv`, `cqa_boucle_*.txt`)* : a désigné la
  boucle 22/21 (`force.cpp`) à 65-67 % du temps et chiffré ses 68 uops par
  groupe, ses 11 mélanges de registres (transposition + diffusions) et la
  pression des ports (P0/P1/P5 à ~12,8). C'est ce qui a motivé l'itération 1
  (aller chercher les uops `f[i]` dans le détail du CQA, puis vérifier au
  désassembleur).
- *Couverture par boucle et temps inclusif des fonctions* : confirment la
  répartition `computeForces` 70 %, `NeighborList::build` 15 %, `main` 8 %.
- *« Speedup if no scalar integer » (1,05-1,32)* et « slow data structures
  access » : ont orienté la recherche du coût d'adressage (non concrétisée, voir
  §8).

**Trompeur ou inutilisable.**
- *Les cycles CQA* : 12,67-12,83 par groupe sur la version livrée, alors que la
  mesure et `llvm-mca` donnent 19-20. CQA modélise la ressource de ports sans les
  dépendances ni la mémoire ; il sert à comparer deux versions, pas à prédire un
  temps.
- *« Performance is limited by execution of FP multiply or FMA »* sur la boucle
  de forces : partiellement vrai (P0/P1 chargés), mais P5 (mélanges) est au même
  niveau, et `perf` montre 19 % de memory-bound. Le conseil « réduire les FMA »
  n'était pas la bonne porte d'entrée ; le gain est venu des uops mémoire de
  `f[i]`.
- *`total_dram_read`/`write` = 0* en `-R1` : aucune information de trafic
  mémoire ; `perf` a fourni les défauts L1/LLC et le topdown.
- *Modèle de processeur RAPTOR_LAKE* alors que la machine est un Arrow Lake
  (« Current model is not handled (0xc6) ») : les ports V2/V3 de l'Arrow Lake ne
  sont pas modélisés.
- *Pistes génériques* (« AoS → SoA », « vectoriser ») : la boucle est déjà à
  96-98 % vectorisée ; le conseil AoS → SoA est inapplicable ici (écritures
  dispersées dans `f`).

**Manquant (cherché avec un autre outil).**
- Compteurs matériels : `perf stat` (cycles, instructions, défauts L1/LLC),
  `perf stat --topdown` (core-bound 34 %, memory-bound 19 %), et une
  micro-mesure du diviseur (≈ 1,2 cycle par `vdivpd` 256 bits) pour écarter
  l'hypothèse « division ».
- Modèle de dépendances et de ports plus fin : `llvm-mca -mcpu=arrowlake` sur
  l'assembleur extrait du CQA (19,2 cycles, P5 13,9 / P1 13,8).
- Ce que MAQAO ne voit pas : la liste de voisins (élagage) et le trafic mémoire
  des tableaux, trouvés par calcul et par `perf`.

## 8. Ce qui reste à gagner, et ce qui n'a pas été essayé

- **Boucle de forces** : elle est limitée par les ports (FMA et mélanges) et un
  peu par la mémoire ; ~4,9 cycles par paire. Les leviers identifiés mais non
  concrétisés : réduire le scalaire entier (indices en décalage d'octets), ou
  changer la structure pour supprimer l'écriture dispersée `f[j]` (liste
  complète : double les divisions ; accumulation par blocs de cellules : chantier
  important et incertain).
- **Construction de la liste** : `findAmong` balaie ~150 candidats par atome
  pour ~38 retenus. Un élagage par atome des rangées de cellules hors de portée
  pourrait gagner quelques %, mais l'essai de cellules plus petites (0,35·marge)
  a coûté 68 % de `t_neigh` : le surcoût des cellules domine. À reprendre avec un
  vrai découpage sphérique, pas une simple taille de cellule.
- **Intégration** : déjà à ~62 Go/s (limite de bande passante d'un cœur). Seule
  une réduction des octets (vitesses en simple précision, tolérante) pourrait
  gagner ~1 %, non essayée.
- **Tolérant** : simple précision dans le noyau de forces (division et facteur en
  float, 8 paires par registre). La micro-mesure montre que le diviseur n'est
  pas le goulet (≈ 1,2 cycle), donc le gain attendu est plus modeste que ce que
  laissait penser le tour 1 (−5 à −10 % sur `t_force`, non mesuré).

## 9. Limites

- Une seule machine, un seul compilateur pour les mesures officielles ;
  fréquence non fixée (turbo), mémoire et L3 partagées avec les autres cœurs.
- La variante tolérante est vérifiée à 1e-2 sur ≤ 200 pas (non-régression) et
  physiquement sur 2 000 pas à 32 000 atomes ; elle n'a pas été testée à 4 M
  d'atomes sur des milliers de pas (coût), et le système est chaotique.
- Le chemin portable (`-march=x86-64`, sans AVX2) est testé sur x86 ; aucune
  machine ARM n'est disponible pour vérifier la compilation chez les camarades.
- La piste « indices en décalage d'octets » et le découpage sphérique des
  cellules n'ont pas été implémentés (temps) ; les gains annoncés pour ces
  pistes sont des hypothèses, pas des mesures.
- Les cycles/ports CQA sont ceux d'un Raptor Lake ; les explications qui en
  dépendent sont indicatives.
- Le bruit du cas long est très faible dans les séries finales (CV 0,1-0,2 %),
  mais une exécution lente isolée est apparue dans la première série de la
  version reçue ; elle n'a pas affecté les médianes.

## 10. Traces

- Journal des itérations : `docs/JOURNAL.md`.
- Critique du travail reçu : `docs/CRITIQUE.md`.
- Analyse MAQAO de la version reçue : `docs/analyse.md` ; de la version livrée :
  `docs/maqao/finale2/`.
- Phase D : `docs/phase_D.md`.
- Mesures brutes : `docs/mesures/series.csv` ; non-régression finale :
  `docs/mesures/nonreg_final_strict.txt` et `nonreg_final_tol.txt`.
- Compteurs : `docs/perf/` ; contrôle physique : `docs/phys_controle.txt`.
- Graphique : `docs/graphique_versions.png`, données
  `docs/mesures/graphique_versions.csv`, script `docs/scripts/graphique.py`.
- Fiche de relais : `docs/RELAIS.md`.
