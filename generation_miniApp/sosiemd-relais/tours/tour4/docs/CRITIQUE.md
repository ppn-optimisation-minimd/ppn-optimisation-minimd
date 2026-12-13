# Critique du travail reçu (tour 4)

Objet : les 17 commits entre `origine` (`02f9ea4`) et `recu` (`f646c8c`) —
13 du tour 1, 3 du tour 2, 1 du tour 3 — puis la démarche, surtout celle du
tour 3 dont la fiche de relais oriente la suite.

Nature des preuves (chacune est citée là où elle sert) :

- **[V1] [V2] [V3]** : rapports de vérification indépendante des tours 1, 2, 3
  (`precedent/tours/tour1/VERIF.md`, `precedent/tours/tour2/VERIF.md`,
  `precedent/VERIF.md`), §4 « seul / à son rang / retiré ».
- **[NR]** : ma non-régression (`docs/scripts/nonreg.py`, 40 cas puis 44 avec
  les cas ajoutés ce tour) ; sorties dans `travail/`.
- **[S:nom]** : mes séries de mesures (`docs/mesures/series.csv`, CPU 6,
  5 exécutions alternées, médianes).
- **[P]** : compteurs `perf stat` sur un banc d'essai de la boucle de forces
  (`travail/banc/banc.cpp`, hors dépôt) : il construit le cas du groupe
  (4 M d'atomes), fait 20 pas de dynamique pour atteindre l'état liquide du cas
  long, refait la liste puis appelle `computeForces` N fois. Les compteurs
  d'une exécution N = 0 sont soustraits de ceux d'une exécution N = 20 : la
  différence ne contient que les 20 évaluations de forces (et 20 remises à zéro
  de `f`). Binaire construit depuis l'étiquette `recu`, options du groupe,
  CPU 6. Commande type :
  `taskset -c 6 perf stat -x, -e cpu_core/cycles/,… ./banc_recu 100 20 {0,20}`.
- **[M]** : ONE-View sur la version reçue, cas long (`docs/maqao/recu/`).
- **[µ]** : micro-mesures (`travail/micro/div.c`, `divlat.c`).
- **[C]** : lecture du code (fichier:lignes, au commit `recu` sauf mention).

## 0. La version reçue est-elle saine ?

- [NR] catégorie stricte, 40 cas : **réussie, écart 0 à l'affichage** sur tous
  les cas (`travail/nonreg_recu_strict.txt`), chemin portable compris
  (0 instruction `ymm` dans le binaire `-march=x86-64`).
- [S:R_recu_origine] : groupe 8,089 → **3,635 s** (−55,1 %, ×2,23 ; CV 0,40 et
  0,21 %) ; long 36,125 → **11,113 s** (−69,2 %, ×3,25 ; CV 0,28 et 0,11 %).
  Concorde avec [V3] §3 (3,634 s et 11,083 s) à 0,3 % près.
- Le gain global annoncé est donc confirmé, et le chemin par défaut est strict.

## 1. Les 13 commits du tour 1

Gains sur `t_total`, cas du groupe, d'après [V1] §4 (« seul », « à son rang »,
« retiré » ; n. m. = non mesurable, conflit de `git revert`/`cherry-pick`).

