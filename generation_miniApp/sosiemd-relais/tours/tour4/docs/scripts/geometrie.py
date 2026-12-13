#!/usr/bin/env python3
"""Géométrie des cellules du cas du groupe (reprend neighbor.cpp:46-49 et 70-73).

usage : geometrie.py [s] [densité] [rc+rs]
Affiche le nombre de cellules, la portée, la taille du demi-voisinage et la
distance de réutilisation d'un atome dans la boucle de forces.
"""
import math
import sys

s = int(sys.argv[1]) if len(sys.argv) > 1 else 100
dens = float(sys.argv[2]) if len(sys.argv) > 2 else 0.8442
cut = float(sys.argv[3]) if len(sys.argv) > 3 else 2.8
N = 4 * s ** 3
L = s * (4 / dens) ** (1 / 3)
margin = cut * (1 + 1e-10)
size = max(0.5 * margin, (L ** 3 / N) ** (1 / 3))
cells = max(1, int(L / size))
reach = math.ceil(margin * cells / L)
apc = N / cells ** 3
half = sum(1 for dz in range(0, reach + 1) for dy in range(-reach if dz else 0, reach + 1)
           for dx in range(-reach if (dz or dy) else 0, reach + 1))
rows = (reach + 1) + (2 * reach + 1) * reach
row_bytes = cells * apc * 32
print(f"N = {N} atomes, boîte {L:.3f}, {cells} cellules de {L / cells:.4f} par axe, portée {reach}, "
      f"{apc:.3f} atomes par cellule")
print(f"demi-voisinage : {half} cellules, {half * apc:.0f} candidats, x+f : {half * apc * 64 / 1024:.1f} Ko")
print(f"un atome est relu par {rows} rangées de cellules ; une rangée de x : {row_bytes / 1024:.1f} Ko ; "
      f"x+f sur {rows} rangées : {rows * row_bytes * 2 / 1024:.0f} Ko (distance de réutilisation)")
nb = 0.5 * dens * 4 / 3 * math.pi * cut ** 3
rc = cut - 0.3
print(f"voisins par atome (demi-liste) : {nb:.1f} ; fraction au-delà de rc = {rc} : {1 - (rc / cut) ** 3:.3f}")
