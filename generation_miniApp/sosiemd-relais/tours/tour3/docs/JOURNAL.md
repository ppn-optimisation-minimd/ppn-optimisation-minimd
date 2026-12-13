# Journal — tour 3 (reprise après le tour 2)

Conventions : durées médianes de séries alternées sur le CPU 6
(`outils/mesurer.sh`, brut dans `docs/mesures/series.csv`, nom de série entre
crochets), options du groupe. Gain = 1 − médiane(candidat)/médiane(référence) ;
« concluant » = |gain| > 2 × max(CV). Binaires de référence figés dans
`travail/bin/` : `origine` (tag `origine`), `recu` (tag `recu`),
`recu_elague` (tag `recu` + `-DSOSIE_ELAGUE`), tous compilés avec les options du
groupe.

## Phase R — reprise

- `docs/scripts/nonreg.py` : repris du tour 2 (`precedent/docs/scripts/nonreg.py`),
  **complété de 6 cas** (les cas de la vérification indépendante du tour 2,
  `precedent/VERIF.md` §2, absents du script) :
  `a10_s16_n300`, `param_s12_n200`, `f2_n200`, `noncub_a10_14107`
  (`in.a10 -nx 14 -ny 10 -nz 7 -n 200`), `petite_a10_s3_n200`, `petite_a10_s4_n200`.
  40 cas au total. Raison : la variante tolérante du tour 2 passe les 34 cas
  d'origine du script mais échoue 4 de ces 6 nouveaux (voir itération de
  correction plus bas) ; le script doit couvrir les cas où elle casse.
- Non-régression stricte sur la version reçue : **40 cas réussis, écart max 0 à
  l'affichage** (`travail/nonreg_recu_strict.txt`), chemin portable inclus
  (0 instruction `ymm`).
- Non-régression tolérante (`--extra=-DSOSIE_ELAGUE`) sur la version reçue :
  **4 cas en échec** (`travail/nonreg_recu_tol.txt`) :

  | cas | écart max | valeur |
  |---|---|---|
  | `a10_s16_n300` | 2,4e-02 | pas 110, P |
  | `noncub_a10_14107` | 3,2e-01 | pas 180, P (réf. −1,9e-03, près de 0) |
  | `petite_a10_s3_n200` | 4,0e-02 | pas 160, P |
  | `petite_a10_s4_n200` | 8,1e-02 | pas 160, P |

  Ces 4 cas et ces écarts sont **identiques à `precedent/VERIF.md` §2/§5/§7**
  (reproduits par exécution directe des deux binaires, sortie déterministe). La
  fiche de relais du tour 2 (« écart max 5,0e-3, 34 cas à 1e-2 ») est donc
  contredite : le script du tour 2 ne contenait pas les cas longs 200-300 pas des
  fichiers `in.a10`/`in.param` ni la boîte non cubique 14×10×7 ; il passait sur
  ses 34 cas, mais pas sur l'ensemble pertinent.
- Mesure reçue contre origine, même série [recu_vs_origine], 5 exécutions
  alternées, CPU 6 :

  | Cas | origine `t_total` | recu `t_total` | gain |
  |---|---|---|---|
  | groupe | 8,126 s (CV 0,84 %) | 3,646 s (CV 1,21 %) | −55,1 % (×2,23) |
  | long | 36,091 s (CV 0,21 %) | 11,093 s (CV 0,55 %) | −69,3 % (×3,25) |

  Concordance avec `VERIF.md` §3 (8,064 → 3,639 ; 35,981 → 11,114) au bruit près.
  Bruit du jour : CV 0,8-1,2 % sur le cas du groupe (plus élevé que le tour 2,
  0,04-0,5 %) : le seuil de « concluant » est ~2,5 % sur le cas du groupe.
- Divergences constatées avec les documents reçus : la seule divergence
  substantielle est la non-régression tolérante (ci-dessus). Les gains annoncés
  du tour 2 (f7a0ca1 −3,9 % groupe / −1,6 % long) sont cohérents avec VERIF
  (−3,7/−4,0 % seul/à son rang).

