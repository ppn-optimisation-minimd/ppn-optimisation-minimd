# PLAN — sosieMD

Reproduire le cas Lennard-Jones de miniMD (variante ref) sur 1 thread / 1 process.
Même état initial, même physique, même intégration, mêmes grandeurs affichées.

## Fichiers à créer
- `sosieMD.cpp` — tout le code (lecture, setup, voisins, forces, intégration, sortie)
- `Makefile` — g++ -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer, cible clean
- `valider.sh` — compare sosieMD à miniMD ($MINIMD, défaut miniMD/miniMD_openmpi)
- `README.md` — compilation, lancement, organisation, choix, limites
- `PLAN.md` — ce fichier

## Décisions clés (notées, justifiées dans le README)
- Un seul fichier source, C++17, std uniquement, double.
- Pas de MPI/OpenMP/ghost : images périodiques par **minimum image** direct
  (équivalent physique aux ghosts de miniMD, plus court/lisible).
- Liste de voisins **demi-liste** (chaque paire une fois) + 3e loi de Newton
  dans compute_force (comme halfneigh de miniMD).
- Type d'atome ignoré (un seul type dans le cas LJ) → type 0.
- `atom.sort` de miniMD sauté (invariant par permutation pour T, U, P).
- Colonne Time = temps écoulé depuis le début de la boucle (0 au pas 0).
- build_neigh : chemin rapide (empreinte « avant » de miniMD, sans division,
  sans marqueur) + chemin robuste (empreinte complète + dédoublon par
  marqueur) pour les boîtes où nbin ≤ 2*next+1.
- nstat = 0 : affichage pas 0 + dernier pas (comme miniMD ; vérifié :
  valeurs identiques à -s 10 -n 50).
- Option inconnue / fichier illisible : erreur + code retour non nul
  (l'énoncé prévaut sur le comportement de miniMD).

## Étapes (compiler à chaque fois, tester contre miniMD avant de passer)
1. [x] PLAN.md
2. [x] Makefile + squelette : lecture fichier + options ; -h, option inconnue,
      fichier illisible (code retour non nul)
3. [x] Positions FCC + vitesses RNG + rescale T : T au pas 0 identique (-s 10 -n 1)
4. [x] Forces (U, P au pas 0) : U, P au pas 0 identiques (-s 10 -n 1)
5. [x] Boucle : 1 pas (-s 10 -n 1) T,U,P au pas 1 identiques
6. [x] 100 pas (-s 10 -n 100) : écart relatif < 1e-5 (nul aux chiffres affichés)
7. [x] -s 20 -n 200 : écart relatif < 1e-5
8. [x] -s 100 : écart relatif < 1e-5, mémoire 2,5 Go < 8 Go, ~15,5 s
9. [x] valider.sh (4 cas OK, exit 0) + README.md
10. [x] Compte rendu final

## Références miniMD (in.param_analyse) — reproduites à l'identique
- -s 10 -n 1 :  pas 0 : T=1.440000e+00 U=-6.773368e+00 P=-5.019973e+00
                pas 1 : T=1.438102e+00 U=-6.770515e+00 P=-5.001541e+00
- -s 10 -n 100:  pas 100: T=7.208599e-01 U=-5.701261e+00 P=5.236926e-01
- -s 20 -n 200:  pas 100: T=7.522746e-01 U=-5.750134e+00 P=2.187181e-01
                 pas 200: T=7.571498e-01 U=-5.758905e+00 P=1.900173e-01
- -s 100 :       pas 0 : T=1.440000e+00 U=-6.773368e+00 P=-5.019670e+00
                 pas 20: T=6.431060e-01 U=-5.584275e+00 P=8.210238e-01
- -s 4 -n 20 (chemin robuste) : pas 20: T=5.932420e-01 U=-5.510054e+00 P=1.208996e+00
- -s 5 -n 30 (chemin robuste) : pas 30: T=8.816673e-01 U=-5.949002e+00 P=-1.118709e-01
- -s 6 -n 30 (bord du chemin rapide) : pas 30: T=6.631061e-01 U=-5.621155e+00 P=1.342607e+00

## Performance -s 100 (4 000 000 atomes, 20 pas)
|        | t_total | t_force | t_neigh | t_other | mémoire max |
|--------|---------|---------|---------|---------|-------------|
| sosieMD| 15,50 s | 10,15 s | 4,95 s  | 0,40 s  | 2 512 764 ko |
| miniMD | 13,92 s | 10,71 s | 2,70 s  | 0,31 s  | 2 492 408 ko |