| Commit | Sujet | Gain [V1] (seul / rang / retiré) | Exactitude | Explication | Verdict |
|---|---|---|---|---|---|
| `9d3ac3c` | force sans branchement (`keepIf`) | −4,7 / −4,2 / n. m. (long −36,9 % annoncé) | juste ; une paire à distance nulle est ignorée au lieu de donner une force infinie (README, « Limites ») : comportement différent de l'origine seulement pour deux atomes confondus, cas inatteignable depuis un réseau cfc | confirmée : il reste 0,68 erreur de prédiction par atome dans la boucle de forces [P] (sortie de la boucle interne), au lieu d'environ 0,29 × 39 ≈ 11 pour un saut sur la coupure | **garder** |
| `90056f0` | noyau AVX2, `Vec3` de 32 octets | −36,4 / −33,0 / n. m. | juste [NR] ; mémoire +11,3 % [S:R_recu_origine] | juste | **garder** |
| `c29534e` | opérateurs de `Vec3` sur 4 composantes | n. m. / −0,3 n. c. / −0,0 n. c. (annoncé −1,1 %) | juste ([NR] 42 cas sans lui aussi) | le gain annoncé n'existe pas : [S:K_sans_c03], la version reçue **sans** ce commit fait 3,618 s contre 3,625 s (+0,2 %, non concluant, seuil 0,8 %) ; MAQAO montrait un ratio de vectorisation passé à 100 %, sans effet sur le temps | **garder** (aucun gain, aucun coût ; un exemple de métrique MAQAO améliorée sans gain de temps) |
| `60a1882` | listes complétées à un multiple de 4, boucle unique | n. m. / −3,0 / n. m. | juste, petites boîtes comprises [NR] | le mécanisme annoncé (plus d'erreur de prédiction en fin de liste) **n'existe plus** dans la version reçue : `f7a0ca1` (tour 2) a rétabli une boucle interne par atome (`force.cpp:145-172`), dont la sortie coûte 0,68 erreur de prédiction par atome [P]. Le complément à un multiple de 4 reste indispensable (groupes de 4 sans reste) | **garder** (le complément) |
| `f3b7a53` | candidats préparés par cellule | n. m. / −2,4 / n. m. | juste (même liste, même ordre) | juste | **garder** |
| `ec341af` | `findAmong` en AVX2 | n. m. / −2,6 / n. m. | juste ; lecture jusqu'à `candidates[size + 2]` garantie par `neighbor.cpp:270` | juste | **garder** |
| `8657493` | fusion des deux demi-pas | −1,1 / −2,3 / n. m. | juste | juste (trafic mémoire) | **garder** (remplacé par une fusion plus complète en phase C, voir `JOURNAL.md`) |
| `31f576e` | `f` remis à zéro par l'intégration | n. m. / −2,0 / n. m. | juste ; contrat « `f` nul à l'entrée » tenu par 3 chemins de `main.cpp` | juste | **garder** (contrat fragile, documenté dans `force.hpp`) |
| `bfdc6c3` | `prepare` sans `resize`/`iota` | n. m. / −4,2 / −4,8 | juste | juste | **garder** |
| `747dd76` | noyau : différences par voisin, `fnmadd` | n. m. / −9,4 / n. m. | juste | juste (moins de µops) | **garder** |
| `f2d9598` | facteur avec w = σ²/r², `tiny` | n. m. / −4,0 / n. m. | juste ; `tiny` = σ²·2⁻⁶⁴ ne change r² que d'un arrondi au plus pour r² ≥ 10⁻³σ² | gain réel, mais l'explication « boucle limitée par les FMA » est **démentie** sur la version reçue : les ports FMA (V0, V1) ne sont occupés que 43 % du temps (8,7 µops FP par groupe et par port pour 20,4 cycles par groupe, [P] `fp_arith_dispatched.v0/v1`) | **garder** |
| `9a503a9` | paires de bords en AVX2 | n. m. / −1,1 / n. m. | juste (paires de complément (0, 0) sans effet) | juste | **garder** |
| `414d60d` | relecture | n. m. / +0,0 / +0,0 | sans effet | — | **garder** |

## 2. Les 3 commits du tour 2

| Commit | Sujet | Gain [V2] (seul / rang / retiré) | Exactitude | Explication | Verdict |
|---|---|---|---|---|---|
| `f7a0ca1` | boucle imbriquée, `f[i]` en registre | −3,7 / −4,0 / n. m. (annoncé −3,9 %) | juste, même ordre d'accumulation | juste : un chargement et un magasin de `f[i]` par atome au lieu de par groupe ; le prix est une erreur de prédiction de sortie de boucle par atome environ (0,68 mesurée [P], 2,6 % des créneaux d'émission, `topdown-br-mispredict`), plus faible que ce qu'il gagne | **garder** |
| `0a4345c` | `-DSOSIE_ELAGUE`, peau à 80 % | +0,1 n. c. / +0,1 n. c. / −0,0 n. c. | **hors spécification** : je reproduis les 4 échecs à 1e-2 (`travail/nonreg_tour2_elague.txt`, arbre `tour2` + `-DSOSIE_ELAGUE`) : `a10_s16_n300` 2,4e-2, `noncub_a10_14107` 3,2e-1, `petite_a10_s3_n200` 4,0e-2, `petite_a10_s4_n200` 8,1e-2 ; tous sur P, quand P est proche de 0 | approximation systématique (paires manquées), pas un arrondi | **retirée** par le tour 3 : retrait justifié |
| `6c03383` | relecture | n. m. / +0,1 / +0,1 | sans effet | — | **garder** |

## 3. Le commit du tour 3

**`f646c8c` — retrait de `-DSOSIE_ELAGUE`.**

- *Exactitude* : le `#ifdef` est retiré de `main.cpp` ; le chemin par défaut
  n'est pas touché ([V3] §2 : écart 0 ; [NR] 40/40).
