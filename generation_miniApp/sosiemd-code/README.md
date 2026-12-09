# sosieMD avec le code

Trois versions de sosieMD écrites par trois LLM, pour l'étape 2 du projet, qui avaient sous les yeux le code de miniMD :

| Variante | Ce que le LLM a reçu | Périmètre |
|---|---|---|
| [sosiemd/](../sosiemd/) | le code de miniMD | tout miniMD `ref` (EAM, MPI, OpenMP…), un seul modèle (Claude Fable 5) |
| `sosiemd-code/` | le code de miniMD et un exécutable compilé | Lennard-Jones, un thread, un processus |
| [sosiemd-naif/](../sosiemd-naif/) | une spécification complète : formules, générateur aléatoire, réseau de départ, schéma d'intégration, valeurs attendues | Lennard-Jones, un thread, un processus |
| [sosiemd-dummy/](../sosiemd-dummy/) | le concept seul, en langage courant | Lennard-Jones, un thread, un processus |

Les trois dernières variantes ont le même cadre, la même interface et les mêmes trois modèles : seule change la source d'information. Le prompt est le même pour les trois versions de ce dossier : [PROMPT.txt](PROMPT.txt).

| Dossier | Modèle | Lignes de C++ | Script de contrôle |
|---|---|---|---|
| [qwen-3.8-27b/](qwen-3.8-27b/) | Qwen 3.8 27B (ROMEO) | 647 (1 fichier) | `valider.sh` |
| [deepseek-v4.1-flash/](deepseek-v4.1-flash/) | DeepSeek V4.1 Flash (ROMEO) | 1 107 (3 fichiers) | `valider.sh` |
| [claude-opus-5.5/](claude-opus-5.5/) | Claude Opus 5.5 | 636 (9 fichiers) | `valider.sh` |

Pour comparaison, miniMD `ref` compte 6 571 lignes, dont une grande partie hors de ce périmètre (EAM, MPI, OpenMP, fichiers de données).

Chaque dossier contient ce que le LLM a écrit, sans modification humaine, plus une fiche `PROVENANCE.md` ajoutée après coup. `in.param_analyse` leur était fourni : c'est le même fichier que pour le naïf.

## Ce que le LLM a reçu

