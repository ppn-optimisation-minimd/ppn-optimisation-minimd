# Critique du travail reçu (tour 2)

Ce document examine les 3 commits du tour 2 entre la version reçue du tour 2
départ `tour1` (414d60d) et `recu` (6c03383) : `f7a0ca1`, `0a4345c`, `6c03383`.
Les 13 commits du tour 1 (9d3ac3c → 414d60d) ont été critiqués dans
`precedent/docs/CRITIQUE.md` et ne sont pas rejugés ici ; seuls les faits qui
importent pour la version livrée sont repris. Les preuves sont de quatre
natures : (a) le rapport de vérification indépendante du tour 2
(`precedent/VERIF.md`) ; (b) mes propres mesures (séries de
`docs/mesures/series.csv`) ; (c) ma propre non-régression (40 cas, script
complété, `travail/nonreg_recu_*.txt`) ; (d) la lecture du code au commit `recu`
et les extraits MAQAO / compteurs `perf` produits (`travail/ov3_extract/`,
`travail/ov_recu3.log`). Quand une affirmation n'est pas prouvée, elle est
écrite comme hypothèse.

## 0. Cadre : la version reçue est-elle saine ?

- Non-régression stricte relancée sur la version reçue : **40 cas réussis,
  écart maximal 0 à l'affichage** (`travail/nonreg_recu_strict.txt`), chemin
  portable inclus (0 instruction `ymm`). Le chemin par défaut est sain.
- Non-régression tolérante (`-DSOSIE_ELAGUE`) : **4 cas en échec**
  (`travail/nonreg_recu_tol.txt`) : `a10_s16_n300` (2,4e-02),
  `noncub_a10_14107` (3,2e-01), `petite_a10_s3_n200` (4,0e-02),
  `petite_a10_s4_n200` (8,1e-02). Ces 4 cas et ces écarts reproduisent
  exactement `precedent/VERIF.md` §2/§7. La fiche de relais du tour 2
  (« écart max 5,0e-3, 34 cas à 1e-2 ») est contredite : le script de
  non-régression du tour 2 ne contenait pas 4 de ces 6 cas longs ; il passait
  sur ses 34 cas, pas sur l'ensemble pertinent. C'est le fait majeur du tour.
- Mesure reçue contre origine, même série [recu_vs_origine], CPU 6, 5
  exécutions alternées :

| Cas | origine `t_total` | recu `t_total` | gain |
|---|---|---|---|
| groupe | 8,126 s (CV 0,84 %) | 3,646 s (CV 1,21 %) | −55,1 % (×2,23) |
| long | 36,091 s (CV 0,21 %) | 11,093 s (CV 0,55 %) | −69,3 % (×3,25) |

Concordant avec `VERIF.md` §3 (8,064 → 3,639 ; 35,981 → 11,114) au bruit près.
Le gain global annoncé est confirmé ; les seules questions sont le détail de
chaque commit et la santé de la variante tolérante.

## 1. c01 `f7a0ca1` — boucle de forces imbriquée, `f[i]` en registre

- **Exactitude :** juste. Le code (force.cpp) parcourt les atomes puis leurs
  groupes de 4 voisins ; `f[i]` est chargé une fois, accumulé dans `__m256d fi`,
  réécrit une fois. Aucun changement d'ordre d'accumulation : chaque atome
  reçoit la même somme, dans le même ordre interne. Non-régression stricte :
  écart 0 (ma mesure et `VERIF.md` §2, tous les cas à son rang).