- *Gain* : aucun attendu, aucun mesuré ([V3] §4 : +0,0 % / +0,1 %).
- *Justification* : juste, et je la reproduis (§2 ci-dessus).
- **Défaut : le retrait est incomplet.** `README.md:108-113` décrit toujours la
  variante (« Compilée avec `-DSOSIE_ELAGUE`, la liste de voisins n'est
  construite qu'avec 80 % de la peau… écart < 1 % en non-régression »), qui
  n'existe plus et dont l'affirmation « écart < 1 % » est fausse. Un étudiant
  qui lit le README est induit en erreur.
- **Verdict : garder, et compléter** par un commit `[correction]` qui retire le
  paragraphe du README (fait en phase C, voir `JOURNAL.md`).

## 4. La démarche des tours précédents

### Ce qui est solide

- Toutes les optimisations du chemin par défaut sont strictes et le restent sur
  44 cas [NR] ; les gains annoncés sont confirmés par [V1]–[V3] à ±1 point près,
  sauf `c29534e` (gain nul, signalé par le tour 2) et `0a4345c` (hors
  spécification, retirée par le tour 3).
- Les mesures sont reproductibles : mes séries retrouvent les chiffres de [V3]
  à 0,3 % près.
- La non-régression a été complétée au tour 3 par les cas de la vérification
  indépendante, ce qui a permis de détecter l'échec de `0a4345c`.

### Ce qui est faux ou non prouvé dans l'analyse du tour 3

Le tour 3 conclut que la boucle de forces est « à sa limite structurelle »,
que l'écart entre CQA (12,67 cycles par groupe de 4 paires) et la mesure
(19,1) est « mémoire » et que la piste principale est une formulation par
paires de cellules (−10 à −20 % attendus). Quatre des faits sur lesquels repose
cette conclusion sont faux :

1. **La taille de la fenêtre de travail.** `precedent/RELAIS.md` §5 et
   `precedent/docs/analyse.md` §2 : « 27 cellules ≈ 3 300 atomes ≈ 400 Ko pour
   `x`+`f` ». D'après le code [C] (`neighbor.cpp:70-73` : cellules d'au moins
   (rc+rs)/2 ; `neighbor.cpp:46-49` : portée de 2 cellules ;
   `neighbor.cpp:97-113` : demi-voisinage), le cas du groupe a 119 cellules de
   1,411 σ par axe, 2,37 atomes par cellule et un demi-voisinage de **63
   cellules, ≈ 150 candidats, ≈ 9,3 Ko** pour `x`+`f`. Ce qui déborde la L1 est
   la *distance de réutilisation* : un atome est relu par les 13 rangées de
   cellules dont il est voisin, soit ≈ 230 Ko entre deux lectures — ce qui
   tient dans la L2 (3 Mo), pas dans la L1 (48 Ko). (Calcul :
   `python3 docs/scripts/geometrie.py`.)
2. **Le nombre de défauts L1 par groupe.** 1,22 annoncé, obtenu en divisant
   tous les défauts L1 d'une exécution de 2 pas (initialisation, construction
   de liste et intégration comprises) par le nombre de groupes. Mesuré sur les
   seules évaluations de forces [P] : `mem_load_retired.l1_miss` = **0,49 par
   groupe**, dont 0,48 servis par la L2 (`mem_load_retired.l2_hit`) ; la L3 et
   la DRAM servent 0,01 par groupe.