## Calibration « groupes hors coupure » (avant itération)

Hypothèse testée : sauter le calcul du facteur pour un groupe de 4 paires
entièrement hors coupure (le facteur y est masqué à 0 de toute façon, donc le
saut est strict). Compteur de debug dans `interiorPairs` (copie `travail/calib`),
1 pas non affiché sur le cas du groupe :

- cristal (pas 1-4, liste initiale) : 3,02 % des groupes entièrement hors coupure,
  29,25 % entièrement dedans ;
- liquide (pas 21-24, après la 1ʳᵉ reconstruction) : **1,40 %** entièrement hors
  coupure, 32,5 % entièrement dedans.

Les paires hors coupure ne sont pas regroupées en fin de liste (l'ordre de la
liste suit les cellules du demi-voisinage, pas la distance) : le saut sans
réordonnancement ne gagnerait que ~1,4 % × (uops du facteur/uops du groupe) ≈
0,5 % de la boucle, sous le bruit. Pour qu'il soit rentable, il faudrait
réordonner la liste à la construction (paires hors coupure en fin de liste,
marquage par groupe), ce qui coûte un partitionnement par atome (~150 uops
entiers/atome, ≈ +30-60 % de `t_neigh`) ou un second vecteur de listes
(+250 Mo, padding doublé) : le gain net estimé (~−1 à −2 % de `t_total`) ne
compense pas le coût. **Piste abandonnée, par calibration.**

## Micro-mesures (tour 3)

Débit 256 bits, 8 chaînes indépendantes, CPU 7 (micro-benches
`travail/micro/div.c`, `travail/micro/cvt.c`) :

| instruction | cycles/inst |
|---|---|
| `vdivpd` (ymm) | 0,71 |
| `vdivps` (ymm) | 0,50 |
| `vrcpps` (ymm) | 0,35 |
| `cvtpd2ps` (ymm) | 1,01 |
| `cvtps2pd` (xmm) | 0,36 |

Le diviseur n'est **pas** un goulet : CQA le modélise à 8 cycles (modèle
RAPTOR_LAKE), la machine en fait un en ~0,7. L'hypothèse « remplacer `vdivpd`
par un inverse Newton-Raphson » (PLAN, piste 3) est morte d'office. Conséquence
: le modèle CQA de la boucle 22 (12,67) surévalue le calcul ; le goulet réel
n'est ni le diviseur ni (seul) les ports FMA.

## Itération 1 — retrait de `-DSOSIE_ELAGUE` (correction, commit `f646c8c`)

La variante tolérante reçue (`0a4345c`) échoue la non-régression tolérante sur
4 cas (phase R, §2) ; aucune peau (0,8 → 0,95) ne passe tous les cas avec un
gain mesurable (tente 0,9 et 0,95 : `noncub_a10_14107` échoue à 7,1e-02 dès
0,95). Le chemin par défaut (`cutoff + skin`) n'est pas modifié : retrait du
`#ifdef` dans `main.cpp` uniquement. Non-régression stricte post-correction :
**40 cas REUSSIE** (`travail/nonreg_noelague_strict.txt`). Série [hoist_f]
ensuite : la correction est sans effet sur le chemin par défaut (conforme : le
`#else` était déjà actif).

## Itération 2 — prefetch logiciel de `f[j]` (stricte, abandonnée, −2,1 %)

Hypothèse : les lectures dispersées de `f[j]` (4 par groupe, ~1,2 défauts L1/groupe)
auraient besoin d'un pré-chargement en tête de groupe. Version `travail/exp1`
(prefetch de `f[j0..j3]` juste après la lecture des indices) : physique
identique au bit (non-régression stricte), mais série [prefetch_f] :
`t_force` 2,846 contre 2,788 s (−2,1 %, concluant), `t_total` −1,5 %. Le
prefetch ajoute des uops de chargement sans aménager la fenêtre L1.
**Abandonnée** (les résultats sont dans `series.csv`, série `prefetch_f`).

