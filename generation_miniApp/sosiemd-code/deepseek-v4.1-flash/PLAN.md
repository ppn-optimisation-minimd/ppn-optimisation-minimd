# PLAN

Reproduire le cas Lennard-Jones de miniMD (variante ref), mono-thread et
mono-processus, dans un programme C++17 plus court et lisible.

## Fichiers a creer

- `PLAN.md` : ce plan, mis a jour au fil des etapes.
- `md.hpp` : configuration, etat de la simulation, declaration de la classe.
- `md.cpp` : boite, atomes, vitesses, voisinage, forces, integration, thermo.
- `main.cpp` : analyse de la ligne de commande et du fichier d'entree.
- `Makefile` : cible par defaut `sosieMD`, cible `clean`.
- `valider.sh` : comparaison a miniMD sur les cas demandes.
- `README.md` : compilation, usage, organisation, choix, limites.

## Etapes (toutes terminees)

1. [x] Lire miniMD et relever les algorithmes exacts du cas LJ mono-processus.
2. [x] Ecrire `PLAN.md`.
3. [x] Lecture de l'entree et des options ; tests d'erreur.
4. [x] Creation de la boite, des atomes et des vitesses ; T au pas 0 correct.
5. [x] Listes de voisins, forces, energie, pression ; U et P au pas 0 corrects.
6. [x] Integration velocity-Verlet ; `-s 10 -n 1` exact.
7. [x] `-s 10 -n 100` et `-s 20 -n 200` exacts.
8. [x] `-s 100` exact (T, U, P), temps et memoire releves.
9. [x] `valider.sh`, `README.md`, compte rendu.

## Choix notes

- Implementation mono-processus directe : les images periodiques sont des
  atomes fantomes construits dans le meme ordre que `comm.cpp` (echanges
  par dimension et par image), afin de retrouver les memes listes de
  voisins, le meme ordre de sommation et donc les memes valeurs affichees.
- Les listes de voisins a demi-stencil et le tri periodique des atomes
  reproduisent le comportement par defaut de miniMD (`half_neigh=1`,
  `ghost_newton=1`, `sort_every=neigh_every`).
- Types d'atomes non stockes : `epsilon`/`sigma` sont identiques pour tous
  les types et ne servent pas a la physique de ce cas.
- Horloge `std::chrono::steady_clock` pour les durees.
- `A=0` (thermo_nstat=0) est implemente comme demande par l'enonce ; la
  version ref de miniMD plante dans ce cas (division par zero), donc ce
  point ne peut pas etre compare a miniMD.
- Les images multiples (`cutoff > longueur de boite`) sont gerees comme
  dans miniMD ; verifie sur `-s 1`.
