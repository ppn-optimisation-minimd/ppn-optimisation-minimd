# Optimisations miniMD

## 1. Ajout du flag `-march=native`

- Auteur: Joseph
- Hash: `8c9813429fcd07264879a88072e4e6d3a56ffd11`
- Détails: -

## 2. Optimisation sur `Neighbor::build`

- Auteur: Joseph
- Hash: `cf23b55a0537ba73497c0ae674f8760fb2663fc5`
- Détails:
  1. Réécriture de la boucle sans branchements (vectorisation)
  2. Substitution d'une variable `type_j`

## 3. Optimisation calcul voisins ForceLJ

- Auteur: Antoine
- Hash: `f7c1532fc61f3b739cb2481dbcd0a01414c9b991`
- Détails:
  1. Extraire expression répétitive `j * PAD` dans un binding nommé
  2. Supposition que `type_ij` est constamment nul pour éviter un accès à un tableau dans la boucle intérieure
  3. Substition de toutes valeurs dépendant de `type_ij` (évalué en `0`)

## 4. Tentative d'optimisation ForceLJ (MAUVAISE)

- Auteur: Antoine
- Hash: `c99b812fd66cb82bde50090b4e795552e73a7573`
- Détails:
  1. Activation du flag PAD4 (probablement la raison pour laquelle l'opti marche pas, demander à Zexu pourquoi il a fait une chose pareille)
  2. Extraction d'invariants, réorganisation des opérations arithmétiques

## 5. Optimisation ForceLJ::compute

- Auteur: Joseph
- Hash: `ec4ce7c34771afeaaad8085b1a03713464064eda`
- Détails:
  1. Réordonnage d'une expression pour extraire un invariant
  2. Garantie de non-aliasing `__restrict` sur tableaux `x` et `f`

## 6. Réécriture de ForceLJ::compute

- Auteur: Antoine
- Hash: `c4a4050d7a6a512634f665f14be7224e30eeb513`
- Détails:
  1. Extraction d'invariants constants
  2. Introduction de deux accumulateurs indépendants pour favoriser la vectorisation
