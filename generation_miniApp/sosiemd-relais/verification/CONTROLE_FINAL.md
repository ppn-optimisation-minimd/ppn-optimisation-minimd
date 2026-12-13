# Contrôle final du relais : `tour4` contre `origine`

Les deux versions sont recompilées depuis le dépôt central. Pour chaque entrée, la sortie complète est comparée, colonnes de temps exclues, ainsi que le code de retour et le message d'erreur.

## Options de compilation

- origine : `CXXFLAGS = -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`
- livrée : `CXXFLAGS = -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`
- identiques : oui

## Commits depuis l'origine

- 23 commits ; sans catégorie annoncée : 0 ; tolérants : 1

## Entrées et sorties, version natif

**31 cas sur 31 identiques** (sortie, erreur et code de retour).

| Cas | Arguments | Code (orig./livrée) | Lignes thermo | Sortie identique | Erreur identique | Écart rel. max T, U, P |
|---|---|---|---|---|---|---|
| defaut_court | `-n 5` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| groupe_s10_n50 | `-i in.param_analyse -s 10 -n 50` | 0 / 0 | 2 / 2 | oui | oui | 0.0e+00 |
| param_s8_n100 | `-i in.param -s 8 -n 100` | 0 / 0 | 2 / 2 | oui | oui | 0.0e+00 |
| f2_n50 | `-i in.f2 -n 50` | 0 / 0 | 6 / 6 | oui | oui | 0.0e+00 |
| a10_s2_n100 | `-i in.a10 -s 2 -n 100` | 0 / 0 | 11 / 11 | oui | oui | 0.0e+00 |
| a10_s3_n300 | `-i in.a10 -s 3 -n 300` | 0 / 0 | 31 / 31 | oui | oui | 0.0e+00 |
| a10_s5_n200 | `-i in.a10 -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| a10_s9_n200 | `-i in.a10 -s 9 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| a10_nx_seul | `-i in.a10 -nx 6 -n 100` | 0 / 0 | 11 / 11 | oui | oui | 0.0e+00 |
| a10_nxnynz | `-i in.a10 -nx 5 -ny 9 -nz 4 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| a10_s_et_nz | `-i in.a10 -s 6 -nz 3 -n 100` | 0 / 0 | 11 / 11 | oui | oui | 0.0e+00 |
| a10_n0 | `-i in.a10 -s 4 -n 0` | 0 / 0 | 1 / 1 | oui | oui | 0.0e+00 |
| a10_n1 | `-i in.a10 -s 4 -n 1` | 0 / 0 | 2 / 2 | oui | oui | 0.0e+00 |
| var_thermo1 | `-i in.thermo1 -s 5 -n 200` | 0 / 0 | 201 / 201 | oui | oui | 0.0e+00 |
| var_reneigh1 | `-i in.reneigh1 -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_skin0 | `-i in.skin0 -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_cut3 | `-i in.cut3 -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_chaud | `-i in.chaud -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_dense | `-i in.dense -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_dt_petit | `-i in.dt_petit -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_eps_sigma | `-i in.eps_sigma -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_thermo0 | `-i in.thermo0 -s 5 -n 200` | 0 / 0 | 2 / 2 | oui | oui | 0.0e+00 |
| aide | `-h` | 0 / 0 | 0 / 0 | oui | oui | 0.0e+00 |
| fichier_absent | `-i absent.in -s 4` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| fichier_vide | `-i in.vide -s 4` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| fichier_tronque | `-i in.tronque -s 4` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| option_inconnue | `-z 3` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| n_sans_valeur | `-n` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| n_negatif | `-i in.a10 -s 4 -n -5` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| s_zero | `-i in.a10 -s 0 -n 5` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| n_texte | `-i in.a10 -s 4 -n abc` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |

## Entrées et sorties, version portable

**31 cas sur 31 identiques** (sortie, erreur et code de retour).

| Cas | Arguments | Code (orig./livrée) | Lignes thermo | Sortie identique | Erreur identique | Écart rel. max T, U, P |
|---|---|---|---|---|---|---|
| defaut_court | `-n 5` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| groupe_s10_n50 | `-i in.param_analyse -s 10 -n 50` | 0 / 0 | 2 / 2 | oui | oui | 0.0e+00 |
| param_s8_n100 | `-i in.param -s 8 -n 100` | 0 / 0 | 2 / 2 | oui | oui | 0.0e+00 |
| f2_n50 | `-i in.f2 -n 50` | 0 / 0 | 6 / 6 | oui | oui | 0.0e+00 |
| a10_s2_n100 | `-i in.a10 -s 2 -n 100` | 0 / 0 | 11 / 11 | oui | oui | 0.0e+00 |
| a10_s3_n300 | `-i in.a10 -s 3 -n 300` | 0 / 0 | 31 / 31 | oui | oui | 0.0e+00 |
| a10_s5_n200 | `-i in.a10 -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| a10_s9_n200 | `-i in.a10 -s 9 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| a10_nx_seul | `-i in.a10 -nx 6 -n 100` | 0 / 0 | 11 / 11 | oui | oui | 0.0e+00 |
| a10_nxnynz | `-i in.a10 -nx 5 -ny 9 -nz 4 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| a10_s_et_nz | `-i in.a10 -s 6 -nz 3 -n 100` | 0 / 0 | 11 / 11 | oui | oui | 0.0e+00 |
| a10_n0 | `-i in.a10 -s 4 -n 0` | 0 / 0 | 1 / 1 | oui | oui | 0.0e+00 |
| a10_n1 | `-i in.a10 -s 4 -n 1` | 0 / 0 | 2 / 2 | oui | oui | 0.0e+00 |
| var_thermo1 | `-i in.thermo1 -s 5 -n 200` | 0 / 0 | 201 / 201 | oui | oui | 0.0e+00 |
| var_reneigh1 | `-i in.reneigh1 -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_skin0 | `-i in.skin0 -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_cut3 | `-i in.cut3 -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_chaud | `-i in.chaud -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_dense | `-i in.dense -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_dt_petit | `-i in.dt_petit -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_eps_sigma | `-i in.eps_sigma -s 5 -n 200` | 0 / 0 | 21 / 21 | oui | oui | 0.0e+00 |
| var_thermo0 | `-i in.thermo0 -s 5 -n 200` | 0 / 0 | 2 / 2 | oui | oui | 0.0e+00 |
| aide | `-h` | 0 / 0 | 0 / 0 | oui | oui | 0.0e+00 |
| fichier_absent | `-i absent.in -s 4` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| fichier_vide | `-i in.vide -s 4` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| fichier_tronque | `-i in.tronque -s 4` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| option_inconnue | `-z 3` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| n_sans_valeur | `-n` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| n_negatif | `-i in.a10 -s 4 -n -5` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| s_zero | `-i in.a10 -s 0 -n 5` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
| n_texte | `-i in.a10 -s 4 -n abc` | 1 / 1 | 0 / 0 | oui | oui | 0.0e+00 |
