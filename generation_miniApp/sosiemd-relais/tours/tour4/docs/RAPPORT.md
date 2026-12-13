# Rapport — tour 4 du relais sosieMD

Version livrée : `c96b7de` (branche `relais` de `code/`). Graphique :
`docs/graphique_versions.png` (script `docs/scripts/graphique.py`, données
`docs/mesures/graphique_versions.csv`). Détails : `JOURNAL.md`,
`CRITIQUE.md`, `analyse.md`, `phase_D.md`, `RELAIS.md`.

## 1. Résultat

Avec les options du groupe, la version livrée met 3,275 s sur le cas du
groupe et 9,857 s sur le cas long, contre 3,672 s et 11,107 s pour la version
reçue (−10,8 % et −11,3 %, ×1,12 et ×1,13) et 8,081 s et 35,976 s pour
`origine` (−59,5 % et −72,6 %, ×2,47 et ×3,65), avec des résultats identiques
à l'affichage sur les 44 cas de non-régression (catégorie stricte, aucune
variante tolérante). Le gain vient de quatre modifications strictes, toutes
concluantes sur le cas long de la série finale : l'intégration faite dans la
boucle de forces (−5,6 %), la force sur i accumulée en colonnes (−3,3 %), une
chaîne de dépendances plus courte dans le facteur de force (−1,2 %) et un
demi-voisinage précalculé pour les cellules intérieures (−1,6 %). Avec des
options libres (mise en ligne, LTO, PGO, clang), aucune construction de la
version livrée ne bat de façon concluante celle du groupe (au mieux −0,3 % et
0,0 %, non concluants), alors qu'`origine` gagne 4,9 % et 7,0 % avec
clang + LTO : la version livrée avec les options du groupe reste ≈ 57 % et
≈ 71 % plus rapide qu'`origine` avec ses meilleures options libres
(comparaison entre deux séries, donc approximative).

## 2. Conditions de mesure

- Machine : Intel Core Ultra 9 275HX (Arrow Lake ; cœurs P Lion Cove 0–7,
  cœurs E 8–23), AVX2 et FMA, pas d'AVX-512 ; CPU 6 : L1d 48 Ko, L2 3 Mo,
  L3 36 Mo partagée ; 32 Go de mémoire. Fréquence du CPU 6 sous charge en fin
  de session : 5,2 GHz (`perf stat`), profil d'énergie « balanced » sur
  secteur.
- Compilateurs : GCC 16.2.1 (options du groupe : `-Ofast -g -march=native
  -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`), clang
  22.1.8 en phase D. MAQAO 2026.1.0 (`--uarch=RAPTOR_LAKE` forcé : ce
  processeur lui est inconnu).
- Binaires construits une fois et figés dans `travail/bin/` (`origine`,
  `recu`, un par itération) ; la version livrée `c96b7de` donne un binaire
  identique octet pour octet à celui d'it5.
- Mesure : `outils/mesurer.sh`, exécutions alternées des versions (un tour =
  une exécution de chaque version), après une exécution de chauffe, toutes
  sur le CPU 6 (`taskset -c 6`) ; rien d'autre de lourd pendant une série
  (compilations, MAQAO et non-régression sur les CPU 0–5, entre les séries).
  `origine` et `recu` sont remesurées dans chaque série. Série finale
  `finale_tour4` : 7 exécutions par version ; séries d'itération : 5 (8 pour
  it4_bis).
- Grandeurs : `t_total`, `t_force`, `t_neigh`, `t_other` (PERF_SUMMARY,
  boucle de pas seulement) ; init = durée murale − `t_total` (création du
  système et première construction de la liste) ; mémoire = taille résidente
  maximale. Médiane, moyenne, écart-type et CV ; gain = 1 − médiane(candidat)
  / médiane(référence), « concluant » si |gain| > 2 × max(CV).
- Cas : groupe (`-i outils/entrees/in.param_analyse -s 100` : 4 000 000
  atomes, 20 pas) et long (même chose avec `-n 60`).
- Données brutes : `docs/mesures/series.csv` (une ligne par exécution) et
  journaux des séries (`docs/mesures/journaux/serie_*.txt`, exécutions et
  statistiques).
- Bruit : variable pendant la session (voir § 9). Pendant la série finale,
  CV de 2 à 3 % sur le cas du groupe pour les versions rapides, 0,2 à 0,6 %
  sur le cas long.

