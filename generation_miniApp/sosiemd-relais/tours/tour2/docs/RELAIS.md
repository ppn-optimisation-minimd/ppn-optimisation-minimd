# Fiche de relais — tour 2

## 1. Version livrée

- Commit livré (sortie de `git rev-parse HEAD` dans `code/`) :
  `6c033836d772b1c6ee173215cd97b718b9a41eea`
- En une phrase, ce qui a changé pendant ce tour : la boucle de forces parcourt
  un atome à la fois et garde `f[i]` dans un registre pendant toute sa liste
  (moins d'uops mémoire, plus de dépendance) ; une variante tolérante
  (`-DSOSIE_ELAGUE`) réduit la peau de la liste de voisins à 80 %. Aucune option
  de compilation libre ne bat les options du groupe.
- Mesure finale (même série, CPU 6, médianes, 5 exécutions alternées, options du
  groupe) : séries `finale2_groupe` et `finale2_long` de
  `docs/mesures/series.csv`.

| Version | Cas du groupe `t_total` | Cas long `t_total` |
|---|---|---|
| `origine` | 8,094 s (± 0,022) | 36,010 s (± 0,026) |
| reçue (`recu`, tour 1) | 3,765 s (± 0,004) | 11,292 s (± 0,020) |
| livrée (options du groupe) | 3,619 s (± 0,004) | 11,078 s (± 0,017) |
| livrée + `-DSOSIE_ELAGUE` | 3,597 s (± 0,006) | 10,807 s (± 0,011) |

## 2. Optimisations retenues pendant ce tour

Gains mesurés sur le cas du groupe (entre parenthèses, le cas long), par rapport
au commit précédent, dans la série de l'itération (`docs/JOURNAL.md`).

| Commit (abrégé) | Catégorie | Ce qui change | Gain mesuré (`t_total`, cas du groupe) | Indice (métrique MAQAO et valeur, ou autre moyen) |
|---|---|---|---|---|
| `f7a0ca1` | stricte | boucle de forces imbriquée : un atome, puis ses groupes de 4 voisins ; `f[i]` et `x[i]` restent dans des registres pendant la liste | −3,9 % (long −1,6 %) | CQA boucle 21 : 68 uops dont 1 chargement + 1 magasin de `f[i]` par groupe, 12,83 cycles ; `llvm-mca`/arrowlake 19,2 cycles, P5 13,9 ; `perf --topdown` core-bound 34 % |
| `0a4345c` | tolérante (`-DSOSIE_ELAGUE`) | liste construite avec `cutoff + 0,8·skin` au lieu de `cutoff + skin` (~6 % de paires en moins) | −0,6 % non concluant (long −2,5 %) | calcul : 29 % des paires de la liste hors coupure au build ; CQA ne voit pas la liste |
| `6c03383` | stricte | relecture : commentaire de la boucle, README (variante tolérante) | sans gain attendu | — |

## 3. Variantes tolérantes

| Option de compilation | Ce qu'elle approxime | Écart max sur T, U, P (non-régression) | Contrôle physique sur 2 000 pas (moyennes, dérive) | Gain mesuré |
|---|---|---|---|---|
| `-DSOSIE_ELAGUE` | liste de voisins élaguée (peau à 80 %) : les paires qui entrent dans la coupure entre deux constructions sont manquées | 5,0e-3 (sur P), 34 cas à 1e-2 | pas 1000-2000, blocs de 100 : T 0,6985→0,6978, U −5,6680→−5,6682, P 0,7420→0,7435 (≤ 0,4 écart-type combiné) ; énergie totale à 2,6e-4 près en relatif, dérives comparables (`docs/phys_controle.txt`) | groupe −0,6 % (n. c.), long −2,5 % |

## 4. Verdict sur le travail reçu

Détail et preuves : `docs/CRITIQUE.md`. Points saillants :

| Commit reçu | Verdict (gardée, modifiée, retirée) | Preuve (mesure, test, métrique MAQAO, fichier et lignes) |
|---|---|---|
| `9d3ac3c` force sans branchement | gardée | `VERIF.md` §4 : −4,2 % à son rang ; `perf` −85 % d'erreurs de prédiction |
| `90056f0` noyau AVX2 | gardée | `VERIF.md` −33,0 % ; cher mais rentable |
| `c29534e` Vec3 sur 4 composantes | gardée, gain requis nul | `VERIF.md` : −0,3 % puis −0,0 % (non concluant), pas −1,1 % |
| `60a1882` listes multiples de 4 | gardée | `VERIF.md` −3,0 % ; vérifiée sur petites boîtes (nonreg) |
| `f3b7a53` candidats par cellule | gardée | `VERIF.md` −2,4 % ; liste identique |
| `ec341af` balayage AVX2 | gardée | `VERIF.md` −2,6 % |
| `8657493` fusion demi-pas | gardée | `VERIF.md` −2,3 % ; cas pas affiché correct |
| `31f576e` f remis à zéro par l'intégration | gardée, contrat fragile | `VERIF.md` −2,0 % ; trois chemins vérifiés dans `main.cpp` |
| `bfdc6c3` préparation sans resize | gardée | `VERIF.md` −4,2 % (−4,8 % retiré) |
| `747dd76` noyau fnmadd | gardée | `VERIF.md` −9,4 % |
| `f2d9598` facteur w = σ²/r² | gardée, commentaire à nuancer | `VERIF.md` −4,0 % ; le masque subsiste pour U et le viriel (`force.cpp`) |
| `9a503a9` bords AVX2 | gardée | `VERIF.md` −1,1 % |
| `414d60d` relecture | gardée | +0,0 % |

## 5. Où passe le temps dans la version livrée

ONE-View sur le cas long (`-s 100 -n 60`), binaire livré (`travail/bin/livree`,
extraits `docs/maqao/finale2/`) :

| Boucle MAQAO | Code | Part du temps | Temps (s) | CQA |
|---|---|---|---|---|
| 22 | `interiorPairs<false>` (`force.cpp:148-165`) | 65,4 % | 8,00 | 1 chemin ; vectorisation 97,8 % ; 12,67 cycles par groupe de 4 paires ; « FP multiply/FMA » ; P5 chargé par 11 mélanges |
| 42 | `findAmong` AVX2 | 7,5 % | 0,92 | 7,5 cycles pour 4 candidats ; « aucun goulet » ; 150 candidats/atome pour 38 retenus |
| 14 | `advanceVelocitiesThenPositions` | 7,1 % | 0,87 | 100 % ; 8 cycles ; limitée par les magasins (≈ 62 Go/s calculés) |
| 20 | `boundaryPairs<false>` | 3,8 % | 0,46 | 18,5 cycles pour 4 paires ; lectures hors cache |
| 25 | `interiorPairs<true>` (pas affichés) | 2,7 % | 0,33 | 16,0 cycles |
| 48 | `std::fill` de `system.f` dans `build` | 1,3 % | 0,17 | 6,08 cycles |

Par fonction : `computeForces` ≈ 70 %, `NeighborList::build` ≈ 15 %, `main`
(intégration) ≈ 8 %. Compteurs (`docs/perf/`) : core-bound 34 %, memory-bound
19 %, 1,55 G défauts L1 (3,1 % des chargements). Mesure de la boucle de forces :
≈ 19-20 cycles par groupe de 4 paires (contre 12,67 selon CQA).

## 6. Pistes ouvertes

| # | Piste | Gain attendu (sur t_total, options du groupe) | Confiance | Déjà tenté |
|---|---|---|---|---|
| 1 | Boucle de forces : supprimer l'écriture dispersée `f[j]` ou réduire le scalaire entier (indices en décalage d'octets) | −1 à −3 % | faible | rien |
| 2 | Construction : élaguer par atome les rangées de cellules hors de portée (découpage sphérique, pas seulement la taille de cellule) | −1 à −3 % | faible | it04 (fusion repliement/tri), cellules à 0,35·marge (+68 % t_neigh) : non |
| 3 | Variante tolérante simple précision du noyau (facteur et division en float) | −5 à −10 % sur `t_force` (soit −3 à −7 % du total) | faible-moyenne | rien (micro-mesure : diviseur ≈ 1,2 cycle, donc pas le goulet) |
| 4 | Intégration : vitesses en simple précision (tolérante), moitié du trafic de `v` | −0,5 à −1,5 % | faible | rien |
| 5 | Reconstruction de liste : moins de candidats ou tri plus rapide | −0,5 à −1 % | faible | it15 du tour 1, it04/cellules de ce tour |
| 6 | `f[j]` lu/écrit par groupes avec préchargement matériel explicite | inconnu | faible | rien |

