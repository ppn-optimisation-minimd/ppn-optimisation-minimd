# Bilan du relais sosieMD (tours 1 à 4)

Pour les étudiants qui présenteront ce travail. Sources :
- les rapports de vérification indépendante :
  - `precedent/tours/tour1/VERIF.md` et `precedent/tours/tour2/VERIF.md` ;
  - `precedent/VERIF.md` pour le tour 3 ;
  - `precedent/VERIF_dernier_tour.md` pour le tour 4 ;
- les fiches de relais : `precedent/tours/tour{1,2}/RELAIS.md`, `precedent/RELAIS.md` (tour 3), `docs/RELAIS.md` (tour 4) ;
- l'historique `git log origine..HEAD` : 23 commits, soit 13 au tour 1, 3 au tour 2, 1 au tour 3 et 6 au tour 4.

Sauf mention contraire, **tous les temps viennent de la vérification
indépendante** : recompilation, non-régression et séries alternées sur le
CPU 6, options du groupe. Les durées sont des médianes de `t_total`. Dans les
tableaux, « n. c. » signifie non concluant (écart inférieur à 2 × CV) et
« n. m. » non mesuré (le commit ne s'applique pas seul sans conflit).

## 1. Évolution des temps

Chaque vérification remesure `origine` et la version de départ dans ses
propres séries. Le tableau donne, pour chaque fin de tour, la série de sa
propre vérification.

| Version | Commit | Cas du groupe (s) | Gain / origine | Cas long (s) | Gain / origine |
|---|---|---|---|---|---|
| origine | `02f9ea4` | 8,047 – 8,114 selon la série | | 35,981 – 36,188 | |
| fin du tour 1 | `414d60d` | 3,753 (origine 8,047) | −53,4 % (×2,14) | 11,217 (origine 36,188) | −69,0 % (×3,23) |
| fin du tour 2 | `6c03383` | 3,639 (origine 8,064) | −54,9 % (×2,22) | 11,114 (origine 35,981) | −69,1 % (×3,24) |
| fin du tour 3 | `f646c8c` | 3,634 (origine 8,043) | −54,8 % (×2,21) | 11,083 (origine 35,994) | −69,2 % (×3,25) |
| fin du tour 4 (finale) | `c96b7de` | **3,245** (origine 8,114) | **−60,0 % (×2,50)** | **9,896** (origine 36,097) | **−72,6 % (×3,65)** |

Apport propre de chaque tour, mesuré par sa vérification (départ et
livrée dans la même série) :

| Tour | Cas du groupe | Cas long | Nature |
|---|---|---|---|
| 1 | 8,047 → 3,753 s (−53,4 %) | 36,188 → 11,217 s (−69,0 %) | 12 optimisations strictes et une relecture |
| 2 | 3,784 → 3,639 s (−3,8 %) | 11,319 → 11,114 s (−1,8 %) | une optimisation stricte, une variante tolérante, une relecture |
| 3 | 3,632 → 3,634 s (+0,1 %, n. c.) | 11,074 → 11,083 s (+0,1 %, n. c.) | retrait de la variante tolérante |
| 4 | 3,615 → 3,245 s (−10,2 %) | 11,081 → 9,896 s (−10,7 %) | quatre optimisations strictes, deux corrections de documentation |

- **Variation entre séries.** La même version de fin du tour 1 mesure 3,753 s dans une série et 3,784 s dans une autre, soit 0,8 % d'écart. Un écart inférieur à environ 1 % entre deux lignes de séries différentes n'est donc pas significatif.
- **Mémoire.** Elle passe de 971 Mo à 1 080 Mo (+11 %) au tour 1 (`Vec3` de 32 octets, listes complétées) et ne change plus ensuite.
- **Résultats.** La non-régression stricte de toutes les versions donne un écart maximal de 0 à l'affichage, chemin portable compris.

## 2. Optimisations présentes dans la version finale

Gains de la vérification sur `t_total`, cas du groupe. Ils sont donnés trois fois :
- **seul** : le commit appliqué seul sur la version de départ du tour ;
- **à son rang** : contre le commit précédent ;
- **retiré** : la version livrée du tour sans ce commit.

Le produit des gains « à son rang » du tour 1 redonne exactement le gain
total du tour (−53,4 %) : ces gains sont cohérents entre eux. La plupart des
« seul » et « retiré » sont non mesurés, car les commits s'empilent et ne
s'appliquent pas isolément. **La colonne « à son rang » est la seule
attribution complète.**

### A. Vectoriser la boucle de forces et la débarrasser des sauts

| Commit | Tour | Catégorie | Seul | À son rang | Retiré | Indice qui l'a motivée |
|---|---|---|---|---|---|---|
| `9d3ac3c` force sans branchement (masque au lieu de `return`) | 1 | stricte | −4,7 % | −4,2 % | n. m. | CQA : 4 chemins, « flow complexity » ; `perf` : 2,4 G erreurs de prédiction |
| `90056f0` boucle AVX2, 4 voisins par registre, `Vec3` de 32 octets | 1 | stricte | −36,4 % | **−33,0 %** | n. m. | CQA : taux de vectorisation 32 %, 0 registre ymm utilisé |
| `c29534e` opérations de `Vec3` sur 4 composantes | 1 | stricte | n. m. | −0,3 % (n. c.) | −0,0 % (n. c.) | CQA : vectorisation de l'intégration 100 → 87 % |
| `60a1882` listes complétées à un multiple de 4 (sa boucle unique a été remplacée au tour 2) | 1 | stricte | n. m. | −3,0 % | n. m. | boucle externe 18,5 %, 4 chemins ; `perf` erreurs de prédiction |
| `747dd76` différences par voisin et `fnmadd`, sans transposition inverse | 1 | stricte | n. m. | **−9,4 %** | n. m. | CQA : ports vectoriels annoncés saturés, 17 cycles |
| `f2d9598` facteur avec w = σ²/r², places de complément sans masque | 1 | stricte | n. m. | −4,0 % | n. m. | CQA : « limité par les FMA » (indice faux, voir § 4), 40 → 36 µops |
| `9a503a9` paires de bord en AVX2 | 1 | stricte | n. m. | −1,1 % | n. m. | CQA : vectorisation 45 % |
| `f7a0ca1` boucle imbriquée, f[i] gardé dans un registre | 2 | stricte | −3,7 % | −4,0 % | n. m. | CQA : 68 µops dont un aller-retour de f[i] par groupe ; topdown : core bound 34 % |
| `6e519ae` force sur i accumulée en colonnes | 4 | stricte | n. m. | −2,1 % | n. m. | désassemblage : 6 opérations par groupe pour la somme côté i ; banc −3,9 % |
| `7430048` facteur (c1 q − c2) × w⁴ : chaîne de dépendances plus courte | 4 | stricte | −1,7 % (n. c.) | −1,8 % | −1,6 % | banc −2,5 % ; latence plutôt que nombre d'instructions |

### B. Réduire le trafic mémoire de l'intégration

| Commit | Tour | Catégorie | Seul | À son rang | Retiré | Indice |
|---|---|---|---|---|---|---|
| `8657493` fin d'un pas et début du suivant en un seul parcours | 1 | stricte | −1,1 % | −2,3 % | n. m. | calcul du trafic (8 → 5 tableaux par pas) ; MAQAO n'y voyait rien |
| `31f576e` f remis à zéro par la passe d'intégration | 1 | stricte | n. m. | −2,0 % | n. m. | boucle `std::fill` 2,9 % |
| `80bd5a6` intégration faite atome par atome dans la boucle de forces | 4 | stricte | n. m. | **−5,5 %** | n. m. | MAQAO : boucle d'intégration 6,9 %, « store-bound » ; lecture du code : tout voisin j de i vérifie j > i |

### C. Construire la liste de voisins plus vite

| Commit | Tour | Catégorie | Seul | À son rang | Retiré | Indice |
|---|---|---|---|---|---|---|
| `f3b7a53` candidats préparés une fois par cellule | 1 | stricte | n. m. | −2,4 % | n. m. | `findWithin` 2,73 s, dont 1,42 s hors de sa boucle |
| `ec341af` balayage des candidats en AVX2 | 1 | stricte | n. m. | −2,6 % | n. m. | CQA : vectorisation 25 % |
| `bfdc6c3` préparation sans `resize` par intervalle | 1 | stricte | n. m. | −4,2 % | −4,8 % | CQA : 258 chemins, « scalar integer », 30,67 → 10 cycles |
| `cde8cd7` demi-voisinage direct des cellules intérieures | 4 | stricte | n. m. | −1,1 % | −1,4 % | MAQAO : `halfStencil` et `prepare` à 4,4 %, une boucle non vectorisée |

### D. Documentation et corrections, sans effet sur le temps

- `414d60d` (tour 1) et `6c03383` (tour 2) : relectures, +0,0 % et +0,1 % (n. c.).
- `f646c8c` (tour 3) : retrait de la variante tolérante, +0,1 % (n. c.).
- `6abd3cc` et `c96b7de` (tour 4) : README et commentaires, 0,0 % (n. c.).

Les quatre plus gros gains vérifiés à leur rang :
1. le noyau AVX2 (−33 %) ;
2. les différences par voisin avec `fnmadd` (−9,4 %) ;
3. l'intégration dans la boucle de forces (−5,5 %) ;
4. la force sans branchement et la préparation sans `resize` (−4,2 % chacune).

## 3. Critiques entre tours

### Tour 2 sur le tour 1

- **Ce qu'il a fait :** il a gardé les 13 commits en s'appuyant sur la vérification du tour 1.
- **Ce qu'il a signalé :**
  - le gain de `c29534e` est nul et non de −1,1 % comme annoncé ;
  - le commentaire de `f2d9598` est à nuancer ;
  - le contrat « f nul à l'entrée » de `31f576e` est fragile.
- **Raison :** oui. Le gain nul de `c29534e` est confirmé deux fois :
  - par la vérification du tour 1 (−0,3 % à son rang, −0,0 % retiré, n. c.) ;
  - par le tour 4 (le retirer donne +0,2 %, n. c.).
- **Son apport propre :** la boucle imbriquée `f7a0ca1` (−4,0 % vérifié) remplace la boucle unique du tour 1 (`60a1882`) tout en gardant le complément des listes.

### Tour 3 sur le tour 2

- **Gardé :** `f7a0ca1` et `6c03383`.
- **Retiré :** la variante tolérante `0a4345c`.
  - Preuve : sa propre non-régression (40 cas) reproduit les 4 échecs relevés par la vérification du tour 2 (jusqu'à 3,2e−1). Aucune autre peau (0,9 ; 0,95) ne passe tous les cas.
  - La vérification du tour 3 lui donne raison sur l'exactitude : le retrait ne touche pas le chemin par défaut (écart 0, +0,1 % n. c.).
- **Une erreur de lecture.** Le tour 3 cite le « +0,1 % n. c. » de la vérification du tour 2 comme preuve que la variante ne gagnait rien. Or cette ligne mesure le commit **sans** l'option `-D` : le gain de la variante y est « n. m. ». Le seul gain mesuré de la variante est celui annoncé par le tour 2 (−2,5 % sur le cas long), jamais vérifié.
- **Sa conclusion générale, contredite ensuite.** Le tour 3 concluait que la boucle de forces était « à sa limite structurelle », limitée par la mémoire, et qu'aucune optimisation stricte n'était rentable. Le tour 4 l'a contredit par la mesure, et sa vérification le confirme : −10,2 % et −10,7 % en optimisations strictes. Les trois commits qui touchent la boucle de forces y comptent pour −9,1 % à leur rang : intégration fusionnée −5,5 %, colonnes −2,1 %, w⁴ −1,8 %.

### Tour 4 sur le tour 3 (et rappel sur les tours 1 et 2)

- **Sur le code :**
  - `f646c8c` gardé, et README complété (`6abd3cc`, 0,0 % vérifié) ;
  - `c29534e` (tour 1) : gain nul confirmé ;
  - l'explication de `f2d9598` (tour 1) est jugée fausse : ports multiplication/FMA occupés à 43 % (mesure `perf`).
- **Sur la démarche du tour 3 :** quatre chiffres sont contestés, avec compteurs `perf` et micro-mesures :
  - la fenêtre de travail de 400 Ko : 9,3 Ko par cellule, ≈ 230 Ko de distance de réutilisation ;
  - 1,22 défaut L1 par groupe : 0,49 mesuré ;
  - le diagnostic « mémoire » : memory bound 8 %, core bound 42 % ;
  - le diviseur à 0,71 cycle : 3,57 cycles de débit, 10 de latence.
- **Ce que la vérification peut trancher :** elle ne mesure que des temps, pas des compteurs. Elle ne départage donc pas directement ces chiffres. Elle confirme en revanche leur conséquence pratique : des gains stricts existaient là où le tour 3 n'en voyait plus.

## 4. Annonces des fiches contre mesures de la vérification

### Temps de la version livrée

Le pourcentage est l'écart de l'annonce par rapport à la mesure de la vérification.

| Tour | Groupe annoncé → vérifié | Long annoncé → vérifié |
|---|---|---|
| 1 | 3,757 → 3,753 s (+0,1 %) | 11,233 → 11,217 s (+0,1 %) |
| 2 (options du groupe) | 3,619 → 3,639 s (−0,6 %) | 11,078 → 11,114 s (−0,3 %) |
| 2 (avec `-DSOSIE_ELAGUE`) | 3,597 s annoncé, non vérifié (variante hors tolérance) | 10,807 s annoncé, non vérifié |
| 3 | 3,626 → 3,634 s (−0,2 %) | 11,113 → 11,083 s (+0,3 %) |
| 4 | 3,275 → 3,245 s (+0,9 %) | 9,857 → 9,896 s (−0,4 %) |

### Gains par commit

Ils concordent en général à ±0,5 point. Exemples :

| Commit | Annoncé | Vérifié à son rang |
|---|---|---|
| `90056f0` | −32,2 % | −33,0 % |
| `747dd76` | −9,3 % | −9,4 % |
| `f7a0ca1` | −3,9 % | −4,0 % |
| `80bd5a6` | −5,2 % | −5,5 % |
| `7430048` | −1,4 % (annoncé n. c.) | −1,8 % (concluant) |

Les écarts nets :
- **`c29534e`** (tour 1) : annoncé −1,1 %, vérifié −0,3 % (n. c.) et −0,0 % retiré. L'annonce tenait du bruit.
- **Les gains annoncés sur le cas long, par commit, ne sont pas vérifiés.** La vérification ne mesure que le cas du groupe commit par commit. Exemples : `60a1882` (−4,8 % annoncé sur le cas long), `9d3ac3c` (−36,9 %), la variante tolérante (−2,5 %).
- **La variante tolérante du tour 2.** La fiche annonçait un écart maximal de 5,0e−3 (34 cas à 1e−2). La vérification mesure 3,2e−1, soit 64 fois plus, et 4 cas hors de 1 %. Cause : le script de non-régression du tour 2 ne contenait pas les cas où la variante casse. **C'est le plus gros écart du relais.**
- **Les explications, que la vérification ne contrôle pas, sont le point faible :**
  - « limité par les FMA » : tours 1 à 3, d'après CQA ;
  - « limité par la mémoire » : tour 3 ;
  - le débit du diviseur, mesuré trois fois avec trois résultats : ≈ 1,2 cycle (tour 2), 0,71 (tour 3), 3,57 (tour 4). Seul ce dernier est recoupé par un compteur (`arith.fpdiv_active`), et aucun n'a été vérifié indépendamment.

**Fiabilité.** Les temps annoncés sont fiables à ±1 %, et les gains de plus de
2 % à ±0,5 point. Deux types d'annonces sont fragiles :
- les gains de l'ordre de 1 %, dans le bruit (`c29534e`) ;
- les affirmations qui reposent sur une couverture de tests insuffisante (variante tolérante) ou sur des diagnostics non recoupés (goulets, diviseur, mémoire).

La vérification indépendante a fait son travail sur les premières, pas sur les
dernières.

## 5. Ce qui limite encore la version finale

D'après le dernier ONE-View de la vérification (cas long, `c96b7de`, 10,9 s profilées) :

| Boucle ou fonction | Part | Temps | CQA (cycles par itération) |
|---|---|---|---|
| paires intérieures, groupe de 4 (boucle 23) | 61,6 % | 6,71 s | 11,67 ; vectorisée à 97 % |
| boucle externe par atome : intégration, réduction de la force sur i (boucle 22) | 10,1 % | 1,10 s | 6,00 |
| `findAmong`, construction (boucle 41) | 7,8 % | 0,85 s | 7,50 |
| paires de bord (boucle 24) | 4,0 % | 0,44 s | 18,33 |
| paires intérieures des pas affichés (boucle 20) | 2,8 % | 0,31 s | 15,00 |
| rangées de `prepareInner` (boucle 48) | 2,7 % | 0,30 s | 10,17 |

Par fonction : `computeForcesAndAdvance` 75,7 %, `NeighborList::build`
15,6 %, `computeForcesAndSums` 3,1 %, `createSystem` 1,4 % (hors `t_total`).
La part de la construction est restée à 15–16 % depuis le tour 1.

Pourquoi il est difficile d'aller plus loin :

- **La boucle de forces n'est limitée par aucune ressource identifiable.**
  - Elle prend ≈ 18 cycles par groupe de 4 paires (mesuré au tour 4, 17,8 à 5,2 GHz).
  - CQA l'estime à 11,67 cycles, et la charge de chaque paire de ports est d'environ 8,5 cycles.
  - Aucun port, ni la mémoire (L1 manquée 0,49 fois par groupe, servie par la L2), ni le diviseur (occupé 35 % du temps) n'est saturé.
  - Les leviers qui ont marché retirent des opérations vectorielles (tours 1, 2 et 4) ou raccourcissent une chaîne de dépendances (tour 4). Ceux qui ajoutent des instructions ou réordonnent les accès ont échoué : prefetch et hoist au tour 3, déroulage au tour 2, diffusion par la mémoire au tour 1.
  - Hypothèse du tour 4, non démontrée : la fenêtre d'ordonnancement se remplit d'opérations qui attendent la fin de longues chaînes.
- **La formulation en demi-liste a un coût incompressible :** pour chaque paire, il faut écrire f[j] à une adresse dispersée, et transposer et diffuser les opérandes pour la vectorisation. Aller plus loin suppose de changer d'algorithme, par exemple des clusters de 4 atomes contre 4. Aucun tour ne l'a tenté.
- **Les gains restants sont plafonnés par la loi d'Amdahl.**
  - Supprimer toute la construction de liste ne gagnerait que 16 %.
  - `findAmong` tourne déjà exactement au débit annoncé par CQA.
  - Les paires de bord coûtent trois fois l'estimation de CQA pour une cause non identifiée (le tour 4 a réfuté l'hypothèse d'une chaîne mémoire sur f[i]).
- **CQA modélise un autre processeur.** MAQAO ne connaît pas ce cœur Arrow Lake et l'analyse comme un Raptor Lake : le goulet qu'il annonce est faux et son estimation de cycles est trop basse d'un facteur ≈ 1,5.

## 6. Variantes tolérantes

Il n'y en a eu qu'une : `-DSOSIE_ELAGUE` (tour 2, commit `0a4345c`), retirée au tour 3 (`f646c8c`).

- **Ce qu'elle approxime.** La liste de voisins est construite avec `cutoff + 0,8 × skin` au lieu de `cutoff + skin`. Les paires qui entrent dans le rayon de coupure entre deux reconstructions sont manquées. C'est une erreur de modèle, pas une erreur d'arrondi.
- **Écart.** 3,2e−1 relatif au pire selon la vérification du tour 2, avec 4 cas hors de 1 %, contre 5,0e−3 annoncé. Selon le tour 3, aucune autre peau (0,9 ; 0,95) ne passe tous les cas : `noncub_a10_14107` échoue encore à 7,1e−2 avec 0,95.
- **Contrôle physique (vérification du tour 2, 2 000 pas) :** compatible. Les écarts z sur T, U et P valent −0,8, −0,2 et +0,3. La dérive d'énergie est de −8,24e−3, contre −6,77e−3 pour `origine` et −7,06e−3 pour la version stricte du tour 2. Le contrôle physique ne suffit donc pas à valider une variante : il porte sur les moyennes d'un seul cas.
- **Gain.** Le tour 2 l'annonce à −0,6 % (n. c.) sur le cas du groupe et −2,5 % sur le cas long. La vérification ne l'a pas mesuré.
- **Valait-elle la peine ?** Non. Le gain est au plus de 2,5 %, elle échoue au critère d'exactitude, et elle a coûté du travail à deux tours : l'introduire, puis la diagnostiquer et la retirer.
- **Piste jamais tentée : le noyau en simple précision.** Son gain attendu a fondu à mesure que l'analyse progressait :
  - tour 1 : −15 à −25 % ;
  - tour 2 : −3 à −7 % ;
  - tour 3 : écartée sans mesure ;
  - tour 4 : −3 à −5 % au mieux, car la mise à jour de f[j] resterait en double.

  Aucune mesure ne permet de conclure.

## 7. Ce que le relais a apporté par rapport à un tour unique

### Ce qu'un tour a trouvé et que le précédent avait manqué

- **Tour 2 : la boucle imbriquée** qui garde f[i] dans un registre (−4,0 %). Le tour 1 avait choisi une boucle unique pour éviter un saut, sans voir qu'il payait alors un aller-retour mémoire de f[i] à chaque groupe.
- **Tour 3 : la variante tolérante était hors spécification.** La vérification l'avait relevé ; le tour 3 l'a reproduit, a étendu la non-régression à 40 cas et a retiré la variante. Sans relais, elle serait restée.
- **Tour 4 : l'intégration dans la boucle de forces** (−5,5 %).
  - Ses indices étaient visibles depuis le tour 1 : la boucle d'intégration valait 7 à 8 % dans chaque ONE-View de vérification.
  - Les tours 1 à 3 avaient conclu que « seule une réduction des octets peut gagner, −0,5 à −1 % ».
  - L'idée décisive (voisins j > i, donc l'atome i peut être intégré dès la fin de sa liste) vient de la lecture du code, pas de MAQAO.
- **Tour 4 : la somme en colonnes, w⁴ et les cellules intérieures** (−2,1 %, −1,8 %, −1,1 % à leur rang). Les boucles `halfStencil` et `prepare` apparaissaient déjà dans les ONE-View des tours 2 et 3, et le tour 3 citait leur préparation comme piste (−0,5 à −1 %).
- **Le tour 4 a aussi mis à l'épreuve des pistes transmises :**
  - « indices en décalage d'octets », proposée par les tours 2 et 3 : essayée au banc, 0 % ;
  - la piste « paires de cellules » du tour 3 : sa prémisse (fenêtre de 400 Ko) est contredite par la mesure, mais la piste elle-même n'a jamais été essayée.

### Ce qui a été refait ou défait inutilement

- **La variante tolérante** : introduite au tour 2, retirée au tour 3. Bilan nul, faute d'un jeu de tests assez large au tour 2.
- **`c29534e`** : gardé depuis le tour 1 malgré un gain nul, vérifié deux fois. Il ne gêne pas, mais il n'aurait pas dû être annoncé à −1,1 %.
- **La boucle unique de `60a1882`** (tour 1) : défaite par `f7a0ca1` (tour 2).
- **Le diviseur, mesuré trois fois** (tours 2, 3, 4) avec trois résultats différents, faute d'un programme de mesure conservé et réutilisé.
- **La phase D (options libres), refaite à chaque tour** avec la même conclusion : sur les versions optimisées, les options du groupe sont aussi bonnes que les meilleures options libres.
- **La phase C du tour 3** (prefetch, hoist, saut de groupes, Newton-Raphson), bâtie sur le diagnostic « mémoire » : aucun gain retenu.
- **L'écriture directe de la liste dans `neighbors`** : jugée infaisable par le tour 3, laissée en piste ouverte par le tour 4 sans essai. Désaccord non tranché.

### Ordre de grandeur

Le tour 1 a fait l'essentiel (−53 % et −69 %). Les tours 2 à 4 ajoutent encore
environ −13 % (cas du groupe) et −12 % (cas long) sur la version du tour 1
(3,753 → 3,245 s et 11,217 → 9,896 s ; ces chiffres viennent de séries
différentes, donc à ±1 % près). Le relais a surtout apporté deux choses :
- **une auto-correction** : variante tolérante retirée, diagnostics et gains douteux remis en cause ;
- **des gains de second ordre** qu'un tour unique, ayant épuisé ses idées, n'aurait probablement pas trouvés. Le tour 3 n'en trouvait plus aucun ; le tour 4, en reprenant le diagnostic, en a trouvé quatre.

## 8. Recommandations pour la présentation

### Ce que je recommande de présenter

1. **Le résultat**, avec les chiffres de la vérification :
   - ×2,50 sur le cas du groupe (8,114 → 3,245 s) et ×3,65 sur le cas long (36,097 → 9,896 s) ;
   - résultats identiques à l'affichage ;
   - mémoire +11 % ;
   - courbe par tour du § 1.
2. **Les quatre idées du § 2**, chacune avec son gain vérifié à son rang :
   - vectoriser en enlevant les sauts : noyau AVX2 −33 %, différences et `fnmadd` −9,4 %, sans branchement −4,2 % ;
   - garder les données dans les registres : f[i] −4,0 %, colonnes −2,1 % ;
   - fusionner les parcours mémoire : intégration −5,5 %, demi-pas −2,3 %, remise à zéro −2,0 % ;
   - accélérer la construction : préparation par cellule et balayage AVX2, −2,4 % à −4,2 % chacun.
3. **La méthode.**
   - MAQAO sert de carte : où passe le temps, quelle boucle n'est pas vectorisée, combien d'instructions.
   - `perf`, les micro-mesures et un banc dédié servent à comprendre pourquoi.
   - Les deux cas où MAQAO a trompé (le goulet « FMA », le modèle de processeur) sont de bons exemples pour un oral.
4. **Le relais comme processus de contrôle** : la variante tolérante retirée, et le diagnostic « limite structurelle » démenti par des gains vérifiés. Ce sont deux histoires courtes et parlantes.

### Points à vérifier avant de présenter

1. **Une série unique pour la courbe.** Remesurer `origine` et les quatre versions de fin de tour dans **une même série** (cas du groupe et cas long, 7 exécutions au moins). Les chiffres du § 1 viennent de quatre séries prises à des heures différentes, et `origine` y varie de 8,043 à 8,114 s.
2. **Les explications du § 5.** Si vous citez « aucune ressource saturée », « 0,49 défaut L1 par groupe » ou le débit du diviseur, refaites les mesures `perf` (topdown, `fp_arith_dispatched`, `arith.fpdiv_active`) sur la version finale. Ces chiffres n'ont été produits que par un tour et ne sont pas vérifiés indépendamment. Les trois valeurs du diviseur (1,2 ; 0,71 ; 3,57 cycles) ne doivent pas être citées sans nouvelle mesure.
3. **Le chemin portable sur ARM.** Il n'a été testé que par une compilation `-march=x86-64` sur cette machine. Les camarades sur Mac ARM doivent compiler et lancer la non-régression (`docs/scripts/nonreg.py`) avant toute affirmation de portabilité.
4. **La validité physique de la version finale sur une longue durée.** L'identité des résultats est vérifiée sur ≤ 300 pas. Le contrôle sur 2 000 pas n'a été fait que pour la version du tour 2 (compatible). Un contrôle de la version finale le confirmerait : moyennes des pas 1 000 à 2 000 et dérive d'énergie, à comparer à `origine`.
5. **L'attribution des gains.** La plupart des commits n'ont pas de gain « seul » ni « retiré » mesurable (conflits). Présentez les gains « à son rang » comme tels : ils dépendent de l'ordre des commits.
6. **Les gains de l'ordre de 1 %** (`7430048`, `cde8cd7`, `9a503a9`) : ils sont concluants dans la vérification de leur tour (tour 4 pour les deux premiers, tour 1 pour le troisième), mais proches du bruit entre séries. Évitez de les mettre en avant.

Le dépôt `code/` n'a pas été modifié par ce bilan (`git status` propre).
