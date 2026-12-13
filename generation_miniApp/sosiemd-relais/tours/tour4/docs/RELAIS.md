# Fiche de relais

*Tour 4. Détails : `docs/JOURNAL.md` (itérations), `docs/CRITIQUE.md` (travail
reçu), `docs/analyse.md` (phase B, figée), `docs/phase_D.md` (options libres),
`docs/RAPPORT.md`.*

## 1. Version livrée

- Commit livré (sortie de `git rev-parse HEAD` dans `code/`) : `c96b7de3b97c1b44fcf7478f8e3b4f3460be5daa`
- En une phrase, ce qui a changé pendant ce tour : l'intégration est faite
  atome par atome dans la boucle de forces (voisins j > i), la boucle de forces
  accumule la force sur i en colonnes et a une chaîne de dépendances plus
  courte, et la construction de liste ne recalcule plus le demi-voisinage des
  cellules intérieures ; résultats identiques à l'affichage.
- Mesure finale (même série `finale_tour4`, CPU 6, médianes, 7 exécutions
  alternées par version, options du groupe) :

| Version | Cas du groupe `t_total` | Cas long `t_total` |
|---|---|---|
| `origine` | 8,081 s (± 0,039) | 35,976 s (± 0,020) |
| reçue (`f646c8c`) | 3,672 s (± 0,094) | 11,107 s (± 0,030) |
| livrée (`c96b7de`) | 3,275 s (± 0,083) : −10,8 % / reçue, −59,5 % / origine | 9,857 s (± 0,025) : −11,3 % / reçue, −72,6 % / origine |

## 2. Optimisations retenues pendant ce tour

Gains mesurés contre la version précédente, dans la série de l'itération
(`docs/mesures/series.csv`, nom de série entre crochets), 5 exécutions
alternées (8 pour it4), médianes.

| Commit (abrégé) | Catégorie | Ce qui change | Gain mesuré (`t_total`, cas du groupe) | Indice (métrique MAQAO et valeur, ou autre moyen) |
|---|---|---|---|---|
| `6abd3cc` | correction | README : retrait du paragraphe sur `-DSOSIE_ELAGUE`, variante retirée au tour 3 | sans objet (documentation) | lecture : `README.md:108-113` reçu |
| `80bd5a6` | stricte | intégration (fin du pas + début du suivant) faite atome par atome dans la boucle de forces, paires de bord calculées d'abord | −5,2 % (3,629 → 3,441 s) ; long −5,5 % [it2_integration] | boucle 14 (intégration) 6,9 % du temps, CQA 8 cycles « store-bound » ; lecture du code : voisins j > i dans la liste intérieure |
| `6e519ae` | stricte | force sur i accumulée en colonnes (3 fma par groupe au lieu de 6 opérations), réduite une fois par atome | −2,3 % n.c. (3,540 → 3,459 s) ; long −3,4 % concluant [it3_it4] | désassemblage de la boucle 22 (CQA 12,67 cycles) ; banc −3,9 % |
| `7430048` | stricte | facteur (c1 q − c2) × w⁴, w⁴ = w² × w² en parallèle de q : chaîne après la division de 5 à 4 opérations | −1,4 % n.c. (3,330 → 3,282 s) ; long −1,1 % n.c. ; plus rapide dans 15 tours appariés sur 16 [it4_bis] | banc −2,5 % (7/7) ; coût de la boucle sensible à la longueur des chaînes (analyse.md §2.1) |
| `cde8cd7` | stricte | construction : rangées du demi-voisinage des cellules intérieures précalculées (pas de `halfStencil`), indices écrits par stores AVX2 | −1,2 % n.c. (3,288 → 3,249 s), t_neigh −8,1 % concluant ; long −2,0 % concluant [it5_cellules] | boucles 45–47 (`halfStencil`) 0,33 s et 42–43 (`prepare`, boucle 43 non vectorisée, CQA 8,5) 0,18 s : 4,4 % du temps |
| `c96b7de` | correction | README et deux commentaires de `force.cpp` mis à jour (aucun changement de code ; binaire identique) | sans objet | relecture finale |

## 3. Variantes tolérantes

Aucune. (La seule piste tolérante étudiée, le noyau en simple précision, a été
jugée de faible intérêt sans mesure : `analyse.md`, piste 5 ; voir section 6.)