## 7. Pistes essayées et abandonnées

| Piste | Mesure obtenue | Raison de l'abandon |
|---|---|---|
| it02 : déroulage interne de la boucle de forces ×2 (f[i] en registre) | long : `t_force` +2,3 %, `t_total` +1,8 % | la boucle n'est pas limitée par les dépendances comme `llvm-mca` le suggérait ; code plus gros |
| it04 : fusion du repliement des positions et du tri | long : `t_neigh` +0,5 % (non concluant) | la passe économisée était déjà servie par le cache |
| Cellules de 0,35·marge au lieu de 0,5·marge (moins de candidats par atome) | long : `t_neigh` +68 %, `t_total` +12,7 % | trop de cellules et d'appels à `prepare` ; liste aussi réordonnée, `t_force` +3 % |
| Options libres : inline, LTO, PGO, clang, clang+LTO | groupe : neutre à +1,8 % ; long : neutre à +2,1 % | aucune ne bat les options du groupe sur la version livrée |

## 8. Doutes et risques

- **Bruit de mesure** : séries finales calmes (CV 0,04-0,5 %). Une exécution
  isolée de la version reçue à 11,88 s dans la série `recu_vs_origine` ; la
  médiane n'en dépend pas.
- **Variante tolérante** : approuvée à 1e-2 sur ≤ 200 pas et physiquement sur
  2 000 pas (32 000 atomes), pas testée à 4 M d'atomes sur des milliers de pas.
  Marge de non-régression : écart max 5,0e-3 contre 1e-2 autorisé.
