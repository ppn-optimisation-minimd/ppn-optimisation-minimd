# Optimisations miniMD

## 1. Réduction de branchements dans Force::compute

- Auteur: Sacha
- Hash: `aaf6ec0a8a3f64fa7fef0b30ee0b9d000d712ec1`
- Détails: ?

## 2. Ajout du flag `-march=native`

- Auteur: Joseph
- Hash: `8c9813429fcd07264879a88072e4e6d3a56ffd11`
- Détails: -

## 3. Optimisation sur `Neighbor::build`

- Auteur: Joseph
- Hash: `cf23b55a0537ba73497c0ae674f8760fb2663fc5`
- Détails:
  1. Réécriture de la boucle sans branchements (vectorisation)
  2. Substitution d'une variable `type_j`

## 4. Optimisations diverses

- Auteur: Sacha
- Hash: `687f7860e79532bad1bf9221454de5503a3d2977`
- Détails:
  1. Remplacer `-O3` par `-Ofast`
  2. Ajout de flags de compilation: `-mprefer-vector-width=512 -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`

## 5. Optimisation calcul voisins ForceLJ

- Auteur: Antoine
- Hash: `f7c1532fc61f3b739cb2481dbcd0a01414c9b991`
- Détails:
  1. Extraire expression répétitive `j * PAD` dans un binding nommé
  2. Supposition que `type_ij` est constamment nul pour éviter un accès à un tableau dans la boucle intérieure
  3. Substition de toutes valeurs dépendant de `type_ij` (évalué en `0`)

## Plein de petites optis de Zexu (je documente plus tard)

- Auteur: Antoine
- Hashes: `f44e82dfa2e9f92b9d26e8aa603cdc27d89dd58a` - `576f84bc2d25bec706f36adf952e9dbee29a3ce5`
- Détails: ?

## 7. Optimisation ForceLJ::compute

- Auteur: Joseph
- Hash: `ec4ce7c34771afeaaad8085b1a03713464064eda`
- Détails:
  1. Réordonnage d'une expression pour extraire un invariant
  2. Garantie de non-aliasing `__restrict` sur tableaux `x` et `f`

## 8. Réécriture de ForceLJ::compute

- Auteur: Antoine
- Hash: `c4a4050d7a6a512634f665f14be7224e30eeb513`
- Détails:
  1. Extraction d'invariants constants
  2. Introduction de deux accumulateurs indépendants pour favoriser la vectorisation