| Option de compilation | Ce qu'elle approxime | Écart max sur T, U, P (non-régression) | Contrôle physique sur 2 000 pas (moyennes, dérive) | Gain mesuré |
|---|---|---|---|---|
| aucune | | | | |

## 4. Verdict sur le travail reçu

Preuves détaillées dans `CRITIQUE.md` (légende : [V1] gains du tour 1 dans
`precedent/tours/tour1/VERIF.md`, [S:nom] série de ce tour, [NR]
non-régression, [P] compteur `perf`).

| Commit reçu | Verdict (gardée, modifiée, retirée) | Preuve (mesure, test, métrique MAQAO, fichier et lignes) |
|---|---|---|
| `9d3ac3c` | gardée | [V1] −4,2 % ; [P] 0,68 erreur de prédiction par atome (sortie de boucle) |
| `90056f0` | gardée | [V1] −33,0 % ; [NR] écart 0 |
| `c29534e` | gardée, gain nul | [S:K_sans_c03] retirée : +0,2 % n.c. |
| `60a1882` | gardée | [V1] −3,0 % ; son mécanisme (boucle unique) a été remplacé par `f7a0ca1` |
| `f3b7a53` | gardée | [V1] −2,4 % |
| `ec341af` | gardée | [V1] −2,6 % |
| `8657493` | gardée | [V1] −2,3 % |
| `31f576e` | gardée | [V1] −2,0 % |
| `bfdc6c3` | gardée | [V1] −4,2 % |
| `747dd76` | gardée | [V1] −9,4 % |
| `f2d9598` | gardée, explication fausse | [V1] −4,0 % ; « limitée par les FMA » : [P] ports mul/FMA occupés à 43 % |
| `9a503a9` | gardée | [V1] −1,1 % |
| `414d60d` | gardée | sans effet sur le temps (relecture) |
| `f7a0ca1` | gardée | [V2] −3,7 / −4,0 % |
| `0a4345c` | retirée (par le tour 3, à raison) | [NR] 4 échecs reproduits avec `-DSOSIE_ELAGUE`, jusqu'à 3,2e−1 relatif sur P |
| `6c03383` | gardée | sans effet sur le temps |
| `f646c8c` | gardée, complétée (`6abd3cc`) | `README.md:108-113` décrivait encore la variante retirée |

Démarche du tour 3 : quatre chiffres de son analyse sont faux (fenêtre de
400 Ko au lieu de 9,3 Ko par cellule / ≈ 230 Ko de distance de réutilisation ;
1,22 défaut L1 par groupe au lieu de 0,49 ; « mémoire » alors que memory
bound = 8,2 % et core bound = 42 % ; `vdivpd` 0,71 cycle au lieu de 3,57 de
débit et 10 de latence) ; sa piste principale (paires de cellules) repose
dessus (`CRITIQUE.md` §4).

## 5. Où passe le temps dans la version livrée

ONE-View `-R1` sur la version livrée (it5 = `cde8cd7`, binaire identique à
`c96b7de`), cas long, une exécution (11,3 s profilées) ;
`docs/maqao/it5/`.

| Boucle (fonction) | Part | Temps | CQA (cycles par itération) | Ce que dit CQA | Mesuré ailleurs |
|---|---|---|---|---|---|
| 23 : paires intérieures, groupe de 4 (`computeForcesAndAdvance`) | 60,8 % | 6,87 s | 11,67 | vectorisée (gain ×1,01 si totalement), « limitée par mul/FMA » | 17,8 cycles par groupe au banc, intégration et paires de bord comprises (3,42 ns à 5,20 GHz ; `recu`, forces seules : 18,4 cycles) ; aucun port saturé (mul/FMA ≈ 43 % sur `recu`) |
| 22 : boucle externe par atome (intégration, réduction de la force sur i) | 11,3 % | 1,28 s | 6,00 | « plusieurs chemins » | échantillons accumulés à la fin de chaque atome, en attente de la chaîne du dernier groupe (supposé) ; sortie de boucle mal prédite 0,68 fois par atome ([P], sur `recu`) |
| 41 : `findAmong` (construction) | 8,5 % | 0,97 s | 7,50 | vectorisée, pas de goulet | 7,5 cycles par 4 candidats mesurés sur `recu` : au débit CQA |
| 24 : paires de bord (`computeForcesAndAdvance`) | 4,0 % | 0,46 s | 18,33 | pas de goulet | ≈ 60 cycles par groupe (1,8 % des paires) ; pas une chaîne sur f[i] (essai b3) ; défauts de cache supposés |
| 20 : paires intérieures avec sommes (pas affichés) | 2,9 % | 0,33 s | 15,00 | « limitée par mul/FMA » | — |
| 48 : rangées de `prepareInner` (construction) | 2,1 % | 0,24 s | 10,17 | — | — |