## 3. Tableau des résultats

Médiane ± écart-type, en secondes (mémoire en Mo). Options du groupe : série
`finale_tour4`, 7 exécutions. Options libres : meilleure construction de
chaque version dans la série `D_options` (5 exécutions sur le cas du groupe ;
4 sur le cas long, le premier tour, perturbé, étant écarté : `phase_D.md`) ;
la dernière colonne compare au binaire « options du groupe » **de la même
série D_options**, seule comparaison valide pour ces lignes.

**Cas du groupe** (`-s 100`, 20 pas)

| version | options | t_total | t_force | t_neigh | init | mémoire | n | écart |
|---|---|---|---|---|---|---|---|---|
| origine | groupe | 8,081 ± 0,039 | 6,874 ± 0,023 | 0,905 ± 0,006 | 1,563 ± 0,017 | 970,9 ± 0,1 | 7 | |
| reçue | groupe | 3,672 ± 0,094 | 2,826 ± 0,061 | 0,540 ± 0,008 | 1,058 ± 0,020 | 1080,4 ± 0,1 | 7 | −54,6 % / origine |
| livrée | groupe | **3,275 ± 0,083** | 2,750 ± 0,078 | 0,499 ± 0,006 | 0,984 ± 0,017 | 1080,4 ± 0,0 | 7 | −10,8 % / reçue ; −59,5 % / origine |
| origine | libres : clang + LTO | 7,690 ± 0,023 | 6,550 ± 0,013 | 0,729 ± 0,005 | 1,225 ± 0,009 | 970,8 ± 0,1 | 5 | −4,9 % (c) |
| reçue | libres : inline | 3,797 ± 0,041 | 2,911 ± 0,028 | 0,543 ± 0,003 | 1,066 ± 0,012 | 1080,4 ± 0,1 | 5 | −0,6 % (n.c.) |
| livrée | libres : inline | 3,374 ± 0,071 | 2,845 ± 0,067 | 0,498 ± 0,004 | 0,992 ± 0,014 | 1080,4 ± 0,0 | 5 | −0,3 % (n.c.) |

**Cas long** (`-s 100 -n 60`)

| version | options | t_total | t_force | t_neigh | init | mémoire | n | écart |
|---|---|---|---|---|---|---|---|---|
| origine | groupe | 35,976 ± 0,020 | 32,391 ± 0,015 | 2,729 ± 0,005 | 1,566 ± 0,007 | 970,9 ± 0,0 | 7 | |
| reçue | groupe | 11,107 ± 0,030 | 8,620 ± 0,026 | 1,619 ± 0,005 | 1,051 ± 0,002 | 1080,4 ± 0,1 | 7 | −69,1 % / origine |
| livrée | groupe | **9,857 ± 0,025** | 8,351 ± 0,022 | 1,481 ± 0,009 | 0,983 ± 0,004 | 1080,4 ± 0,1 | 7 | −11,3 % / reçue ; −72,6 % / origine |
| origine | libres : clang + LTO | 33,604 ± 0,144 | 30,274 ± 0,039 | 2,188 ± 0,008 | 1,212 ± 0,008 | 970,8 ± 0,1 | 4 | −7,0 % (c) |
| reçue | libres : inline | 11,300 ± 0,310 | 8,758 ± 0,215 | 1,621 ± 0,020 | 1,051 ± 0,016 | 1080,3 ± 0,1 | 4 | −0,8 % (n.c.) |
| livrée | libres : inline | 10,044 ± 0,171 | 8,557 ± 0,156 | 1,461 ± 0,013 | 0,966 ± 0,031 | 1080,4 ± 0,0 | 4 | 0,0 % (n.c.) |

`t_other` : 0,296 / 0,306 / 0,026 s (groupe) et 0,864 / 0,870 / 0,026 s
(long) pour origine / reçue / livrée : l'intégration des pas non affichés est
maintenant comptée dans `t_force` (README, « Durées »), d'où un `t_force` de la
version livrée à peine inférieur à celui de la reçue alors que la somme
`t_force` + `t_other` baisse de 0,36 s (groupe) et 1,11 s (long).

Gains par étape dans la série finale (contre l'étape précédente ; les
7 tours appariés sont tous favorables, dans les deux cas) :