- **Gain :** confirmé. `VERIF.md` §4 : −3,7 % seul, −4,0 % à son rang (annoncé
  −3,9 % groupe / −1,6 % long) ; ma série finale [finale_tour3] : livrée 3,626 s
  contre 8,097 s pour l'origine (×2,23), cohérent. Le mécanisme est réel et
  vérifié au désassembleur : avant, un chargement + un magasin + une addition de
  `f[i]` par groupe (dépendance mémoire entre groupes d'un même atome) ; après,
  trois uops retirés et la dépendance brisée.
- **Explication :** juste et correctement étayée (CQA boucle 21 : 68 uops dont
  les uops `f[i]` ; `llvm-mca` 19,2 cycles ; topdown core-bound 34 %).
- **Verdict : garder.** C'est le seul gain code du tour 2, et il est honnête.

## 2. c02 `0a4345c` — `-DSOSIE_ELAGUE` : peau de la liste réduite à 80 %

- **Exactitude : hors spec, échec de la non-régression tolérante.** La variante
  construit la liste avec `cutoff + 0,8·skin` au lieu de `cutoff + skin` :
  les paires qui entrent dans le rayon de coupure entre deux reconstructions
  (toutes les 20 pas) sont manquées. Mes non-régression : 4 cas à 1e-2 en échec
  (table §0), dont un à 3,2e-01 ; identiques à `VERIF.md` §2/§5/§7. Le
  « contrôle physique 2000 pas » de la fiche (écart ≤ 0,4 écart-type sur les
  moyennes T/U/P) est vrai mais ne remplace pas la non-régression : il mesure
  des moyennes sur 2 000 pas d'un cas unique, pas l'écart trajectoire par cas.
  La fiche annonçait « écart max 5,0e-3, 34 cas à 1e-2 » : faux, car le script
  du tour 2 ne couvrait pas les 4 cas où la variante casse (cas longs 200-300
  pas de `in.a10`/`in.param`, boîte non cubique 14×10×7).
- **Gain :** non concluant, même en admettant la variante. `VERIF.md` §4 :
  +0,1 % (n.c.) seul, +0,1 % (n.c.) à son rang, −0,0 % (n.c.) retiré. L'annonce
  « long −2,5 %, groupe −0,6 % n.c. » n'est pas confirmée par la vérification
  indépendante.
- **Correction apportée :** retirée (commit `f646c8c`). Aucune peau testée
  (0,8, 0,9, 0,95) ne passe les 40 cas de non-régression tolérante avec un gain
  mesurable : à 0,95 le cas `noncub_a10_14107` échoue encore à 7,1e-02
  (`travail/elague_95`). Le gain potentiel (quelques % de `t_neigh` et de
  `t_force`) ne justifie pas l'erreur ; et le chemin par défaut
  (`cutoff + skin`) n'est pas affecté par le retrait, ce qui a été vérifié
  (sorties bit-identiques à 40 pas, série [hoist_f]).
- **Verdict : retirée.** C'est le seul point dur de la critique du tour 2 :
  une variante tolérante livrée hors de la tolérance autorisée, avec un contrôle
  insuffisant et une annonce non conforme.

## 3. c03 `6c03383` — relecture (commentaire, README)

- **Exactitude :** sans effet sur les calculs (commentaires + README).
  Non-régression stricte : écart 0.
- **Gain :** nul (annoncé sans gain ; `VERIF.md` §4 +0,1 % n.c.).
- **Verdict : garder** (documentation utile ; la variante tolérante y est
  décrite, ce qui était exact à l'époque du commit).

## 4. Critique de la démarche

**Points forts.**
- Le gain de c01 est réel, mesuré dans sa propre série, et son mécanisme est
  démontré au désassembleur et par CQA ; c'est une optimisation propre et
  stricte.
- La variante tolérante (c02) était dans le périmètre demandé (le tour 1 l'avait
  laissée de côté, et la critique du tour 2 le signalait) : la direction est
  bonne, c'est l'exécution qui est en défaut.
- Les documents sont complets et les mesures reproductibles : j'ai reproduit
  les chiffres de `VERIF.md` et de la fiche de relais au bruit près.

**Points faibles, avec preuve.**
1. **La variante tolérante échoue sa propre non-régression et n'a pas été
   détectée.** Cause : le script de non-régression du tour 2 (34 cas) ne
   couvrait pas les 6 cas de `VERIF.md` où la variante casse ; la sortie
   `nonreg_final_tol.txt` du tour 2 (2,5e-04 sur un cas à 100 pas) est
   incompatible avec `VERIF.md` (3,2e-01 sur un cas à 200 pas) pour le même
   binaire déterministe — d'où la nécessité de compléter le script (40 cas,
   fait dans `docs/scripts/nonreg.py`).
2. **Le gain annoncé de c02 (long −2,5 %) n'est pas confirmé** par la
   vérification indépendante (+0,1 % n.c. à son rang) ; il n'existe pas en
   pratique, comme le montre aussi ma mesure (livrée 11,113 s contre
   11,093 s pour la reçue sans élagage au bruit près).
3. **Le diagnostic « la boucle de forces n'a plus de levier » du tour 2 est
   trop fort.** Mes compteurs (phase B, `docs/analyse.md`) : 19,1 cycles par
   groupe mesurés contre 12,67 selon CQA, 1,22 défauts L1 par groupe, et
  l'écriture dispersée `f[j]` vaut ~3,2 cycles par groupe (17 % de `t_force`,
  diagnostic exp2). Le goulot est un mélange ports FMA/mélanges et attente
  mémoire ; il n'est pas « introuvable », il est **structurel** (la formulation
  en paires d'atome, avec accumulation dans `f`, ne permet pas de mettre la
  fenêtre de travail dans la L1). Le tour 2 avait listé les pistes (cell-pair,
  SoA) mais ne les avait pas instruites ; ce tour le fait (phase C, échecs
  documentés) et classe cell-pair comme chantier principal.