Fonctions : `computeForcesAndAdvance` 76,1 %, `NeighborList::build` 15,8 %,
`computeForcesAndSums` ≈ 3 %, `createSystem` ≈ 1 % (hors t_total).

## 6. Pistes ouvertes

| Piste | Gain attendu | Confiance | Déjà tenté |
|---|---|---|---|
| Boucle de forces en groupes de paires de cellules ou « clusters » 4×4 (style nbnxm) : moins de transpositions, de diffusions et de lectures par paire, au prix de paires au-delà de la coupure | inconnu, potentiellement > 10 % sur t_force | faible (refonte de la liste et du noyau) | non |
| Pipeline logiciel de la boucle de forces (facteur du groupe g+1 calculé pendant la mise à jour des f[j] du groupe g) | −1 % environ | moyenne | −1,5 % au banc sur `recu` (phase B, `travail/exp/sp`) ; non refait après it4 |
| Paires de bord : atomes fantômes contigus (copie des positions des atomes de bord), pour éviter les accès dispersés à x[j] et f[j] de la face opposée | ≤ 2 % (la boucle 24 fait 4 %) | faible : la cause (défauts de cache) est supposée, non mesurée | essai b3 (somme par atome i) : 0 % |
| Construction : écrire la liste directement dans `neighbors` (sans `found` + `insert` + `resize`) | ≤ 1,3 % | moyenne | non |
| Construction : élagage par atome des rangées et des cellules du demi-voisinage dans `findAmong` | ≈ 0 (≈ 15 % de candidats en moins, mais listes par atome au lieu de par cellule) | faible | estimation seulement (`analyse.md`, piste 6) |
| Noyau en simple précision (variante tolérante) | −3 à −5 % au mieux (≈ 10 % d'µops vectorielles en moins, la mise à jour de f[j] reste en double) | faible | estimation seulement (`analyse.md`, piste 5) |

## 7. Pistes essayées et abandonnées

| Piste | Mesure | Raison |
|---|---|---|
| E1 : somme côté i calculée avant les mises à jour de f[j] | banc +1 à +5 % | plus lent |
| E3 : indices pré-multipliés par 4 (adressage `base + 8 j`, sans `shl` ni `add`) | banc 0 % contre E2 | 8 µops scalaires de moins sans effet : la boucle n'est pas limitée par les µops scalaires |
| E5 : r² en arbre ((dx² + tiny) + (dy² + dz²)) | banc −0,4 % n.c. contre E2 ; avec w⁴ (E6) = w⁴ seul | une µop de plus pour 2 cycles de latence : rien de mesurable |
| b3 : paires de bord, une seule mise à jour de f[i] par groupe de 4 paires du même atome | banc 3,621 contre 3,613 ns/groupe | hypothèse (chaîne mémoire sur f[i]) réfutée |
| Options de compilation libres (inline, LTO, PGO, clang, clang+LTO) sur la version finale | groupe : −0,3 à +1,8 %, tous n.c. (`phase_D.md`) | aucun gain ; les options du groupe suffisent |
| 4K aliasing entre écritures f[j] et lectures x[j'] (phase B) | `ld_blocks.address_alias` 0,2 M par évaluation | négligeable |
| Paires de cellules (piste du tour 3) | non tenté | prémisse fausse (fenêtre de travail de 9,3 Ko, pas 400 Ko ; `CRITIQUE.md` §4) |

## 8. Doutes et risques

- Bruit de mesure : il a varié pendant la session (CV de `recu` de 0,1–0,2 %
  au début, 1–3 % au milieu, de nouveau 0,3 % sur le cas long de la série
  finale ; `origine` reste à 0,05–0,5 %). Cause inconnue (supposée : activité
  hors de la session ; la fréquence du CPU 6 sous charge est aussi passée
  d'≈ 5,5 à 5,2 GHz). Dans leurs séries d'itération, it3 (groupe), it4 (les
  deux cas) et it5 (groupe) étaient « non concluants » ; dans la série finale,
  les quatre étapes sont concluantes sur le cas long (it4 : −1,2 %, seuil
  0,5 %), aucune prise seule sur le cas du groupe (CV 2–3 %), mais le total y
  est concluant (−10,8 %, seuil 5,1 %).
- Le cas du groupe (20 pas) est court et bruité : préférer le cas long pour
  juger un gain de 1 à 2 %.
- La propriété « j > i dans la liste intérieure » (`neighbor.hpp`) est ce qui
  rend l'intégration dans la boucle de forces correcte. Toute modification de
  la construction (ordre des cellules, demi-voisinage, paires d'image) doit la
  préserver ; la non-régression la teste indirectement (cas K = 1 et 3,
  boîtes non cubiques et petites), pas directement.
- Le chemin rapide des cellules intérieures (`isInner`, `innerRows`) doit
  produire exactement les intervalles de `halfStencil` ; vérifié par
  non-régression (listes identiques, écart 0), pas par un test unitaire.
- L'explication du coût de la boucle de forces (≈ 18 cycles par groupe pour
  ≈ 8,5 cycles de charge par paire de ports) reste une hypothèse : fenêtre
  d'ordonnancement remplie par des chaînes longues. Les essais E3/E4 vont dans
  ce sens (les µops scalaires ne comptent pas, la latence compte), sans le
  démontrer.
- La cause du coût des paires de bord (≈ 60 cycles par groupe) n'est pas
  mesurée.

## 9. Outils

- Non-régression : `docs/scripts/nonreg.py` (copie complétée du script du
  tour 3). `python3 docs/scripts/nonreg.py -j 6` (complet), `--rapide`,
  `--code DIR` (arbre source hors dépôt), `--extra=-D…` (une variante),
  `--toutes` (stricte puis chaque variante de `VARIANTES_TOLERANTES`, vide
  aujourd'hui). 44 cas : groupe, long, cas de `valider.sh`, non cubiques, petites
  boîtes (s = 1 à 4), fichiers de `outils/entrees/`, intervalles K = 1 et 3 avec
  affichage tous les 0 et 7 pas (`docs/entrees/in.k1_t0`, `in.k3_t7`), chemin
  portable compilé avec `-march=x86-64` (5 cas), erreurs et codes de retour.
  Compare à `origine` construite avec les mêmes options ; code de retour non
  nul en cas d'échec.
- Mesure : `outils/mesurer.sh docs/mesures/series.csv <série> <cas> <n> nom=binaire …`
  (alternée, CPU 6 ; journaux de ce tour dans `docs/mesures/journaux/`) ; statistiques : `python3 outils/stats_serie.py
  docs/mesures/series.csv --serie <série> --cas groupe|long`.
- MAQAO : `outils/oneview.sh travail/maqao/ov_<v> travail/bin/<v>` puis
  `python3 docs/scripts/extraire_maqao.py travail/maqao/ov_<v> docs/maqao/<v> 8`
  (fonctions, boucles, métriques globales, CQA des 8 premières boucles en texte).
  Extraits gardés : `docs/maqao/{recu,it2,it3,it4,it5}/`.
- Banc de la boucle de forces : `docs/scripts/banc/` (`banc.cpp`, `Makefile`, copie de `travail/banc/` ;
  `make -B SRC=<arbre>/src OUT=banc_x CXXFLAGS="<options du groupe> -DBANC_AVANCE"`,
  puis `taskset -c 6 ./banc_x 100 2 10` : ns par groupe de 4 paires ; argument
  `s` pour la variante avec sommes). Le construire hors de `docs/` (par
  exemple dans `travail/banc/`).
- Phase D : `python3 docs/scripts/phase_d.py --versions origine,recu,finale`
  (binaires `travail/bin/D_<version>_<options>`).
- Graphique : `python3 docs/scripts/graphique.py --serie finale_tour4`
  (`docs/graphique_versions.png`, données `docs/mesures/graphique_versions.csv`).
- Géométrie de la liste (cellules, candidats, distances de réutilisation) :
  `python3 docs/scripts/geometrie.py`.
