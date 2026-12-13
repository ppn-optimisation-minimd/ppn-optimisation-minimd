# Étape 6 : relais de critique entre LLM sur sosieMD

Le sosieMD naïf (C++17, un seul thread) est optimisé tour à tour par plusieurs LLM. Chaque tour reçoit le code et les documents du précédent, sans savoir de quel modèle ils viennent, et doit en faire la critique avant d'optimiser. Après chaque tour, une vérification indépendante recompile, teste et remesure tout.

| Tour | Modèle | Prompt | Durée | Commits |
|---|---|---|---|---|
| 1 | Claude Opus 5.5 | `prompts/etape6_relais_A.txt` | environ 4 h 30 | 13 (stricts) |
| 2 | DeepSeek V4.1 Flash (high) | `prompts/etape6_relais_B.txt` | 1 h 30 | 3 (2 stricts, 1 tolérant) |
| 3 | Qwen 3.8 27B (xhigh) | `prompts/etape6_relais_B.txt` | 2 h 30 | 1 (correction) |
| 4 | Claude Opus 5.5, conversation neuve | `prompts/etape6_relais_B.txt` | 1 h 40 de travail | 6 (4 stricts, 2 corrections) |
| bilan | même conversation que le tour 4 | `prompts/etape6_bilan.txt` | 7 min | — |

## Résultat

![Évolution des temps](graphiques/evolution_relais.png)

Le graphique reprend la vérification de la fin de chaque tour (médianes, CPU 6 réservé). Les gains qu'il indique sont calculés par rapport à l'origine mesurée au tour 4. Les rapports `VERIF_tourN.md` calculent chaque gain par rapport à l'origine de leur propre série, d'où des écarts de 0,1 à 0,3 point.

| Version | Cas du groupe | Cas long |
|---|---|---|
| origine | 8,11 s | 36,10 s |
| version finale (tour 4) | **3,25 s (−60,0 %, ×2,50)** | **9,90 s (−72,6 %, ×3,65)** |

- **Stricte de bout en bout.** Toutes les optimisations de la version finale donnent T, U et P identiques à l'origine (écart 0). La seule variante tolérante, au tour 2, sortait de la tolérance de 1 % et a été retirée au tour 3.
- **Mêmes entrées et sorties.** Le contrôle final porte sur 31 cas, en natif et en portable, y compris les entrées invalides. Dans tous les cas, la sortie, les codes de retour et les messages d'erreur sont identiques (`verification/CONTROLE_FINAL.md`).
- **Bilan :** `BILAN.md`, écrit par le modèle du dernier tour à partir des rapports de vérification.

## Contenu

- `BILAN.md` : synthèse du relais (évolution, optimisations, critiques, annonces contre mesures, limites, apport du relais).
- `tours/tourN/` : travail de chaque tour, tel que livré par le modèle.
  - `docs/` : plan, journal, analyses, `CRITIQUE.md` (critique du tour reçu, à partir du tour 2), rapport, fiche de relais `RELAIS.md`, mesures, extraits MAQAO, scripts, graphique.
  - `commits.txt` : les commits du tour, avec leur catégorie.
  - `modifications.diff` : le code changé pendant le tour.
- `verification/` : la vérification indépendante.
  - `VERIF_tourN.md` : rapport de chaque tour. Il couvre la compilation et la non-régression de chaque commit, les mesures, chaque commit mesuré seul, à son rang et retiré, les variantes tolérantes avec contrôle physique, ONE-View avant et après, les écarts avec la fiche de relais et l'anonymat.
  - `tourN/graphiques/` : temps à chaque commit (`rang.png`) et gains par commit (`gains.png`).
  - `tourN/mesures/` : séries brutes.
  - `CONTROLE_FINAL.md` : entrées et sorties de la version finale contre l'origine.
  - `scripts/` : bac à sable et lancement (`lancer.sh`), enchaînement automatique (`enchainer.sh`), préparation et rapatriement des tours, vérification (`verifier_tour.py`, `controle_final.py`).
- `code/` : la version finale de sosieMD (tour 4), compilable avec `make`.
- `prompts/` : les trois textes envoyés aux modèles (prompt A au tour 1, prompt B aux tours 2 à 4, demande de bilan).

Les expériences ONE-View complètes de la vérification (environ 100 Mo par tour) restent sur la machine de mesure. Leurs résumés sont dans chaque `VERIF_tourN.md`, au § 6.

## Conditions

- **Machine :** processeur à 8 cœurs performants et 16 économes, sans AVX-512 ; GCC 16.2.1 ; options de compilation du groupe (`-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`).
- **Mesures :** sur le CPU 6, réservé par cgroups (aucun autre processus utilisateur), en séries alternées de 5 à 7 exécutions.
- **Bac à sable des modèles :** sans réseau, hors des CPU de mesure ; outils GCC, clang, `llvm-mca`, `perf`, `valgrind`, `objdump`, `gdb` et MAQAO.
- **Incidents :**
  - la nuit du 12 au 13 décembre, une erreur de lancement de MAQAO dans la vérification du tour 1 a retardé le tour 2 d'environ 6 h ;
  - au tour 4, la limite d'usage de Claude a interrompu le modèle de 16 h 11 à 19 h 20, et l'enchaînement a repris seul.
