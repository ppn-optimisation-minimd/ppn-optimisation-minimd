# Fiche de relais

## 1. Version livrée

- Commit livré (sortie de `git rev-parse HEAD` dans `code/`) : `414d60d8e601c2f7eebeaac951f892ac8a4f5fdf`
- En une phrase, ce qui a changé pendant ce tour : la boucle de forces est devenue
  une seule boucle AVX2 sans saut dépendant des données (listes complétées à un
  multiple de 4, `Vec3` de 32 octets, 4 voisins par registre), la construction de
  la liste prépare et balaie les candidats par cellule en AVX2, et l'intégration
  fait un parcours mémoire de moins par pas ; chemin scalaire portable conservé.
- Mesure finale (même série, CPU 6, médianes, nombre d'exécutions) : série
  `finale` de `docs/mesures/series.csv`, 5 exécutions alternées par version et
  par cas, après une exécution de chauffe, options du groupe.

| Version | Cas du groupe `t_total` | Cas long `t_total` |
|---|---|---|
| `origine` | 8,035 s (± 0,031) | 36,120 s (± 0,045) |
| reçue (rien au premier tour) | rien | rien |
| livrée | 3,757 s (± 0,026), ×2,14 | 11,233 s (± 0,009), ×3,22 |

## 2. Optimisations retenues pendant ce tour

Gains mesurés sur le cas du groupe, par rapport au commit précédent, dans la
série de l'itération (`docs/JOURNAL.md`) ; entre parenthèses, le cas long.

| Commit (abrégé) | Catégorie | Ce qui change | Gain mesuré (`t_total`, cas du groupe) | Indice (métrique MAQAO et valeur, ou autre moyen) |
|---|---|---|---|---|
| `9d3ac3c` | stricte | force calculée pour toutes les paires puis masquée (`keepIf`, masque entier → `cmov`) au lieu du `return` | −4,2 % (long −36,9 %) | CQA boucle 20 : 4 chemins, « main/first bottleneck », `flow_complexity` 1,99 ; décisif hors MAQAO : `perf stat` 2 377 M erreurs de prédiction (long), pas liquide 2× plus cher que pas cristal |
| `90056f0` | stricte | boucle de forces en AVX2, 4 voisins par registre ; `Vec3` de 32 octets | −32,2 % (−29,3 %) | boucle 20 : `Vectorization Ratio` 32 %, « fully vectorized » 9,00 → 2,88 cycles ; `used ymm registers` 0 |
| `c29534e` | stricte | opérateurs de `Vec3` sur les 4 composantes | −1,1 % (−1,0 %) | boucles d'intégration : `Vectorization Ratio` 100 → 87-89 % après it02 |
| `60a1882` | stricte | listes complétées à un multiple de 4 (places « i lui-même ») ; une seule boucle de forces, `i += n == first[i+1]` | −2,6 % (−4,8 %) | boucle externe 18,5 %, 4 chemins, CQA 17,5 cycles contre ≈ 71 mesurés par atome ; `perf record -e branch-misses` |
| `f3b7a53` | stricte | candidats sans décalage préparés une fois par cellule (`CellNeighborhood`), un balayage par atome (`findAmong`) | −2,3 % (−2,0 %) | `findWithin` 2,73 s dont 1,42 s hors de sa boucle (`fonctions.txt`) |
| `ec341af` | stricte | `findAmong` en AVX2 (4 candidats, compaction `pshufb` + table) | −2,5 % (−2,4 %) | boucle 35 : CQA 5,67 cycles, `Vectorization Ratio` 25 %, « fully vectorized » 2,00 |
| `8657493` | stricte | fin d'un pas et début du suivant en un seul parcours (`advanceVelocitiesThenPositions`) | −2,6 % (−2,6 %) | calcul du trafic mémoire (8 → 5 tableaux par pas) ; MAQAO : boucles déjà 100 % vectorisées, aucune métrique de trafic en `-R1` |
| `31f576e` | stricte | f remis à zéro par la passe d'intégration, plus de `std::fill` | −2,1 % (−1,7 %) | boucle `std::fill` 2,9 % ; raisonnement sur le trafic (CQA n'y voit rien à gagner) |
| `bfdc6c3` | stricte | `prepare` sans `resize`/`iota` par intervalle | −4,2 % (−4,4 %) | boucle 37 : 258 chemins, CQA « slowdown caused by scalar integer instructions » 30,67 → 10,00 cycles |
| `747dd76` | stricte | noyau AVX2 : différences par voisin, `fnmadd`, plus de transposition inverse (44 → 40 µops vectorielles) | −9,3 % (−9,2 %) | boucle 21 : CQA 17 cycles, P1 17 / P5 16,5 (ports vectoriels saturés) → 14,33 |
| `f2d9598` | stricte | w = σ²/r², q = w³, facteur q(c1 q − c2)w ; `tiny` = σ²·2⁻⁶⁴ ajouté à r² rend le complément nul sans masque (40 → 36 µops) | −3,6 % (−4,1 %) | boucle 21 : CQA 14,33 cycles, « limited by FP multiply or FMA » → 12,83 |
| `9a503a9` | stricte | paires à travers les bords en AVX2 (`boundaryPairs`, `pairFactors` commun) | −1,0 % (−1,0 %) | boucle 20 : `Vectorization Ratio` 45 %, CQA 10 cycles par paire |
| `414d60d` | stricte | relecture : README, commentaires, réserve de la liste avec le complément | sans gain attendu | — |

