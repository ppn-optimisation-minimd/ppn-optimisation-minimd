# Critique du travail reçu (tour 1)

Ce document examine les 13 commits entre `origine` (02f9ea4) et la version reçue
`recu` = `tour1` (414d60d). Les preuves sont de trois natures : (a) le rapport de
vérification indépendante `precedent/VERIF.md`, qui recompile et remesure chaque
commit ; (b) mes propres mesures de la version reçue (série `recu_vs_origine`,
`docs/mesures/series.csv`) ; (c) la lecture du code au commit `recu` et les
extraits MAQAO / compteurs `perf` que j'ai produits (`docs/maqao/recu/`,
`travail/perf_recu_stat.txt`). Quand une affirmation n'est pas prouvée, elle est
écrite comme hypothèse.

## 0. Cadre : la version reçue est-elle saine ?

- Non-régression stricte relancée sur la version reçue : `python3
  docs/scripts/nonreg.py` → **34 cas réussis, écart maximal 0 à l'affichage**
  (`travail/nonreg_recu.txt`). Le chemin portable (`-march=x86-64`) est couvert
  (0 instruction `ymm`) et passe.
- Mesure reçue contre origine, même série, CPU 6, 5 exécutions alternées :

| Cas | origine | reçue | gain |
|---|---|---|---|
| groupe `t_total` | 8,120 s (CV 0,37 %) | 3,749 s (CV 0,42 %) | −53,8 % (×2,17) |
| long `t_total` | 36,097 s (CV 0,14 %) | 11,304 s (CV 2,3 %) | −68,7 % (×3,19) |

Le cas long de la reçue a un CV de 2,3 % à cause d'une exécution à 11,88 s
(3/5) ; la médiane reste cohérente avec `VERIF.md` (11,217 s). Le gain global
annoncé est donc confirmé. Les temps par version sont comptés correctement :
`t_force` + `t_neigh` + `t_other` = `t_total` dans la ligne `PERF_SUMMARY`.

## 1. c01 `9d3ac3c` — force de Lennard-Jones sans branchement

- **Exactitude :** juste. Le masque entier `keepIf` reproduit la condition
  `r2 >= rc² → 0`, et une paire hors coupure ajoute exactement +0. La catégorie
  stricte est correcte (nonreg, écart 0). Le chemin scalaire conserve en plus
  l'exclusion `r2 > 0`, ce qui est cohérent.
- **Gain :** confirmé. `VERIF.md` §4 : −4,2 % à son rang (annoncé −4,2 %), et
  cas long −36,9 % (annoncé −36,9 %). C'est le gain le plus important du cas
  long, avec une explication mécaniste solide : suppression de ~2,4 G erreurs de
  prédiction par exécution longue (`docs/perf/it01_stat.txt` de la fiche). Vaut
  largement la complexité (10 lignes).
- **Explication :** juste, et remarquablement étayée : `perf stat` (erreurs de
  prédiction 2 377 M → 357 M) prouve la cause réelle, que MAQAO ne pouvait que
  suggérer (« 4 execution paths »). La distinction cristal/liquide par la mesure
  du temps par pas est également juste.
- **Verdict : garder.** C'est la démonstration la plus claire de la valeur de la
  mesure hors MAQAO.

## 2. c02 `90056f0` — noyau AVX2, 4 voisins par registre

