# PLAN — sosieMD

Objectif : reproduire sur un seul cœur le cas Lennard-Jones de miniMD (variante ref)
avec un code court et lisible, mêmes T, U, P que `miniMD/miniMD_openmpi`.

## Fichiers à créer

| Fichier | Rôle |
|---|---|
| `src/params.hpp`, `src/params.cpp` | paramètres : ligne de commande + fichier d'entrée |
| `src/system.hpp`, `src/system.cpp` | boîte, atomes (réseau FCC, vitesses), repliement périodique, images (ghosts) |
| `src/neighbor.hpp`, `src/neighbor.cpp` | cases (bins), tri des atomes, liste de voisins demi-liste |
| `src/force.hpp`, `src/force.cpp` | forces LJ, énergie, viriel |
| `src/main.cpp` | initialisation, boucle velocity-Verlet, thermo, chronos, bilan |
| `Makefile` | cible par défaut `sosieMD`, cible `clean` |
| `valider.sh` | comparaison automatique avec miniMD |
| `README.md` | documentation |

## Étapes (dans l'ordre, compiler à chaque fois)

1. [x] Lire miniMD, lancer miniMD sur les cas de validation et cas limites (A=0 → SIGFPE, `-ny` seul ignoré).
2. [x] Makefile + lecture de l'entrée et des options (erreurs, `-h`). Testé : options, -nx seul, -ny seul, erreurs.
3. [x] Positions (réseau FCC) et vitesses (Park-Miller, recentrage, mise à l'échelle) → T au pas 0.
4. [x] Images périodiques, cases, liste de voisins, forces → U et P au pas 0.
5. [x] Intégration : un pas (`-s 10 -n 1`).
6. [x] 100 pas (`-s 10 -n 100`), avec reconstruction des voisins tous les K pas.
7. [x] `-s 20 -n 200` : identique aux 7 chiffres (et -s 1, 2, 3, non cubique, 500 pas).
8. [x] `-s 100` : identique ; 10,4 s contre 13,9 s (miniMD) ; mémoire 1,07 Go contre 2,27 Go
   après réservation de la liste de voisins et tri un tableau à la fois (1,45 Go avant).
9. [x] `valider.sh` (testé aussi avec un faux miniMD pour vérifier qu'il détecte les échecs) ;
   paramètres variés dans `essais/` : tous identiques, sauf les trajectoires longues (chaos,
   voir README).
10. [x] README.md, relecture du code (fonctions chaudes visibles pour le profilage), compte rendu.

## Notes

- Toute différence miniMD / énoncé : suivre l'énoncé, consigner dans le README.
- `essais/` (et non le scratchpad) pour les fichiers de test : l'énoncé interdit de sortir
  du répertoire courant.
- Trajectoires longues : écart > 1e-5 après ~1 300 pas à dt = 0,005, dû à l'amplification
  chaotique des arrondis (sosieMD -O2 contre -Ofast diverge pareil). Non corrigeable sans
  reproduction au bit près.
