# MiniMD Manual Optimizations

This folder contains my manual optimization experiments for the PPN project.

## 1. Optimizations

### Round 1 - Array indexing
- Added `jp = j * PAD` in `force_lj.cpp`.
- Reused `jp` when accessing particle positions and forces.
- Performance improvement was very small.

### Round 2 - Cutoff distance
- Moved `cutforcesq[0]` outside the main loop.
- Reduced repeated array access inside the force calculation.
- MAQAO estimated cycles decreased from 4.31 to 4.06 (about 5.8%).
- Measured execution time improved by about 0.30%.
- This change assumes the atom types use the same force cutoff.

### Round 3 - Atom type access
- Moved `type_j` and `type_ij` inside the distance condition.
- GCC -O3 was already doing a similar optimization.
- No clear performance improvement was observed.

### Round 4 - Memory layout (PAD4)
- Tested PAD4 instead of PAD3 using the existing MiniMD build option.
- No changes to the physics calculations.
- In 10 paired tests, PAD4 reduced average execution time by about 2.66% compared with Round 3 PAD3.
- Force calculation time decreased by about 3.93%.
- MAQAO estimated cycles remained unchanged.

## 2. Test Environment

- Apple Silicon M3, Docker Linux ARM64
- GCC 13.3 with -O3
- 1 MPI process, 1 OpenMP thread
- 32,000 atoms, 400 simulation steps

## 3. Results

Benchmark CSV files are available in `results/`.

The final PAD4 version was approximately 0.16% faster than the original MiniMD when comparing historical averages from different test batches. This is only a preliminary estimate, not a validated direct speedup.

The simulations produced matching physical outputs at the printed precision.

## 4. Compilation

PAD3: compile MiniMD normally.

PAD4: compile with `PAD4=yes`, keeping the other compiler settings identical.

The optimized source code is in `ref/force_lj.cpp`.