- **Exactitude :** juste sur les cas testés (nonreg stricte, écart 0 à
  l'affichage). Les arrondis diffèrent (transposition, masque), restent sous
  1e-6. Le chemin portable est conservé et testé. La complétion de `Vec3` à 32
  octets est un choix cohérent mais coûteux en mémoire (+11 %), assumé.
- **Gain :** confirmé : `VERIF.md` −33,0 % (annoncé −32,2 %). Le gain est réel
  mais **inférieur à la promesse de CQA** (×3,13 annoncé sur la boucle, ×1,6
  mesuré) : la fiche le dit honnêtement. L'effet de bord (`t_other` +48 %) est
  documenté et corrigé en partie par c03.
- **Explication :** juste sur le principe (AVX2 manuel, écritures dispersées
  impossibles). La fiche reconnaît que CQA a surestimé le gain.
- **Verdict : garder.** C'est le gain structurel du tour.

## 3. c03 `c29534e` — opérations de `Vec3` sur les 4 composantes

- **Exactitude :** juste (la 4ᵉ composante reste nulle ; `dot` reste sur 3).
- **Gain : annoncé −1,1 %, non confirmé par la vérification indépendante.**
  `VERIF.md` §4 : « à son rang » −0,3 % (non concluant), « retiré » −0,0 %
  (non concluant). C'est une critique factuelle : le gain vanté dans la fiche
  (et repris dans le rapport) n'existe pas au-delà du bruit. Le mécanisme
  annoncé (« Vectorization Ratio 100 → 87-89 % ») est lui-même contredit par le
  CQA de `VERIF.md` §6 sur la version livrée, où les boucles d'intégration sont à
  100 %. Autrement dit, c03 corrige peut-être un effet transitoire de c02, mais
  une fois c02 en place, le gain est nul.
- **Explication :** partiellement juste (les opérateurs sur 3 composantes
  empêchaient une instruction par vecteur) mais l'ampleur est surévaluée.
- **Verdict : garder** (code plus simple et plus régulier, aucun coût mesuré),
  mais **requalifier** : gain nul dans la version livrée, ne pas le compter dans
  le bilan.

## 4. c04 `60a1882` — listes complétées à un multiple de 4, boucle unique

- **Exactitude :** juste. La complétion par « i lui-même » donne des paires de
  distance nulle sans contribution. Le mécanisme `i += n == first[i+1]` exige des
  listes de longueur multiple de 4 et ≥ 4 : c'est garanti par
  `list.neighbors.resize(..., max(4, …4))` (neighbor.cpp). Vérifié sur les
  petites boîtes (où un atome peut être voisin de plusieurs images) et les
  boîtes non cubiques.
- **Gain :** confirmé, `VERIF.md` −3,0 % (annoncé −2,6 %).
- **Explication :** juste (suppression de la fin de boucle par atome, mal
  prédite). La métrique CQA « 4 chemins » est correctement interprétée, et le
  lien avec `perf branch-misses` est donné.
- **Verdict : garder.** Astuce de structure de données bien expliquée.

## 5. c05 `f3b7a53` — candidats préparés une fois par cellule

- **Exactitude :** juste. `CellNeighborhood::prepare` réordonne les intervalles
  sans décalage en un seul tableau ; l'ordre des indices produits est le même
  (mêmes intervalles, même ordre), donc la liste est identique. Les places de
  débordement sont neutralisées (`out[0..2] = 0`). Attention vérifiée : la
  lecture de `candidates[size..size+2]` par `findAmong` reste dans le tampon
  (`candidates + 8` alloué).
- **Gain :** confirmé, `VERIF.md` −2,4 % (annoncé −2,3 %).
- **Explication :** juste et bien reliée à la mesure (`findWithin` : 1,42 s
  hors de sa boucle sur 2,73 s, donc coût des appels/redémarrages).
- **Verdict : garder.**

## 6. c06 `ec341af` — balayage des candidats en AVX2

- **Exactitude :** juste. La table de compaction `pshufb` + masque 4 bits est
  correcte ; le masque de fin de tampon `15 >> max(0, 4-(size-k))` élimine les
  candidats au-delà de `size`. Lecture de `candidates[k..k+3]` toujours dans le
  tampon grâce au débordement de 7 places.
- **Gain :** confirmé, `VERIF.md` −2,6 % (annoncé −2,5 %).
- **Explication :** juste. CQA annonçait 5,67 cycles, la fiche ne s'y fie pas
  aveuglément.
- **Verdict : garder.**

## 7. c07 `8657493` — fusion de deux demi-pas de vitesse

- **Exactitude :** juste, y compris le cas « pas affiché » où l'on garde deux
  parcours séparés (les vitesses doivent être affichées à la fin du pas). La
  catégorie stricte est correcte : deux `+= 0.5 dt f` consécutifs sont identiques
  à deux passes séparées.
- **Gain :** confirmé, `VERIF.md` −2,3 % (annoncé −2,6 %). Gain légèrement
  inférieur, cohérent.
- **Explication :** juste ; l'indice est un calcul de trafic mémoire, MAQAO ne le
  donnait pas (les boucles étaient déjà 100 % vectorisées). Bon exemple de
  critique de MAQAO.
- **Verdict : garder.**

## 8. c08 `31f576e` — remise à zéro de `f` par l'intégration

- **Exactitude :** juste **par contrat** : `computeForces` attend `f` nul. Ce
  contrat est tenu par trois endroits (intégration, `advancePositions` pour le
  premier pas et les pas affichés, `NeighborList::build`). Vérifié par
  construction : au premier pas `advancePositions` remet `f` à zéro ; aux pas
  suivants `advanceVelocitiesThenPositions` le fait ; après un pas affiché
  `advancePositions` le fait ; un pas de reconstruction le fait aussi. Le
  contrat est fragile mais correct, et documenté (`force.hpp`).
- **Gain :** confirmé, `VERIF.md` −2,0 % (annoncé −2,1 %).
- **Explication :** juste (suppression d'un parcours du tableau `f`).
- **Verdict : garder**, en notant la fragilité du contrat (une future
  modification qui ajoute un `computeForces` sans passer par ces chemins
  casserait silencieusement les résultats).

## 9. c09 `bfdc6c3` — préparation sans `resize`/`iota` par intervalle

- **Exactitude :** juste. Le tampon n'est redimensionné que s'il est trop petit.
  L'écriture par blocs de 8 avec débordement contrôlé est sûre.
- **Gain :** confirmé, `VERIF.md` −4,2 % à son rang, et même −4,8 % « retiré »
  de la version livrée. C'est le gain le plus élevé après c02 et c10, pour un
  changement modeste : le coût des `vector::resize`/`iota` par intervalle était
  bien plus grand qu'il n'y paraît.
- **Explication :** juste ; CQA avait pointé les « 258 chemins » et le
  « slowdown caused by scalar integer instructions ».
- **Verdict : garder.**

## 10. c10 `747dd76` — noyau : différences par voisin, `fnmadd`

- **Exactitude :** juste (nonreg, écart 0). Le calcul de `factor_k × d_k` avec
  `factor_k` répliqué par `vpermq` et un `fnmadd` par voisin est correct ; les
  voisins d'un groupe sont distincts, donc les `f[j]` ne se recouvrent pas, sauf
  les places de complément qui désignent `i` (et retranchent 0).
- **Gain :** confirmé, `VERIF.md` −9,4 % (annoncé −9,3 %).
- **Explication :** juste, et appuyée sur l'occupation des ports (CQA). La fiche
  signale honnêtement l'échec de la variante it10a (diffusion par la mémoire) et
  l'explique par des relectures bloquées — cohérent avec `perf`.
- **Verdict : garder.** Meilleur gain de la seconde moitié du tour.

## 11. c11 `f2d9598` — facteur avec w = σ²/r², complément sans masque

- **Exactitude :** globale juste, mais **deux points méritent d'être signalés** :
  1. l'usage de `tiny = σ²·2⁻⁶⁴` ajouté à `r²` fait que les places de complément
     ont un `r² = tiny < rc²` : dans `pairFactors`, `inside` est **vrai** pour
     elles, et le facteur est **fini mais énorme**. La force ajoutée est nulle
     uniquement parce que `d = 0`. Ce n'est correct que parce que les places de
     complément ont exactement `d = 0`. Le commentaire du code le dit ; c'est
     vérifié par la non-régression. Pour l'énergie/viriel un second masque
     `r2 > tiny` est conservé, donc `inside` seul ne suffit pas : l'affirmation
     « le second test et son masque disparaissent » (RAPPORT §5) est **partielle**
     (le masque subsiste pour l'énergie et le viriel, ce que le code montre).
  2. Une paire réelle à `r < 2^-32 σ` serait traitée comme un complément
     (énergie nulle) — impossible avec ce potentiel, documenté.
- **Gain :** confirmé, `VERIF.md` −4,0 % (annoncé −3,6 %).
- **Explication :** juste sur la réécriture algébrique ; la simplification du
  masque est réelle pour la force, moins complète pour les sommes.
- **Verdict : garder**, mais corriger la formulation du rapport (masque conservé
  pour U et le viriel).

## 12. c12 `9a503a9` — paires à travers les bords en AVX2

- **Exactitude :** juste. Les paires `(0,0,image nulle)` de complétion ont
  `d = 0`, donc `r² = tiny` et force nulle ; le résultat est identique. Un atome
  pouvant revenir plusieurs fois dans un groupe, `applyPair` relit `f` après
  chaque écriture : correct, mais impose une dépendance mémoire (voir plus bas).
- **Gain :** confirmé, `VERIF.md` −1,1 % (annoncé −1,0 %).
- **Explication :** juste, mais la fiche reconnaît que CQA promettait ×2,2 pour
  ×1,37 mesuré (paires de faces opposées hors cache). Bonne critique de CQA.
- **Verdict : garder.**

## 13. c13 `414d60d` — relecture

- **Exactitude :** sans effet sur les calculs. La réserve de la liste
  (`reservePairs`) est une amélioration de robustesse à faible densité.
- **Gain :** nul (annoncé sans gain, `VERIF` +0,0 % n.c.).
- **Verdict : garder** (documentation utile).

## 14. Critique de la démarche

**Points forts.**
- Chaque commit a un indice explicite et, pour la plupart, une mesure `perf` ou
  CQA chiffrée. Les échecs sont documentés (it10a, it13, it14, it15) avec leur
  mesure, ce qui a une vraie valeur.
- La distinction entre ce que MAQAO voit et ce qu'il ne voit pas (erreurs de
  prédiction, trafic mémoire, dépendances) est faite à plusieurs endroits, et
  correctement.
- Les catégories strictes sont respectées et vérifiées sérieusement.

**Points faibles, avec preuve.**
1. **Le gain de c03 est annoncé à −1,1 % alors que la vérification indépendante
   le trouve nul (−0,3 % puis −0,0 %, non concluants).** La fiche et le rapport
   reprennent le chiffre annoncé sans le corriger. `VERIF.md` §4.
2. **La piste la plus forte restante est laissée de côté.** Le tour se termine
   sur « simple précision estimée −15 à −25 % sur `t_total`, hors mesure
   officielle ». Or les variantes tolérantes (`-D`) font partie du dispositif
   demandé. Ne pas l'implémenter, ni même la mesurer, laisse le plus gros gain
   potentiel non instruit. C'est la principale limite du tour.
3. **« Aucun levier identifié » sur la boucle de forces est trop rapide.** CQA
   annonce 12,83 cycles par groupe de 4 paires ; mes compteurs `perf` sur la
   version reçue (`travail/perf_recu_stat.txt`, cas long) donnent 65,1 G cycles
   pour ~8,8 s de `t_force`, soit ≈ 19-20 cycles par groupe (à ~38-42 M groupes
   par pas). L'écart de ~6 cycles/groupe n'est pas expliqué par les
   « variantes de diagnostic » du tour. Les compteurs montrent **1,55 G défauts
   L1** (3,1 % des 50,4 G chargements) et 82 M défauts LLC : la mémoire n'est pas
   gratuite. L'affirmation « x[j] hors L1 ≈ 0 % » ne couvre pas les lectures-
   écritures `f[j]`, qui sont l'accès dispersé dominant. **Hypothèse** : le
   goulot résiduel est un mélange ports FMA/shuffle (CQA 12,83) + attente mémoire
   sur `f[j]`.
4. **L'arrêt sur « trois échecs consécutifs » (it13, it14, it15) est un critère
   discutable ici** : it13 est une variante de diagnostic (pas une vraie piste),
   it14/it15 ne touchaient que la construction de liste. Aucune des trois ne
   visait la boucle de forces, qui reste 66 % du temps. L'arrêt a donc été
   déclenché par des pistes secondaires, alors que la piste principale
   (tolérante) n'avait pas été essayée.
5. **Mesures par séries séparées** : les gains par itération sont mesurés dans
   des séries différentes, souvent à des jours différents. C'est acceptable (la
   référence est remesurée dans chaque série) mais les CV du cas du groupe
   (0,2-0,4 %) rendent certains « gains » de 1 % fragiles ; c03 en est un
   exemple. La série finale, elle, est propre.
6. **Exactitude au-delà de 200 pas non vérifiée** : la fiche le reconnaît. Pour
   les commits stricts, le risque est faible (mêmes formules aux arrondis près),
   mais les sommes réordonnées et `tiny` font diverger les trajectoires à long
   terme. Aucune variante tolérante n'ayant été livrée, le contrôle physique
   n'était pas requis, mais il le deviendra si j'en ajoute une.

**Conclusion de la critique.** Les 13 commits sont globalement justes et bien
mesurés ; un seul gain (c03) n'est pas confirmé. Le code est propre, portable et
testé. La faiblesse n'est pas la qualité des optimisations reçues, mais le
périmètre : la piste tolérante n'a pas été explorée et le goulot résiduel de la
boucle de forces a été déclaré introuvable un peu vite. C'est là que je vais
travailler.