- **`tiny` = σ²·2⁻⁶⁴** (hérité) : sûr tant que les paires réelles ont
  r > 2⁻³² σ.
- **Contrat `f` nul à l'entrée de `computeForces`** (hérité) : tenu par trois
  chemins de `main.cpp` ; fragile à toute évolution.
- **Portabilité** : chemin scalaire testé par `-march=x86-64` (34 cas, 0
  instruction `ymm`) ; pas de machine ARM disponible.
- **Mémoire** : 1 080 Mo contre 971 Mo à l'origine (+11,3 %), dû au tour 1
  (Vec3 de 32 octets, complément des listes) ; inchangé ce tour.
- **Modèle MAQAO** Raptor Lake sur un Arrow Lake : cycles et ports indicatifs ;
  CQA sous-estime la boucle de forces (12,7 contre 19-20 mesurés).

## 9. Outils

- Script de non-régression : `docs/scripts/nonreg.py`, repris tel quel du tour 1
  (aucune modification ; il couvre déjà cas du groupe et long, `valider.sh`,
  boîte non cubique, petites boîtes, fichiers de `outils/entrees/`, compilation
  portable `-march=x86-64` et l'interface). Lancer :
  `python3 docs/scripts/nonreg.py` (strict, 34 cas) et
  `python3 docs/scripts/nonreg.py --extra=-DSOSIE_ELAGUE` (tolérante, 34 cas) ;
  sortie non nulle en cas d'échec. `--rapide` enlève les deux cas à 4 M d'atomes.
- Mesure : `outils/mesurer.sh docs/mesures/series.csv <série> <cas> 5 nom=binaire …`
  (CPU 6). Statistiques : `outils/stats_serie.py`.
- MAQAO : `outils/oneview.sh <dossier> <binaire>` puis
  `python3 docs/scripts/extraire_maqao.py <dossier> docs/maqao/<version> 8`.
- Phase D : `python3 docs/scripts/phase_d.py --versions origine` (ou `finale`).
- Graphique : `python3 docs/scripts/graphique.py` →
  `docs/graphique_versions.png` et `docs/mesures/graphique_versions.csv`.
- Compteurs et contrôle physique : `docs/perf/`, `docs/phys_controle.txt`.