3. **« L'écart est mémoire. »** Les métriques topdown [P] (`perf stat -M
   TopdownL1,TopdownL2,TopdownL3`, comptage commencé après 6 s, soit après
   l'initialisation et la dynamique de chauffe du banc) donnent pour la boucle
   de forces : *backend bound* 50,2 % dont **memory bound 8,2 %** et **core
   bound 42,0 %** ; *retiring* 42,7 % ; *bad speculation* 5,1 %. Le même
   calcul en soustrayant deux exécutions (créneaux bruts) : memory bound
   18,2 %, core bound 34,1 %. La mémoire n'est donc qu'une part minoritaire
   de l'écart. Le tour 1 l'avait d'ailleurs déjà mesuré (sa variante « D6 »,
   `x[j]` toujours en L1 : 0 % de gain, `precedent/tours/tour1/RELAIS.md` §7) ;
   le tour 3 ne l'a pas repris.
4. **Le diviseur à 0,71 cycle.** Mes micro-mesures [µ] avec des opérandes
   réalistes (r² entre 0,8 et 7,8) : débit de **3,57 cycles par `vdivpd` ymm**
   (8 divisions indépendantes par itération, `arith.fpdiv_active` = 100 % des
   cycles) et latence de **10,0 cycles** (chaîne dépendante). La valeur de
   0,71 cycle (5 fois plus) n'est pas reproductible ; le programme qui l'a
   produite n'a pas été conservé. *La conclusion du tour 3 reste juste* : la
   boucle ne fait qu'une division par groupe de 20 cycles, alors que le
   diviseur en accepte une toutes les 3,6 ; `arith.fpdiv_active` = 7,05 cycles
   par groupe [P], soit exactement l'occupation d'une division isolée
   (7 cycles dans `divlat.c`). (La métrique topdown `tma_divider` = 33,5 %
   est cette occupation, pas un temps d'attente : elle exagère le rôle du
   diviseur.)

Conséquences :

- Le gain attendu de la formulation par paires de cellules (−10 à −20 %) est
  estimé sur une prémisse fausse ; avec 8 à 18 % de créneaux *memory bound*,
  une meilleure localité ne peut pas rapporter autant (hypothèse, non
  mesurée). Je ne la reprends pas comme première piste.
- Les deux essais de la phase C du tour 3 (prefetch et chargement anticipé de
  `f[j]`) visaient la même cause supposée (latence mémoire de `f[j]`) ; leurs
  échecs sont cohérents avec le diagnostic ci-dessus. L'arrêt après trois
  échecs consécutifs était donc conforme à la règle, mais les trois essais
  portaient sur une seule hypothèse ; d'autres pistes n'ont pas été tentées :
  - l'**intégration** (7 % du temps, limitée par le débit mémoire, [M] boucle
    14) n'a été examinée que sous l'angle « réduire les octets » ; la lecture
    du code montre qu'elle peut être faite *dans* la boucle de forces (voir
    `analyse.md`, piste 1) ;
  - la **variante simple précision**, piste n° 1 du tour 1, a été écartée sans
    mesure (« pas de réduction du nombre de FMA ») ; or la boucle n'est pas
    limitée par les FMA (point 3 et `f2d9598` ci-dessus).
- Ce qui limite vraiment la boucle n'est identifié par aucun tour : elle émet
  72,9 µops par groupe ([P] `uops_issued.any`), soit 9,1 cycles au débit
  d'allocation de 8 par cycle ; les ports FMA sont à 43 %, le diviseur à 35 %,
  la mémoire à 8-18 % des créneaux. Un pipeline logiciel de la boucle (la tête
  du groupe suivant émise avant la queue du groupe courant, résultats
  identiques au bit) ne gagne que 1,5 % sur le banc (3,71 → 3,66 ns par
  groupe) : la boucle n'est pas non plus limitée simplement par la longueur de
  ses chaînes de dépendance. C'est une question ouverte que je documente dans
  `analyse.md`.

### Autres points

- **Les cycles CQA** (12,67 par groupe) : le tour 3 a raison de dire qu'ils ne
  prédisent pas le temps. Mais l'argument « CQA suppose tout en L1, donc
  l'écart est mémoire » ne tient pas (point 3).
- **Recommandation `-march` de CQA** (« Recompile with march=alderlake ») : le
  binaire est déjà compilé pour `arrowlake-s` ([M] `compilation_flags`) ; le
  conseil vient du modèle Raptor Lake imposé, il est sans objet. Aucun tour ne
  l'a suivi, à juste titre.
- **Documentation dans le code** : `force.cpp:122` et `force.cpp:132` renvoient
  à « docs/JOURNAL.md, tour 1/2 », fichiers qui ne sont pas dans le dépôt. Sans
  conséquence pour le calcul ; à préciser lors de la relecture finale.

## 5. Verdicts

| Commit | Verdict | Preuve principale |
|---|---|---|
| `9d3ac3c` | garder | [V1] −4,2 % ; [P] 0,68 erreur de prédiction par atome |
| `90056f0` | garder | [V1] −33,0 % ; [NR] |
| `c29534e` | garder (gain nul) | [S:K_sans_c03] +0,2 % n. c. sans lui ; [V1] −0,0 % retiré |
| `60a1882` | garder | [V1] −3,0 % ; mécanisme de boucle unique supprimé par `f7a0ca1` |
| `f3b7a53` | garder | [V1] −2,4 % |
| `ec341af` | garder | [V1] −2,6 % |
| `8657493` | garder | [V1] −2,3 % |
| `31f576e` | garder | [V1] −2,0 % |
| `bfdc6c3` | garder | [V1] −4,2 % / −4,8 % retiré |
| `747dd76` | garder | [V1] −9,4 % |
| `f2d9598` | garder (explication à corriger) | [V1] −4,0 % ; [P] ports FMA à 43 % |
| `9a503a9` | garder | [V1] −1,1 % |
| `414d60d` | garder | sans effet |
| `f7a0ca1` | garder | [V2] −3,7 / −4,0 % |
| `0a4345c` | retirée (par le tour 3) | [NR] 4 échecs reproduits, jusqu'à 3,2e-1 |
| `6c03383` | garder | sans effet |
| `f646c8c` | garder, compléter (README) | `README.md:108-113` décrit une variante qui n'existe plus |