| étape | cas du groupe | cas long |
|---|---|---|
| it2 / reçue | −4,6 % (n.c., seuil 5,7 %) | −5,6 % (seuil 1,2 %) |
| it3 / it2 | −3,9 % (n.c., seuil 5,7 %) | −3,3 % (seuil 1,2 %) |
| it4 / it3 | −0,7 % (n.c., seuil 4,3 %) | −1,2 % (seuil 0,5 %) |
| it5 / it4 | −2,1 % (n.c., seuil 5,0 %) | −1,6 % (seuil 0,5 %) |
| livrée / reçue | −10,8 % (seuil 5,1 %) | −11,3 % (seuil 0,5 %) |

T, U, P finaux identiques pour toutes les versions dans toutes les séries
(une seule valeur distincte par cas dans `series.csv`).

## 4. Critique du travail reçu (résumé)

Détail et preuves : `docs/CRITIQUE.md`. La version reçue (`recu` = `f646c8c`)
passe la non-régression stricte (40 cas du tour 3 et 4 cas ajoutés par ce
tour, écart 0), et son gain sur `origine` est confirmé (−55 % sur le cas du
groupe, −69 % sur le cas long, série R_recu_origine).

| Optimisation reçue | Verdict | Preuve principale |
|---|---|---|
| Tour 1 : 13 commits (`9d3ac3c` → `414d60d`) : force sans branchement, noyau AVX2 4 voisins par registre, listes complétées à un multiple de 4, candidats préparés par cellule et balayés en AVX2, demi-pas fusionnés, remise à zéro de f par l'intégration, facteur avec w = σ²/r², paires de bord en AVX2, relecture | gardés (sauf remarques ci-dessous) | gains du tour 1 dans leur ordre de grandeur ; non-régression écart 0 |
| `c29534e` (opérations de Vec3 sur les quatre composantes) | gardée, gain nul | retirée seule : +0,2 % n.c. [K_sans_c03] |
| `f2d9598` (facteur w) | gardée, explication fausse | « limitée par les FMA » : ports mul/FMA occupés à 43 % (perf) |
| `f7a0ca1` (boucle imbriquée, f[i] en registre) | gardée | −3,7 / −4,0 % (tour 2), cohérent |
| `0a4345c` (`-DSOSIE_ELAGUE`, tolérante) | retirée par le tour 3, à raison | 4 cas hors tolérance reproduits (jusqu'à 3,2e−1 sur P, valeurs proches de 0) |
| `6c03383` | gardée | commentaires |
| `f646c8c` (retrait de la variante) | gardée, incomplète | le README la décrivait encore (corrigé : `6abd3cc`) |

Critique de la démarche du tour 3 : son diagnostic (« la boucle de forces est
limitée par la mémoire : fenêtre de travail de 400 Ko > L1, 1,22 défaut L1 par
groupe ») ne résiste pas à la mesure : le demi-voisinage d'une cellule fait
9,3 Ko (`x` + `f`) et la distance de réutilisation ≈ 230 Ko (L2) ; on mesure
0,49 défaut L1 par groupe, presque tous servis par la L2, *memory bound* 8 %
contre *core bound* 42 %. Sa mesure du diviseur (0,71 cycle) est aussi
fausse (débit 3,57, latence 10). La piste qu'il transmettait (paires de
cellules, pour la localité) reposait sur ces chiffres ; elle n'a pas été
reprise. Sa conclusion « le diviseur n'est pas le goulet » reste vraie.

## 5. Itérations de ce tour

Gains contre la version précédente retenue, dans la série de l'itération ;
« n.c. » : non concluant (|gain| < 2 × CV). Banc : boucle de forces seule,
4 000 000 atomes (`docs/scripts/banc/`).

