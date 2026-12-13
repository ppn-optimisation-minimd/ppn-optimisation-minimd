# Fiche de relais — tour 3

## 1. Version livrée

- Commit livré (sortie de `git rev-parse HEAD` dans `code/`) :
  `f646c8ca0cc1c44ad2d53b5e57f53181a23fe2c4`
- En une phrase, ce qui a changé pendant ce tour : la seule modification est le
  retrait de la variante tolérante `-DSOSIE_ELAGUE` (reçue du tour 2, hors spec :
  elle échouait la non-régression tolérante sur 4 cas, écart max 3,2e-01) ; le
  chemin par défaut est inchangé (sorties bit-identiques), et aucune nouvelle
  optimisation stricte n'a été trouvée rentable — la boucle de forces est à sa
  limite structurelle (19,1 cycles par groupe de 4 paires mesurés contre 12,67
  selon CQA ; l'écart est mémoire, pas ports).
- Mesure finale (même série, CPU 6, médianes, 5 exécutions alternées, options du
  groupe) : série `finale_tour3` (cas groupe et cas long) de
  `docs/mesures/series.csv`.

| Version | Cas du groupe `t_total` | Cas long `t_total` |
|---|---|---|
| `origine` | 8,097 s (± 0,027) | 36,154 s (± 0,112) |
| reçue (`recu`, fin du tour 2) | 3,635 s (± 0,017) | 11,093 s (± 0,033) |
| livrée | 3,626 s (± 0,010) | 11,113 s (± 0,018) |

Livrée contre origine : −55,2 % (×2,23) groupe, −69,3 % (×3,25) long. Livrée
contre reçue : −0,2 % (groupe) et +0,2 % (long), non concluant, conforme (le
retrait ne touche pas le chemin par défaut).

## 2. Optimisations retenues pendant ce tour

Aucune optimisation stricte n'a été retenue : toutes les pistes de la boucle de
forces (65 % du temps) ont été testées et sont sans gain ou négatives
(`docs/JOURNAL.md`, phase C). Le seul commit du tour est une correction :

| Commit (abrégé) | Catégorie | Ce qui change | Gain mesuré (`t_total`, cas du groupe) | Indice (métrique MAQAO et valeur, ou autre moyen) |
|---|---|---|---|---|
| `f646c8c` | correction | retrait du `#ifdef SOSIE_ELAGUE` (variante tolérante hors spec) ; chemin par défaut inchangé | −0,2 % n. c. (long +0,2 % n. c.) | non-régression tolérante : 4 échecs (2,4e-2, 3,2e-1, 4,0e-2, 8,1e-2), identiques à `precedent/VERIF.md` §7 ; aucune peau (0,8/0,9/0,95) ne passe les 40 cas |

## 3. Variantes tolérantes

Aucune. La variante reçue (`-DSOSIE_ELAGUE`) a été retirée : elle échouait la
non-régression tolérante (1e-2) sur 4 des 40 cas, et aucune retente de la peau
(0,9, 0,95) ne passe tous les cas avec un gain mesurable (le cas
`noncub_a10_14107` échoue encore à 7,1e-02 à 0,95).

## 4. Verdict sur le travail reçu

Détail et preuves : `docs/CRITIQUE.md`. Les 13 commits du tour 1 sont déjà
critiqués dans `precedent/docs/CRITIQUE.md` (tous gardés, un gain nul signalé :
c03) et ont été revalidés par ma non-régression stricte (40/40) et ma mesure
globale (reçue vs origine). Les 3 commits du tour 2 :

| Commit reçu | Verdict (gardée, modifiée, retirée) | Preuve (mesure, test, métrique MAQAO, fichier et lignes) |
|---|---|---|
| `f7a0ca1` boucle de forces imbriquée, `f[i]` en registre | gardée | `precedent/VERIF.md` §4 : −3,7 % seul, −4,0 % à son rang (annoncé −3,9 %) ; nonreg stricte écart 0 ; mécanisme vérifié au désassembleur (3 uops + 1 dépendance mémoire retirés par groupe) |
| `0a4345c` `-DSOSIE_ELAGUE` (peau à 80 %) | retirée | nonreg tolérante : 4 échecs (2,4e-2, 3,2e-1, 4,0e-2, 8,1e-2), identiques à `VERIF.md` §7 ; gain non concluant (`VERIF.md` §4 : +0,1 % n. c.) ; retirée en `f646c8c` |
| `6c03383` relecture (commentaire, README) | gardée | sans effet sur les calculs (nonreg écart 0 ; `VERIF.md` §4 +0,1 % n. c.) |

## 5. Où passe le temps dans la version livrée

ONE-View sur le cas long (extraits `docs/maqao/recu/`, version reçue ; la
livrée est identique sur le chemin par défaut) :

| Boucle MAQAO | Code | Part du temps | CQA |
|---|---|---|---|
| 22 | `interiorPairs` (`force.cpp:148-165`) | 65,4 % | 12,67 cycles pour 4 paires ; « FP multiply/FMA » ; 11 mélanges port unique ; **mesuré 19,1 cycles/groupe** (39,5 M groupes × 60 évals, `t_force` 8,588 s) |
| 42 | `findAmong` AVX2 (`neighbor.cpp:185-203`) | 7,9 % | 7,5 cycles pour 4 candidats ; « aucun goulet » ; ~150 candidats/atome pour ~38 retenus |
| 14 | intégration (`main.cpp:48`, `vec3.hpp:15`) | 7,1 % | 8 cycles ; 100 % vectorisée ; ~62 Go/s (limite bande passante) |
| 20 | `boundaryPairs` (`force.cpp:205-215`) | 3,4 % | 18,5 cycles ; lectures des faces opposées hors cache |
| 25 | `interiorPairs` pas affichés | 2,7 % | 16,0 cycles |

Par fonction : `computeForces` ≈ 70 %, `NeighborList::build` ≈ 16 %,
`main` (intégration) ≈ 7 %. Compteurs (`perf stat`, 2 pas) : 1,22 défauts L1 par
groupe, 8,4 M défauts LLC ; micro-mesure : `vdivpd` 0,71 cycle (le diviseur n'est
pas le goulet). Diagnostic : la fenêtre de travail (27 cellules ≈ 400 Ko pour
`x`+`f`) déborde la L1 (48 Ko) ; c'est un goulot structurel de la formulation en
paires d'atome avec accumulation dans `f`.

## 6. Pistes ouvertes

Classées par gain attendu (sur `t_total`, options du groupe) :

| # | Piste | Gain attendu | Confiance | Déjà tenté |
|---|---|---|---|---|
| 1 | **Boucle de forces : formulation cell-pair** (parcours par paires de cellules, accumulation dans un tampon local, fenêtre 2 cellules ≈ 16 Ko dans la L1 ; ou liste complète) | −10 à −20 % (t_force −30 %) | moyenne | rien (les tentatives incrémentales — prefetch, hoist — ont échoué, voir §7) ; chantier important, changement d'ordre d'accumulation → non-régression complète requise |
| 2 | **`findAmong` : découpage sphérique par atome** des rangées de cellules hors de portée | −1 à −3 % (t_neigh −8 à −20 %) | faible | tour 2 : cellules à 0,35·marge (+68 % t_neigh) ; it04 fusion repliement/tri (n. c.) |
| 3 | **Réduire le scalaire entier de la boucle 22** (indices en décalage d'octets) | −0,5 à −1 % | faible | rien (CQA 1,06×) |
| 4 | **Intégration : vitesses en simple précision** (tolérante) | −0,5 à −1,5 % | faible | rien (62 Go/s, limité bande passante) |
| 5 | **`std::fill` de `f` vectorisé + préparation des rangées** (boucles 48/44) | −0,5 à −1 % | faible | rien (2,3 % cumulés, code fragile) |

## 7. Pistes essayées et abandonnées

Pour ne pas les refaire (détail et mesures dans `docs/JOURNAL.md`) :

| Piste | Mesure obtenue | Raison de l'abandon |
|---|---|---|
| prefetch logiciel de `f[j]` en tête de groupe (stricte, bit-identique) | `t_force` −2,1 %, `t_total` −1,5 % (concluant, régression) | le prefetch ajoute des uops de chargement sans aménager la fenêtre L1 |
| hoist des lectures `f[j]` en tête de groupe (stricte, bit-identique) | `t_force` −2,0 %, `t_total` −1,6 % (concluant, régression) | le compilateur hoïste 3 constantes vers la pile (FMAs à opérande mémoire) : l'avantage du temps d'avance est mangé |
| sauter les groupes entièrement hors coupure (stricte) | calibration : 1,40 % des groupes hors coupure (liquide) → ~0,5 % de la boucle | sous le bruit sans réordonnancement de la liste ; réordonner coûte +30-60 % de `t_neigh` ou +250 Mo |
| diviseur Newton-Raphson (stricte) | micro-mesure : `vdivpd` 0,71 cycle, `vrcpps` 0,35 | le diviseur n'est pas le goulet (CQA le surévalue à 8 cycles) |
| noyau de forces en simple précision (tolérante) | — | pas de réduction du nombre de FMA (le facteur reste en double pour la précision) ; hors spec sans gain démontré |
| retente de la peau d'élagage (0,9, 0,95) | `noncub_a10_14107` échoue encore à 7,1e-02 à 0,95 | aucune peau ne passe les 40 cas avec un gain mesurable |
| écriture directe de `neighbors` (sans `insert`/memcpy par atome) | — | infeasible en mémoire : la capacité exacte n'est connue qu'après `findAmong` ; réserver le pire cas gonfle la mémoire ~5× |
| options libres (inline, LTO, PGO, clang, clang+LTO) | groupe : neutre à +2,1 % sur la livrée (le groupe reste le meilleur) | aucune ne bat les options du groupe (phase D, `docs/phase_D.md`) |

## 8. Doutes et risques

- **Boucle de forces** : 19,1 cycles/groupe mesurés contre 12,67 CQA ; l'écart
  de 6,4 cycles est mémoire (1,22 défauts L1/groupe, fenêtre 400 Ko > L1 48 Ko).
  Les tentatives incrémentales ont échoué ; seul un changement structurel
  (cell-pair) peut le réduire, et c'est un chantier à part entière.
- **Bruit de mesure** : CV 0,16-0,46 % sur les séries finales ; le seuil de
  « concluant » est ~0,3-0,5 % (le matin, CV 0,8-1,2 % → seuil ~2,5 %).
- **Mémoire** : 1 080 Mo contre 971 Mo à l'origine (+11,3 %), hérité du tour 1
  (Vec3 de 32 octets, complément des listes) ; inchangé ce tour.
- **`tiny` = σ²·2⁻⁶⁴** (hérité) : sûr tant que les paires réelles ont
  r > 2⁻³² σ.
- **Contrat `f` nul à l'entrée de `computeForces`** (hérité) : tenu par trois
  chemins de `main.cpp` ; fragile à toute évolution.
- **Portabilité** : chemin scalaire testé par `-march=x86-64` (40 cas, 0
  instruction `ymm`) ; pas de machine ARM disponible.
- **Modèle MAQAO** Raptor Lake sur un processeur plus récent : cycles et ports
  indicatifs ; CQA sous-estime la boucle de forces (12,67 contre 19,1 mesurés).
- **Non-régression** : 40 cas (script complété de 6 cas de `VERIF.md`) ; aucune
  variante tolérante livrée, donc pas de contrôle physique requis ce tour.

## 9. Outils

- Script de non-régression : `docs/scripts/nonreg.py` (40 cas : groupe, long,
  `valider.sh`, boîte non cubique, petites boîtes, fichiers de
  `outils/entrees/`, compilation portable `-march=x86-64`, interface). Lancer :
  `python3 docs/scripts/nonreg.py` (strict) ; sortie non nulle en cas d'échec.
  `--rapide` enlève les deux cas à 4 M d'atomes.
- Mesure : `outils/mesurer.sh docs/mesures/series.csv <série> <cas> 5 nom=binaire …`
  (CPU 6, une chauffe puis exécutions alternées). Statistiques :
  `python3 outils/stats_serie.py docs/mesures/series.csv --serie <s> --cas <c>`.
- MAQAO : `outils/oneview.sh <dossier> <binaire>` puis
  `python3 docs/scripts/extraire_maqao.py <dossier> docs/maqao/<version> 8`.
- Phase D : `python3 docs/scripts/phase_d.py --versions origine,finale`
  (construit 6 variantes × 2 versions dans `travail/bin/D_*`).
- Graphique : `python3 docs/scripts/graphique.py` →
  `docs/graphique_versions.png` et `docs/mesures/graphique_versions.csv`.
- Compteurs : `perf stat` / `perf report` sur les binaires de `travail/bin/`.