4. **Le contrôle physique ne suffit pas.** Il est nécessaire (système
  chaotique, la dérive ne suffit pas à prouver la compatibilité) mais
  insuffisant : 4 cas déterministes à 200-300 pas contredisent directement le
  « ≤ 0,4 écart-type ». La non-régression trajectoire est le juge ; le contrôle
  physique est un complément.

## 5. Un verdict par commit reçu (16)

Les 13 commits du tour 1 (détail dans `precedent/docs/CRITIQUE.md`) :

| Commit | Sujet | Verdict | Preuve |
|---|---|---|---|
| `9d3ac3c` | force sans branchement | gardée | VERIF tour 1 −4,2 % ; `perf` −85 % d'erreurs de prédiction |
| `90056f0` | noyau AVX2, 4 voisins/registre | gardée | VERIF tour 1 −33,0 % |
| `c29534e` | Vec3 sur 4 composantes | gardée, gain nul | VERIF tour 1 −0,3 % puis −0,0 % (n. c.) |
| `60a1882` | listes multiples de 4 | gardée | VERIF tour 1 −3,0 % |
| `f3b7a53` | candidats préparés par cellule | gardée | VERIF tour 1 −2,4 % |
| `ec341af` | balayage des candidats en AVX2 | gardée | VERIF tour 1 −2,6 % |
| `8657493` | fusion des deux demi-pas | gardée | VERIF tour 1 −2,3 % |
| `31f576e` | `f` remis à zéro par l'intégration | gardée, contrat fragile | VERIF tour 1 −2,0 % ; trois chemins vérifiés |
| `bfdc6c3` | préparation sans `resize`/`iota` | gardée | VERIF tour 1 −4,2 % |
| `747dd76` | noyau : `fnmadd`, différences par voisin | gardée | VERIF tour 1 −9,4 % |
| `f2d9598` | facteur avec w = σ²/r² | gardée, masque conservé pour U/viriel | VERIF tour 1 −4,0 % |
| `9a503a9` | paires de bords en AVX2 | gardée | VERIF tour 1 −1,1 % |
| `414d60d` | relecture | gardée | sans effet (+0,0 %) |

Les 3 commits du tour 2 (détail dans les §1-3 ci-dessus) :

| Commit | Sujet | Verdict | Preuve |
|---|---|---|---|
| `f7a0ca1` | boucle de forces imbriquée, `f[i]` en registre | gardée | §1 : VERIF −3,7/−4,0 %, nonreg écart 0 |
| `0a4345c` | `-DSOSIE_ELAGUE` (peau à 80 %) | **retirée** (`f646c8c`) | §2 : nonreg tolérante 4 échecs, gain n. c. |
| `6c03383` | relecture (commentaire, README) | gardée | §3 : sans effet |

**Conclusion de la critique.** 13 commits du tour 1 + c01 et c03 du tour 2 sont
justes, mesurés et confirmés ; c02 est retiré (hors spec, gain non concluant).
La version livrée est la version reçue, corrigée de la seule anomalie. Le
goulot restant de la boucle de forces est documenté (19,1 cycles/groupe, 6,4
cycles d'écart mémoire) et les tentatives de ce tour sont dans `docs/JOURNAL.md`
(prefetch, hoist, diviseur : toutes sans gain).