## Itération 3 — `f[j]` chargé en tête de groupe (stricte, abandonnée, −2,0 %)

Hypothèse : dans la version reçue, la lecture de `f[j]` est fusionnée dans le
`fnmadd` de fin de groupe (zéro temps d'avance) ; l'émettre en tête de groupe
(donner ~30 cycles d'avance) devrait masquer la latence. Version `travail/exp3`
(4 `vmovapd` en tête, `fnmadd` sur registre) : le compilateur doit libérer 4
registres YMM (16 saturés) et hoïste 3 constantes vers la pile (FMAs à
opérande mémoire) — visible au désassembleur (`travail/cf_exp3.txt`). Physique
identique au bit (40 pas, `travail/exp3_40.txt`). Série [hoist_f] :
`t_force` 2,845 contre 2,788 s (**−2,0 %, concluant**), `t_total` 3,682 contre
3,624 s (−1,6 %). L'avantage du temps d'avance est mangé par les constantes en
pile (8 relectures L1/groupe + uops de plus). **Abandonnée.**

Diagnostic associé (`travail/exp2`, ne passe PAS la physique — f[j] n'est plus
mis à jour) : supprimer les 8 opérations mémoire `f[j]` (4 lectures + 4
écritures) accélère `t_force` de **17 %** (0,434 → 0,362 s sur 3 pas, CPU 7).
Les `f[j]` valent donc ~3,2 cycles/groupe sur les ~19 ; c'est le coût du RMW
dispersé, et ni le prefetch (itér. 2) ni le hoist (itér. 3) ne le masquent sans
coût compensatoire.

## Conclusion de la phase C — boucle de forces à sa limite structurelle

- Mesure directe : 158 017 072 entrées de liste = 39 504 268 groupes/éval ;
  cas long, `t_force` = 8,588 s sur 60 évals → **19,1 cycles/groupe** mesurés
  contre 12,67 (CQA, hypothèse « tout en L1 »).
- `perf stat` (2 pas) : 5,30 G chargements L1, 96 M défauts (1,8 %), 8,4 M
  défauts LLC ; soit **1,22 défauts L1/groupe** — les accès `x[j]`/`f[j]`
  dispersés ont une distance de réutilisation (fenêtre 27 cellules ≈ 400 Ko)
  qui déborde la L1 (48 Ko).
- Les trois tentatives de masquage de cette latence (prefetch, hoist, et le
  diviseur écarté par micro-mesure) ont échoué ou fait régresser.
- Le levier restant est **structurel** : accumulation par paires de cellules
  (fenêtre 2 cellules ≈ 16 Ko, dans la L1) ou liste complète ; chantier
  important, changement de l'ordre d'accumulation (contrôle non-régression
  complet requis). Référencé comme piste n° 1 du relais (§6 `RELAIS.md`).

## Phase finale — non-régression et séries de la version livrée

- Non-régression stricte de la version livrée : **40 cas REUSSIE**
  (`travail/nonreg_noelague_strict.txt`), après retrait de l'élagage.
- Séries finales [finale_tour3] (5 exécutions, CPU 6), médianes :

  | version | groupe `t_total` | long `t_total` | groupe `t_force` | long `t_force` |
  |---|---|---|---|---|
  | origine | 8,097 s (CV 0,33 %) | 36,154 s (0,31 %) | 6,904 s | 32,565 s |
  | recu | 3,635 s (0,46 %) | 11,093 s (0,30 %) | 2,788 s | 8,609 s |
  | livrée | 3,626 s (0,26 %) | 11,113 s (0,16 %) | 2,788 s | 8,623 s |

  Livrée contre origine : groupe −55,2 % (×2,23), long −69,3 % (×3,25).
  Livrée contre reçue : −0,2 % (groupe), +0,2 % (long) — non concluant,
  conforme (la correction ne touche pas le chemin par défaut).