| # | Piste | Indice | Gain attendu | Gain mesuré | Catégorie | Décision |
|---|---|---|---|---|---|---|
| it1 | README : variante retirée encore décrite | lecture (`README.md:108-113`) | — | — | correction | retenue (`6abd3cc`) |
| it2 | intégration dans la boucle de forces | MAQAO : boucle 14, 6,9 %, CQA « store-bound » ; lecture : j > i | −5 à −7 % | groupe −5,2 %, long −5,5 % | stricte | retenue (`80bd5a6`) |
| E1 | somme côté i avant les mises à jour de f[j] | objdump (copies de registres) | −1 % | banc +1 à +5 % | — | rejetée |
| it3 | force sur i en colonnes (essai E2) | désassemblage : 6 opérations par groupe pour la somme côté i | −2 à −4 % | banc −3,9 % ; long −3,4 % ; groupe −2,3 % n.c. | stricte | retenue (`6e519ae`) |
| E3 | indices pré-multipliés (8 µops scalaires de moins) | CQA : 15 instructions scalaires par groupe | −2 % | banc 0 % | — | rejetée |
| it4 | facteur (c1 q − c2) × w⁴ (essai E4) | banc ; chaîne après la division | −1 à −2 % | banc −2,5 % ; long −1,1 % n.c., groupe −1,4 % n.c. (15 tours appariés sur 16 favorables) | stricte | retenue (`7430048`), signalée |
| E5, E6 | r² en arbre (seul, puis avec w⁴) | chaîne de r² | −1 % | banc −0,4 % n.c. ; E6 = E4 | — | rejetées |
| it5 | demi-voisinage direct des cellules intérieures | MAQAO : boucles de `halfStencil` et `prepare` 4,4 %, boucle 43 non vectorisée | −2 % | long −2,0 % ; groupe −1,2 % n.c. ; t_neigh −8 à −9 % | stricte | retenue (`cde8cd7`) |
| b3 | paires de bord : une mise à jour de f[i] par groupe | MAQAO : boucle 24 à ≈ 3 × son estimation CQA | −2 % | banc 0 % | — | rejetée |
| fin | README et commentaires à jour | relecture | — | binaire identique | correction | retenue (`c96b7de`) |
| D | options libres (inline, LTO, PGO, clang, clang+LTO) | consigne | ? | finale : −0,3 à +4,7 %, tous n.c. | — | rien à changer (`phase_D.md`) |

## 6. Les optimisations retenues, expliquées

