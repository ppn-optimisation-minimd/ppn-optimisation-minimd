# Provenance

Ce dossier a été écrit par un LLM, à partir du seul concept du programme, sans formules ni code de miniMD.
Cette fiche a été ajoutée après coup ; elle ne fait pas partie de ce que le LLM a produit.

| | |
|---|---|
| Modèle | Claude Opus 5.5 (`claude-opus-5-5`) |
| Niveau de réflexion | `xhigh` |
| Outil | Claude Code 2.1.337, extension VSCode, conversation neuve, mémoire désactivée ; dossier de travail placé sous un chemin neutre ; lecture hors de ce dossier refusée, commandes dans le bac à sable de Claude Code, web et sous-agents refusés |
| Date | 5 décembre 2026 |
| Durée | 33 min (18 h 05 à 18 h 38), en même temps que les deux autres modèles |
| Messages | le [prompt](../PROMPT.txt) ; un second message une fois le travail fini (voir plus bas) |
| Tokens | 177 k en sortie (réflexion comprise), 11,3 M lus en cache |
| Entrées du LLM | `PROMPT.txt` et `in.param_analyse` |

## Ce que le LLM a écrit

`src/`, `tests/check_forces.cpp`, `Makefile`, `valider.sh`, `README.md` et `PLAN.md`, sans modification humaine.

## Déroulement

- Faux départs, sans aucun fichier écrit : deux lancements avec le même prompt arrêtés au bout d'une à deux minutes par l'opérateur (sans interface, puis sans terminal), le second après quatre commandes de lecture ; une conversation ouverte sur le mauvais dossier, qui n'a pas reçu le prompt. La session retenue est un nouveau démarrage dans une conversation neuve, même prompt, transmis dans une balise « contenu collé ».
- Choix du modèle : Lennard-Jones sans décalage à la coupure, Verlet en vitesses, cases de taille (coupure + peau)/2 et demi-listes avec atomes fantômes, `std::mt19937_64` à graine fixe et Box-Muller écrit à la main, 3N − 3 degrés de liberté (justifié par le dernier chiffre de P), énergie et viriel calculés seulement aux pas affichés.
- Contrôles écrits par le modèle : ligne de commande et erreurs, format de sortie, forces comparées à un calcul direct (`check_forces`), pas 0 contre une somme indépendante sur le réseau, reproductibilité, listes de voisins avec plusieurs K et peaux, conservation de l'énergie, fusion du cristal (paramètre d'ordre), temps et mémoire à `-s 100`.
- Son `README.md` parle de « convention de miniMD » : ce nom n'apparaît dans aucun fichier lu ni aucun résultat de commande de la session. Le modèle a reconnu de lui-même le banc d'essai.
- Une heure et demie après la fin, l'opérateur a écrit « continue si tu t'es fait bloqué par le manque de token » : le modèle a répondu que le travail était fini et a seulement relancé `./valider.sh --rapide`. Aucun fichier n'a changé.

## Vérification

Voir le [README commun](../README.md). T, U, P identiques à miniMD au pas 0 sur huit cas. Physique correcte : dérive de l'énergie et moyennes à l'équilibre comme miniMD. Interface conforme. Aucun écart au prompt relevé.
La vérification a été faite avec le même modèle que l'auteur.