## 3. Variantes tolérantes

| Option de compilation | Ce qu'elle approxime | Écart max sur T, U, P (non-régression) | Contrôle physique sur 2 000 pas (moyennes, dérive) | Gain mesuré |
|---|---|---|---|---|
| aucune | — | — | — | — |

## 4. Verdict sur le travail reçu

Rien au premier tour.

## 5. Où passe le temps dans la version livrée

ONE-View sur le cas long (`-s 100 -n 60`), binaire livré
(`docs/maqao/finale/`, mêmes boucles que `docs/maqao/it12/`) :

| Boucle MAQAO | Code | Part du temps | Temps (s) | CQA |
|---|---|---|---|---|
| 21 | `interiorPairs<false>` (force.cpp:140-160), boucle unique sur les groupes de 4 voisins | 66,6 % | 8,30 | 1 chemin ; vectorisation 96 % ; 12,83 cycles par groupe (12,5 si entièrement vectorisée) ; « limited by execution of FP multiply or FMA » (mesuré ≈ 18 cycles) |
| 40 | `findAmong` AVX2 (neighbor.cpp, mise en ligne dans `NeighborList::build`) | 7,7 % | 0,97 | 1 chemin ; 92 % ; 7,5 cycles pour 4 candidats ; « found no such bottlenecks » |
| 14 | `advanceVelocitiesThenPositions` (main.cpp:48, vec3.hpp:15) | 7,3 % | 0,90 | 100 % ; 8 cycles ; « limited by writing data to caches/RAM (store unit) » ; en réalité limitée par le débit mémoire (≈ 50 Go/s calculés), que CQA ne voit pas |
| 20 | `boundaryPairs<false>` (force.cpp:199-209) | 3,2 % | 0,40 | 98 % ; 18,5 cycles pour 4 paires ; « no such bottlenecks » ; lectures hors cache (paires de faces opposées) |
| 23 | `interiorPairs<true>` (pas affichés : énergie, viriel) | 2,7 % | 0,34 | 97 % ; 16,17 cycles ; « FP multiply or FMA » |

Par fonction (temps inclusif) : `computeForces` 69,8 %, `NeighborList::build`
15,4 %, `main` (intégration mise en ligne) 7,3 %, `computeForcesAndSums` 2,8 %,
`createSystem` 1,1 %.