**it2 — Intégration dans la boucle de forces.** L'intégrateur de Verlet
vitesse fait, à chaque pas, v += dt/2·f (fin du pas), puis v += dt/2·f et
x += dt·v (début du pas suivant). La version reçue le faisait dans une passe
séparée sur trois tableaux de 128 Mo (`x`, `v`, `f`), après le calcul des
forces : 768 Mo lus et écrits par pas, limités par le débit mémoire. Or la
liste de voisins a une propriété : les atomes sont rangés par cellule et
chaque cellule ne regarde que les cellules qui la suivent, donc tous les
voisins j de l'atome i vérifient j > i. Quand la boucle a fini la liste de
i, plus aucune paire ne touchera f[i] ni ne lira x[i] (à condition de
calculer d'abord les paires qui traversent les bords, rangées à part). On
peut donc intégrer l'atome i tout de suite, pendant que ses données sont dans
les registres et le cache : c'est une **fusion de boucles** (deux parcours
d'un tableau remplacés par un seul), rendue légale par l'ordre des
dépendances. Mêmes opérations dans le même ordre : résultats identiques au
bit. Les pas affichés gardent l'ancien schéma, car l'affichage a besoin des
vitesses à la fin du pas.

**it3 — Force sur i accumulée en colonnes.** La boucle traite 4 voisins à la
fois. Les 4 différences de positions arrivent « en lignes » (un registre
AVX de 4 doubles = (dx, dy, dz, 0) d'une paire) et sont **transposées** en
« colonnes » (un registre pour les 4 dx, un pour les 4 dy, un pour les 4 dz),
parce que le calcul de r² et du facteur de force se fait colonne par
colonne. La force sur i était ensuite recalculée en lignes (facteur × d pour
chaque paire, puis somme des 4 : 6 opérations par groupe). On l'accumule
maintenant directement sur les colonnes déjà en registres (fix += facteur ×
dx, etc. : 3 FMA par groupe), et on ne somme les 4 éléments de chaque
colonne (`hadd`, addition horizontale) qu'une fois par atome. Seul l'ordre
des additions change.

**it4 — Une chaîne de dépendances plus courte.** Un processeur moderne
exécute les instructions dans le désordre, dès que leurs opérandes sont
prêts ; une suite d'opérations dont chacune attend la précédente (une
**chaîne de dépendances**) coûte la somme de leurs latences (≈ 4 cycles par
multiplication ici), même si les unités de calcul sont libres. Après la
division w = σ²/r², le facteur de force était calculé en 5 opérations
enchaînées (w², q = w³, c1 q − c2, × q, × w). En écrivant le facteur
(c1 q − c2) × w⁴, avec w⁴ = w² × w² calculé en même temps que q = w² × w, la
chaîne n'a plus que 4 maillons, pour le même nombre d'opérations. Sur cette
boucle, qui n'est limitée par aucune unité d'exécution, raccourcir les
chaînes paie.

**it5 — Demi-voisinage direct des cellules intérieures.** La construction de
la liste de voisins découpe la boîte en cellules ; pour chaque cellule, elle
calcule les 13 rangées de cellules voisines à explorer, en tenant compte de
la périodicité (une rangée peut sortir de la boîte et revenir de l'autre
côté : divisions entières pour trouver l'image). Pour 92 % des cellules,
aucune rangée ne sort de la boîte ; leurs rangées sont alors à une distance
fixe dans la numérotation des cellules (par exemple « cellule + 2 rangées en
z − 2 en y − 2 en x »). Ces décalages sont calculés une fois par
construction, et une cellule intérieure obtient ses intervalles d'atomes par
deux lectures du tableau `cellStart` par rangée. Les indices des candidats
sont écrits 8 par 8 par une instruction AVX2 (un vecteur (b, b+1, …, b+7)
incrémenté de 8). La liste produite est exactement la même.

## 7. Ce que MAQAO a apporté

| Élément de MAQAO | Utile ? | Ce qu'il a donné, ou pourquoi il a trompé |
|---|---|---|
| Profil des fonctions et boucles (ONE-View, couverture et temps) | **oui, décisif** | il a désigné les cibles des trois itérations principales : l'intégration (boucle 14, 6,9 %) pour it2, les boucles de `halfStencil` et `prepare` (4,4 % à elles toutes, réparties sur 5 boucles de moins de 1,5 % chacune) pour it5, et la boucle de forces pour it3 et it4 ; il a aussi permis de contrôler chaque version (boucle 14 disparue après it2, `halfStencil` disparue après it5) |
| CQA : nombre et nature des instructions par itération | oui | 60 instructions par groupe, liste des mélanges : base du comptage des µops par port (avec le bon modèle de ports) ; CQA 12,67 → 11,67 cycles après it3, cohérent avec la mesure ; `findAmong` à 7,50 cycles, exactement la mesure |
| CQA : taux de vectorisation, « speedup if fully vectorized » | oui pour la construction, non pour le noyau | il a montré que la boucle 43 (écriture des indices des candidats) n'était pas vectorisée (gain ×8 annoncé) : repris dans it5 ; pour la boucle de forces, « highly vectorized, ×1,01 » : rien à tirer |
| CQA : goulet annoncé (« limited by FP multiply/FMA ») | **non, trompeur** | ports mul/FMA mesurés à 43 % ; CQA suppose un Raptor Lake (option forcée, ce cœur Lion Cove est inconnu de MAQAO 2026.1) : un seul port de mélanges (P5) au lieu de deux ports partagés avec les additions, diviseur à 8 cycles au lieu de 3,57 |
| CQA : cycles estimés contre temps mesuré | partiellement | il donne la borne de débit (12,67 cycles) ; l'écart à la mesure (18 à 20 cycles selon la fréquence) reste à expliquer, et CQA ne dit rien des chaînes de dépendances entre itérations ni des latences : it4 (aucune instruction de moins, CQA inchangé) gagne pourtant |
| CQA : « store-bound » sur l'intégration | dans la bonne direction | la vraie limite est le débit DRAM (CQA suppose les données en L1) ; la solution (fusion avec la boucle de forces) ne vient pas de MAQAO mais de la lecture du code |
| Nombre de chemins d'une boucle | oui | 1 000 012 chemins dans la boucle 32/33 : surcoût par atome de `insert` + `resize` (piste ouverte, non traitée) |
| Métriques globales (`speedup_if_*`, options de compilation) | peu | « recompiler avec `-march=alderlake` » alors que le binaire vise déjà `arrowlake-s` ; métriques DRAM à 0 en `-R1` |
| Attribution des échantillons aux boucles | à lire avec prudence | après it3, la boucle externe passe de 0,52 à 1,04 s alors que l'ensemble accélère : les échantillons s'accumulent sur la réduction de fin d'atome, qui attend la chaîne du dernier groupe (supposé) |
| Une seule exécution par profil | limite | au niveau de bruit de la fin de session, deux profils d'un même code de construction diffèrent de 3 % : impossible de juger un gain de 1 % (it4) sur un profil |

Ce que MAQAO n'a pas donné, et l'outil utilisé à la place :

- le modèle de ports et les latences de ce cœur → micro-mesures
  (`travail/micro/` : ports, diviseur) ;
- les compteurs matériels (topdown, défauts de cache, prédiction de
  branchement, occupation du diviseur, aliasing 4K) → `perf stat` ;
- le coût réel par itération et l'effet d'une variante sans tout le programme
  → banc de la boucle de forces (`docs/scripts/banc/`) ;
- la structure des dépendances entre atomes (j > i), base d'it2 → lecture du
  code ;
- l'explication du coût des paires de bord (≈ 3 × CQA) → non trouvée (ni
  MAQAO, ni l'essai b3).

## 8. Ce qui reste à gagner, ce qui n'a pas été essayé

Temps de la version livrée sur le cas long (MAQAO it5) : paires intérieures
≈ 72 % (boucles 22 et 23), construction 16 %, paires de bord 4 %, pas
affichés 3 %. La boucle de forces exécute ≈ 18 cycles par groupe de 4 paires
pour ≈ 8 cycles de charge sur chaque paire de ports : il reste en théorie un
facteur 2, mais aucun des leviers essayés (µops, latence) n'en approche ; la
cause (supposée : remplissage de la fenêtre d'ordonnancement) n'est pas
démontrée.

Non essayé, par gain attendu décroissant :

1. Noyau par « clusters » (groupes de 4 atomes i contre 4 atomes j, à la
   manière de GROMACS) : moins de transpositions et de lectures par paire,
   plus de paires calculées pour rien ; refonte de la liste et du noyau ; gain
   inconnu, peut-être > 10 % sur t_force.
2. Pipeline logiciel de la boucle de forces : −1,5 % au banc sur `recu`
   (phase B), sous le bruit actuel.
3. Atomes fantômes pour les paires de bord (accès contigus) : ≤ 2 %, cause du
   coût non mesurée.
4. Liste écrite directement dans `neighbors` : ≤ 1,3 %.
5. Variante tolérante en simple précision : −3 à −5 % au mieux (estimation),
   avec le contrôle physique à faire.

## 9. Limites

- **Bruit** : il a varié pendant la session. Au début, les CV des versions
  rapides étaient de 0,1–0,4 % ; au milieu, 1 à 3 % ; dans la série finale,
  2–3 % sur le cas du groupe et 0,2–0,6 % sur le cas long, alors qu'`origine`
  restait à 0,05–0,5 %. Le premier tour de la série D_options (cas long) a été perturbé
  par la reprise de la machine (exclu de la lecture, avec n = 4 au lieu de 5).
  La fréquence du CPU 6 sous charge était ≈ 5,2 GHz en fin de session (perf),
  contre ≈ 5,5 GHz déduits en phase B (3,71 ns pour 20,4 cycles) : les séries
  ne sont comparables qu'à l'intérieur d'elles-mêmes, ce que garantit la
  remesure d'`origine` et de `recu` dans chacune.
- **Gains non concluants** : dans leurs séries d'itération, it4 (les deux
  cas), it3 et it5 sur le cas du groupe. Dans la série finale, plus calme sur
  le cas long, les quatre étapes y sont concluantes (it4 : −1,2 %, seuil
  0,5 %) ; sur le cas du groupe (20 pas, 3,3 s, CV 2–3 %), aucune étape prise
  seule ne l'est, seul le total (−10,8 %) l'est. Toutes les comparaisons
  appariées (7 tours) sont favorables.
- **Profil unique** : chaque contrôle MAQAO repose sur une seule exécution.
- **Hypothèses non démontrées** : la cause du coût de la boucle de forces
  (≈ 18–20 cycles pour 8,5 de charge par port), la cause du coût des paires de
  bord.
- **Une seule machine** : le chemin portable est testé ici avec
  `-march=x86-64` (non-régression, 5 cas), pas sur ARM.
- **Pas de variante tolérante** : aucune approximation n'a été proposée ;
  le contrôle physique sur 2 000 pas n'a donc pas été lancé.