- `PROMPT.txt` et `in.param_analyse` ;
- un dossier `miniMD/`, non reproduit ici : la variante `ref` du dépôt officiel [Mantevo/miniMD](https://github.com/Mantevo/miniMD) au commit `2662065` (4 mars 2025), qui est celui du sous-module [baseline/](../../baseline/) du dépôt, avec le `Makefile.openmpi` du groupe et l'exécutable `miniMD_openmpi` compilé à partir de cette copie. Pas de variantes `kokkos` ni `target`, aucun rapport MAQAO.

Le prompt demande de reproduire le cas Lennard-Jones de miniMD sur un thread et un processus, avec les mêmes valeurs de T, U et P, en écrivant son propre code sans recopier celui de miniMD. Il reprend le cadre, l'interface et le critère de réussite du naïf (identique au pas 0, écart relatif inférieur à 1e-5 ensuite), sans formules ni valeurs attendues : le modèle lit le code et lance miniMD lui-même.

## Compiler et lancer

Dans chacun des dossiers :

```bash
make
./sosieMD -s 100      # cas du groupe : 4 millions d'atomes, 20 pas
MINIMD=/chemin/vers/miniMD_openmpi ./valider.sh    # compare à miniMD
```

`valider.sh` a besoin d'un exécutable de miniMD `ref`, par exemple celui du sous-module [baseline/](../../baseline/) compilé avec `make openmpi` dans `baseline/ref/`. Les cas de validation sont assez courts pour que les options de compilation de miniMD ne changent pas les valeurs affichées.

Périmètre : Lennard-Jones, un processus, un thread. Ni MPI ni OpenMP.

## Conditions de génération

| | Qwen 3.8 27B | DeepSeek V4.1 Flash | Claude Opus 5.5 |
|---|---|---|---|
| Outil | opencode 1.19.6 | opencode 1.19.6 | Claude Code 2.1.339 |
| Niveau de réflexion | `xhigh` | `high` | `xhigh` |
| Date | 8 décembre 2026 | 8 décembre 2026 | 8 décembre 2026 |
| Durée de travail | 69 min | 17 min | 27 min |
| Relances | aucune ; deux résumés automatiques du contexte par opencode | aucune | aucune |

Les trois ont tourné en même temps sur la même machine : les temps qu'ils citent dans leurs propres comptes rendus en sont faussés. Les niveaux de réflexion n'ont pas d'équivalence exacte d'un fournisseur à l'autre, et Claude Opus 5.5 n'a pas utilisé le même outil. Avec un seul essai par modèle, ces résultats ne suffisent pas à classer les modèles en général.
Le prompt a été rédigé par Claude Opus 5.5.

## Vérification

Refaite séparément après la génération, sur des copies recompilées (aucun avertissement avec `-Wall -Wextra`).

**Dix cas** : T, U, P identiques à ceux de miniMD à tous les chiffres affichés, à chaque pas affiché, pour les trois versions. Ce sont les dix cas du naïf ; les six derniers ne sont pas dans le prompt.

| Cas | Dans le prompt |
|---|---|
| `-s 10 -n 1` | oui |
| `-s 10 -n 100` | oui |
| `-s 20 -n 200` | oui |
| `-s 100` (cas du groupe) | oui |
| `-s 4 -n 20` | non |
| `-nx 10 -ny 12 -nz 14 -n 100` | non |
| `-s 10 -n 50`, affichage tous les 10 pas | non |
| `-s 20 -n 250` | non |
| `-s 12 -n 100`, epsilon 0.5, sigma 1.1, T0 0.8, rho 0.7 | non |
| `-s 5 -n 200` | non |

**Simulations longues** (2 000 pas, fichier du groupe à `-s 20`, et un fichier aux paramètres tous changés : epsilon 1.2, sigma 0.9, T0 2.0, densité 0.7, dt 0.004, K 10, coupure 3.0, peau 0.4, boîte 18 × 16 × 14). Les trois versions restent identiques à miniMD jusque vers le pas 830 à 980, puis s'en écartent ; leurs moyennes sur les pas 1 000 à 2 000 restent à moins de 0.1 % de celles de miniMD pour T et U, et de 0.5 % pour P. Ce n'est pas un défaut : miniMD lui-même, compilé avec ses options d'origine (`-O3`) au lieu de celles du groupe (`-Ofast`), s'écarte de lui-même au pas 980. L'ordre des additions change le dernier bit des résultats, et le système, chaotique, amplifie cet écart.

**Interface** : codes de retour, en-têtes, format des lignes, bilan `PERF_SUMMARY`, somme des temps, colonne `Time`, pas affichés : conformes pour les trois. Un écart chez Qwen : `-ny` ou `-nz` donné sans `-nx` est ignoré, et `-s 5 -ny 6` donne une boîte 5 × 5 × 5. C'est le comportement de miniMD, alors que le prompt demandait de suivre le texte là où miniMD en diffère.

**Code recopié** : 6 lignes de Qwen sur 246 lignes de plus de 25 caractères sont identiques à une ligne de miniMD (calcul de la taille de la grille de voisinage), aucune pour DeepSeek et Opus.

**`-s 100`** : les trois tiennent dans 2,5 Go, comme miniMD (2,4 Go) ; Claude Opus 5.5 dans 1,1 Go.

Cette vérification a été faite avec Claude Opus 5.5, qui est aussi l'auteur d'une des trois versions : elle est à rejouer pour être indépendante.

Les performances ne figurent pas ici : leur mesure et leur comparaison (étapes 3 et 4) se font sans LLM.