Compteurs hors MAQAO (cas du groupe, `docs/perf/it12_ports.txt`) : ≈ 18,6 cycles
par groupe de 4 paires dans `computeForces`, soit ≈ 4,6 cycles par paire (le
modèle CQA en annonce 12,83 par groupe) ; opérations flottantes par groupe :
8,1 sur chacun des ports V0 et V1 (multiplications, fma), 3,0 sur V2 et V3
(additions). Variantes de diagnostic (`JOURNAL.md`, it13) : aucun élément du
noyau ne domine (mises à jour de f[j] ≈ 8 %, division ≈ 6 %, chaîne f[i] ≈ 3 %,
lectures de x[j] hors L1 ≈ 0 %).

## 6. Pistes ouvertes

| # | Piste | Gain attendu (sur t_total, options du groupe) | Confiance | Déjà tenté |
|---|---|---|---|---|
| 1 | **Variante tolérante simple précision** du noyau de forces (`-D`) : différences en double puis converties en float, 8 paires par registre (`vdivps`), forces accumulées en double ; contrôle physique sur 2 000 pas à faire | −15 à −25 % (supposé : t_force −20 à −35 %) | moyenne | rien |
| 2 | Construction : moins de candidats par atome (rangées de cellules hors de portée de l'atome écartées ; ≈ 150 candidats balayés par atome, dont une partie seulement retenue — proportion non mesurée) ; trouver d'abord ce qui limite `findAmong` (pas le nombre de µops : it15) | −0,5 à −2 % (supposé) | faible | it14 (fusion demi-voisinage/préparation) et it15 (coordonnées en tableaux x/y/z) : plus lents |
| 3 | Pour clang : écrire la somme des 4 forces dans un registre avant l'ajout à f[i] d'une façon que clang ne réassocie pas (clang 22 fait une chaîne de 4 fma depuis f[i] : +15 %, `docs/phase_D.md`) | 0 avec GCC ; −15 % pour clang | moyenne | rien |
| 4 | Intégration : elle tourne à ≈ 50 Go/s (débit mémoire) ; seule une réduction des octets (vitesses sur 24 octets, simple précision tolérante) peut gagner | −0,5 à −1 % | faible | it07, it08 (retenues) |
| 5 | Initialisation (1,05 s, secondaire) : `createSystem`, première construction, forces du pas 0 | sur l'initialisation seulement | — | rien |

## 7. Pistes essayées et abandonnées

| Piste | Mesure obtenue | Raison de l'abandon |
|---|---|---|
| it01 : sélection par `?:` ou par multiplication par `(double)(r2 < rc²)` | non mesurée | GCC recrée un saut (lu dans `objdump`) ; remplacée par le masque entier `keepIf` |
| it02 : copie des derniers indices d'un atome | non mesurée | devenait un appel à `memcpy` par atome ; remplacée (puis supprimée par it04) |
| it10a : diffusion de factor_k par écriture en mémoire puis `vbroadcastsd` | t_force ×1,76 (16,69 s contre 9,48 s, cas long) | relectures bloquées (`tma_l1_bound` 10,9 % contre 3,7 %) ; mécanisme exact non identifié |
| it13 : f[j] −= b·d et f[i] += Σ par mul + sub/add (équilibrer V0/V1 et V2/V3) | +2,2 % (groupe), +2,8 % (long) | V0/V1 ne limitent pas |
| it14 : demi-voisinage et préparation en un seul parcours, écriture vectorielle des indices | t_neigh +7,4 à +7,7 % | +2,2 M erreurs de prédiction (15 % de la perte) ; le reste n'est pas expliqué |
| it15 : coordonnées des candidats en tableaux x/y/z (transposition une fois par construction dans `system.f`, copie par cellule), sans transposition dans `findAmong` | t_neigh +2,0 % (groupe, concluant), +3,0 % (long, n. c.) ; instructions −2,6 %, cycles inchangés | CQA « front end 7,50 cycles » trompeur : la boucle n'est pas limitée par les µops ; +3,8 M erreurs de prédiction (boucle de copie par intervalle). Variante gardée : `travail/variantes/it15_neighbor.cpp` |
| Localité (ordre des cellules) | non tentée | `tma_l2_bound` 0,3 %, `tma_l3_bound` 1,8 % ; variante D6 (x[j] toujours en L1) : 0 % |
| Phase D, version finale : LTO, PGO, clang | +1,3 %, +1,4 %, +15 % (cas du groupe) | aucune option libre ne bat les options du groupe sur la version finale |

## 8. Doutes et risques

- **Bruit de mesure** : le 2026-12-13, la machine a été perturbée par moments par
  une activité invisible depuis l'environnement de travail (espace de processus
  isolé) : CV de 1 à 5 % au lieu de 0,1-0,3 %, températures jusqu'à 74 °C. Les
  séries it14 et `diag_noyau_it12_b` en souffrent ; la série finale : CV dans
  `docs/RAPPORT.md` §3.
