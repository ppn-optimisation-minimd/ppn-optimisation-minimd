# Final comparison - original MiniMD vs best version

## 1. Purpose

Each round was compared with its own reference, so the gains of the rounds cannot be
added. This final test measures directly, in the same batch, the gain of the best version
compared with the original MiniMD, and how this gain is split between the modifications.

## 2. Versions

- Baseline: original MiniMD `ref/` source (force_lj.cpp MD5 20d955dc...), default PAD3.
  Docker: `/root/minimd-base-ctrl` (copy of `/root/minimd-arm64`).
- PAD4 ctrl: Rounds 1-3 + PAD4 (reference of Rounds 5-7). Docker: `/root/minimd-pad4-ctrl`.
- Best: Rounds 1-3 + PAD4 + Round 7. Docker: `/root/minimd-pad4-cst`.

Rounds 5 and 6 are not included (Round 5 was slower, Round 6 does not change the code).
Between the baseline and the best version, only `force_lj.cpp` differs (all other .cpp
and .h files were compared with cmp).

## 3. Build

The `Makefile.openmpi` of `/root/minimd-arm64` had been modified before (MAQAO options
written directly in CCFLAGS). It was replaced in `/root/minimd-base-ctrl` by the original
MiniMD `Makefile.openmpi`, the same as the other versions. All versions were then built
with:

    make openmpi AVX=no SIMD=no [PAD4=yes] DEBUG=yes CC="mpicxx -mcpu=native -fno-inline-functions -fno-omit-frame-pointer"

(`PAD4=yes` only for PAD4 ctrl and best.) The compiler options recorded in force_lj.o are
identical for the baseline and the best version. In the preprocessed force_lj.2.cpp of the
baseline, "j * 3" appears 21 times (PAD3). Build log: `build/build_base.log`.

## 4. Correctness

Temperature, energy and pressure at steps 0 to 400 are identical for the baseline
(`build/check_base.txt`) and for all 40 benchmark runs of this test, and identical to the
runs of Rounds 5 to 7 (step 400: T = 7.340117e-01, E = -5.723412e+00, P = 4.104783e-01).

## 5. Results

Same protocol as Rounds 5-7: 10 pairs with alternating order, 32000 atoms, 400 steps,
1 MPI process, 1 thread. Two tests were run one after the other.

Test A - baseline vs best (`bench_final.sh`,
`results/PPN_Final_baseline_vs_best_10Pairs_400steps.csv`, raw: `results/raw_base_vs_best/`)

| Time (s)       | Baseline | Best     | Variation | Speedup |
|----------------|----------|----------|-----------|---------|
| median t_total | 2.966380 | 2.868250 | -3.31 %   | 1.034   |
| mean t_total   | 2.982595 | 2.865564 | -3.92 %   | 1.041   |
| median t_force | 2.382005 | 2.266579 | -4.85 %   | 1.051   |
| mean t_force   | 2.389925 | 2.264710 | -5.24 %   | 1.055   |

The best version is faster in all 10 pairs (t_total: -2.60 % to -8.38 %). In pair 10 the
baseline run was much slower (3.137 s, other runs between 2.956 and 2.977 s); without this
pair the mean variation of t_total is -3.40 %, close to the median. The pair is kept.

Test B - baseline vs PAD4 ctrl (`bench_final_split.sh`,
`results/PPN_Final_baseline_vs_pad4_10Pairs_400steps.csv`, raw: `results/raw_base_vs_pad4/`)

| Time (s)       | Baseline | PAD4 ctrl | Variation |
|----------------|----------|-----------|-----------|
| median t_total | 2.984945 | 2.967748  | -0.58 %   |
| mean t_total   | 2.985415 | 2.970082  | -0.51 %   |
| median t_force | 2.396585 | 2.363027  | -1.40 %   |
| mean t_force   | 2.396956 | 2.366116  | -1.29 %   |

PAD4 ctrl is faster in 7 pairs out of 10 for t_total (-1.78 % to +0.50 %) and in all
10 pairs for t_force (-0.16 % to -2.68 %).

## 6. Decomposition of the gain (median t_total)

| Part              | Comparison           | Variation | Pairs faster |
|-------------------|----------------------|-----------|--------------|
| Rounds 1-3 + PAD4 | baseline -> PAD4 ctrl | -0.58 %   | 7/10         |
| Round 7           | PAD4 ctrl -> best    | -2.84 %   | 10/10        |
| Total             | baseline -> best     | -3.31 %   | 10/10        |

(1 - 0.0058) x (1 - 0.0284) = 0.966, which is consistent with the total measured directly
(-3.31 %). The Round 7 value comes from the Round 7 test (another batch).

## 7. Conclusion

Compared with the original MiniMD, the best version reduces the median total time by
3.3 % (speedup about 1.03) and the median force time by 4.9 % (about 1.05), in all 10 pairs,
with the same physical results.

Most of this gain comes from Round 7. Rounds 1-3 and PAD4 together give about -0.6 % on
the total time, which is at the limit of the measurement noise estimated with the A/A test
(about +/- 0.8 %), even if the gain on the force time (-1.4 %) is observed in all 10 pairs.

This result also corrects the value reported for Round 4 (PAD4: -2.66 % on the mean total
time). In that test, some PAD3 runs were much slower than the others (3.24 s, 3.18 s,
3.37 s), which increased the difference. Measured again with alternating order in the same
batch, the effect of Rounds 1-3 + PAD4 is much smaller. This shows that the median and the
number of pairs won must be reported, and not only the mean.