# PLAN — sosieMD

Mini-application de dynamique moléculaire Lennard-Jones (C++17, séquentiel, double précision).

## Choix d'architecture (décidés avant de coder)

- Unités réduites : masse = 1, k_B = 1 ; epsilon et sigma n'entrent que dans le potentiel.
- Potentiel LJ tronqué (non décalé) à r_c, sans correction de longue portée.
- Réseau CFC, a = (4/ρ)^(1/3), boîte = (nx a, ny a, nz a).
- Vitesses : gaussiennes (Box-Muller sur `std::mt19937_64`, graine fixe), quantité de
  mouvement totale annulée, puis remise à l'échelle exacte vers T0 avec 3N-3 degrés de liberté.
- Intégrateur : Verlet vitesse.
- Conditions périodiques par atomes fantômes (images) : la boucle de force reste `xi - xj`.
- Grille de cases de côté ≥ (r_c + peau)/2, étendue d'un halo ; les atomes locaux sont triés
  par case à chaque reconstruction (tri par dénombrement), les fantômes sont créés case par case.
- Liste de voisins « demi » (chaque paire une fois, 3e loi de Newton) au format CSR,
  par demi-gabarit lexicographique ; les forces sur les fantômes sont renvoyées à leurs propriétaires.
- Thermo : T = Σv²/(3N-3), U = Σφ/N, P = (Σv² + Σ r·F)/(3V).
- Diagnostics libres (#) en fin de run : énergie conservée (potentiel décalé), quantité de
  mouvement, paramètre d'ordre de translation (fusion du cristal), pic mémoire (VmHWM).

## Fichiers

| Fichier | Rôle |
|---|---|
| `Makefile` | cible par défaut `sosieMD`, `check_forces`, `clean` |
| `src/params.hpp/.cpp` | paramètres : fichier d'entrée + ligne de commande |
| `src/atoms.hpp/.cpp` | Vec3, boîte, atomes, réseau CFC, vitesses initiales |
| `src/neighbor.hpp/.cpp` | cases, fantômes, listes de voisins |
| `src/force.hpp/.cpp` | forces, énergie, viriel LJ |
| `src/simulation.hpp/.cpp` | boucle Verlet, thermo, chronomètres, bilan |
| `src/main.cpp` | point d'entrée, gestion des erreurs |
| `tests/check_forces.cpp` | comparaison avec une somme directe O(N²) sur les images, différences finies |
| `valider.sh` | rejoue tous les contrôles, code de retour non nul en cas d'échec |
| `README.md` | documentation |

## Étapes

1. [x] PLAN.md
2. [x] Makefile + params (lecture fichier, options, erreurs) — compiler, tester les erreurs
3. [x] atoms : réseau, vitesses — compiler, vérifier N, T0, quantité de mouvement nulle
4. [x] neighbor + force : énergie/pression au pas 0 — comparer aux valeurs de contrôle (-s 100)
5. [x] simulation : Verlet, thermo, chronos, bilan de performance — compiler, run court
6. [x] tests/check_forces.cpp : comparaison force brute + différences finies
7. [x] contrôles physiques : conservation de l'énergie (∝ dt²), K/peau, fusion, reproductibilité
8. [x] valider.sh
9. [x] run -s 100 complet : temps, mémoire
10. [x] README.md, compte rendu

## Journal
- Étapes 2-5 : compilation sans avertissement. Pas 0 de `-s 100` : `0 1.440000e+00 -6.773368e+00
  -5.019670e+00` = valeurs de contrôle. Somme directe Python sur le réseau : U = -6.773368053,
  P(3N-3) = -5.019669574 (P(3N) donnerait -5.019669e+00 : le dernier chiffre départage).
- Énergie conservée (potentiel décalé) : écart ∝ dt² aux mêmes instants (rapport 3.9-4.0) ;
  avec K=20 / peau 0.3, écart 2.5× plus grand qu'avec K=1 → paires manquées à mesurer.
- Étape 6 : check_forces = somme directe O(N²) sur les images (forces/énergie/viriel à 1e-15),
  complétude de la liste, différences finies, liste périmée, paires manquées (1.1e-5 avec K=20).
  Tests de mutation : 9 erreurs injectées, toutes détectées après deux corrections du test
  (forces sauvegardées avant les différences finies ; boîte 6x6x6 pour des cases réalistes).
- Robustesse : position non finie -> erreur claire (test sur les bits, -Ofast neutralise isfinite).
- Étape 7 : dt² (rapports 3.8 / 4.3), 4000 pas sans dérive avec listes exactes, dérive -5e-4/atome
  avec K=20 peau 0.3 ; fusion : ordre 1 -> 0.016 ~ 1/sqrt(N), T 1.44 -> 0.70.
- Taille des cases : (r_c+peau)/2 garde le meilleur temps total (1.0 : force plus lente ; 1/3 : neigh plus lent).
- Étape 8 : valider.sh (--rapide : 16 s, tout OK).
- Étape 9 : -s 100 : pas 0 = contrôle ; t_total 10.18 s (force 7.27, neigh 2.54, autre 0.37) ;
  VmHWM 1072.6 Mio ; 11.6 s au total.
- Étape 10 : README.md écrit ; valider.sh complet : 0 échec (28 s).