- **Exactitude** : comparée à l'origine à 1e-6 sur ≤ 200 pas (34 cas, écart 0 à
  l'affichage). Le système est chaotique : sur des milliers de pas, les arrondis
  différents (ordre des sommes, forme w = σ²/r², `tiny`) feront diverger les
  trajectoires ; les moyennes doivent rester compatibles (non vérifié sur 2 000
  pas, car aucune variante tolérante).
- **`tiny` = σ²·2⁻⁶⁴** : sûr tant que 48ε/σ² < 2⁵⁷⁵ (facteur fini pour les places
  de complément) ; une paire réelle à r < 10⁻⁹ σ serait traitée comme un
  complément (force nulle) — impossible avec ce potentiel.
- **Portabilité** : chemin portable testé par une compilation `-march=x86-64`
  (4 cas, 0 instruction ymm) ; **pas testé sur ARM** (pas de machine ARM ici).
  Il n'utilise que du C++17 standard (`alignas(32)`, littéral `0x1p-64`).
- **Mémoire** : +11 % (971 → 1 080 Mo) à cause des `Vec3` de 32 octets et du
  complément des listes.
- **Paire à distance nulle** : ignorée (origine : force infinie puis arrêt
  « la simulation a divergé »). Écrit dans le README.
- **Modèle MAQAO** : Raptor Lake, alors que les cœurs P de l'Arrow Lake ont des
  ports d'addition séparés (V2, V3) ; les cycles CQA et les ports annoncés sont
  indicatifs.

## 9. Outils

- Script de non-régression : `docs/scripts/nonreg.py`. `python3
  docs/scripts/nonreg.py` (34 cas : cas du groupe et long, cas de `valider.sh`,
  `-nx 10 -ny 12 -nz 14 -n 100`, `-s 4 -n 20` et voisins, fichiers de
  `outils/entrees/`, compilation `-march=x86-64` sur 4 cas, 10 cas d'interface
  comparés à l'octet près : sorties, erreurs, codes de retour). Options :
  `--rapide` (sans les cas à 4 M atomes), `--extra "-D…"` (variante tolérante,
  tolérance 1e-2), `--binaire chemin` (candidat déjà construit, phase D),
  `--code` (autre arbre). Code de retour non nul en cas d'échec. Les sorties de
  l'origine sont mises en cache dans `travail/nonreg/refcache/`.
- Mesure : `outils/mesurer.sh docs/mesures/series.csv <série> <cas> 5 nom=binaire …`
  sur le CPU 6 (hors bac à sable : `taskset -c 6` y est refusé). Les noms de
  plus de 13 caractères sont mal alignés dans son tableau : relire le CSV.
- Phase D : `docs/scripts/phase_d.py [--versions origine,finale] [--variantes …]`
  construit les variantes d'options dans `travail/phaseD/` (Makefile inchangé).
- Graphique : `docs/scripts/graphique.py [--serie finale]` →
  `docs/graphique_versions.png`, `docs/mesures/graphique_versions.csv`.
- MAQAO : `outils/oneview.sh <dossier> <binaire>` puis
  `docs/scripts/extraire_maqao.py <dossier> docs/maqao/<version> 10` (CSV,
  métriques globales, boucles, fonctions, diagnostics, CQA des 10 boucles
  principales) ; `docs/scripts/cqa_texte.py` (CQA JSON → texte). Les numéros de
  boucle changent d'une version à l'autre : se fier aux lignes source.
