# Round 5 - Software prefetching in compute_halfneigh

## 1. Modification

The modification concerns only the function `compute_halfneigh` in `force_lj.cpp`, which is
the version called with 1 OpenMP thread, half neighbor lists and ghost newton enabled.
A software prefetch of the coordinates of the neighbor k+8 was added at the beginning
of the inner loop:

    if(k + 8 < numneighs)
      __builtin_prefetch(&x[neighs[k + 8] * PAD], 0, 3);

The prefetch distance (8) and the locality hint (3) were chosen as a first test and were
not tuned. The rest of the code (LJ formula, type access, force update) is unchanged
compared to Round 3. The diff of the compiled version is given in `round5-docker.diff`.

## 2. Hypothesis

In the inner loop, the position x[j] is accessed through the index j = neighs[k], so the
memory accesses are not contiguous and are difficult to predict for the hardware prefetcher.
Prefetching the data a few iterations in advance could reduce the memory latency.

However, a gain was not expected to be large. With PAD4, the array x has a size of about
32000 x 32 bytes = 1 MB, which probably fits in the cache of the M3. In this case the
prefetch only adds instructions to the loop (load of neighs[k+8], comparison, prfm).

## 3. Experimental setup

Two remarks on the preparation of this round:

- The first edit was made by mistake in `ref/force_lj.cpp`. The file was copied to
  `round5/` and `ref/force_lj.cpp` was restored from `backup/force_lj.cpp.before`
  (checked with md5sum).
- The file `force_lj.cpp` used in the Docker directory `/root/minimd-pad4` differs from the
  Mac version of Round 3 by one comment line only. The prefetch was therefore added to the
  Docker version (`backup/force_lj.cpp.docker-pad4`), so that the only difference between
  the two tested versions is the prefetch.

Since the exact make command of Round 4 was not saved, both versions were rebuilt from
scratch (old Obj_openmpi and executable removed) in two new directories,
`/root/minimd-pad4-ctrl` (reference, PAD4 without prefetch) and `/root/minimd-pad4-pf`
(PAD4 with prefetch), with the same command:

    make openmpi AVX=no SIMD=no PAD4=yes DEBUG=yes CC="mpicxx -mcpu=native -fno-inline-functions -fno-omit-frame-pointer"

Compiler: GCC 13.3.0 (mpicxx, Open MPI). The build logs are in `build/`.

The following checks were done after compilation:

- The compiler options recorded in `force_lj.o` are identical for both versions, and
  identical to the options of the Round 4 PAD4 build.
- In the preprocessed file `force_lj.2.cpp`, "j * 4" appears 16 times (PAD4 active)
  and "pragma simd" does not appear (SIMD disabled).
- The disassembly of `force_lj.o` contains 0 `prfm` instructions for the reference and
  8 for the modified version, all of type `prfm pldl1keep`. This confirms that a locality
    of 3 gives a prefetch to L1 on AArch64. Only 4 were expected (one per template instance),
  but GCC generates two copies of the inner loop for each instance (see section 6),
  so there are 8 loops and one prfm in each.
- Text size of the executable: 136005 bytes (reference) and 136197 bytes (prefetch).

## 4. Correctness

For one run of each version (`build/check_ctrl.txt`, `build/check_pf.txt`), the temperature,
energy and pressure are identical at every printed step. At step 400: T = 7.340117e-01,
E = -5.723412e+00, P = 4.104783e-01. The same values were found in the 20 runs of the
benchmark (`results/raw/`).

## 5. Results

Benchmark: 10 pairs of runs with alternating order (odd pairs: reference first, even pairs:
prefetch first), 32000 atoms, 400 steps, 1 MPI process, 1 thread, input `in.lj.miniMD`.
Script: `bench_round5.sh`. Data: `results/PPN_Round5_PAD4_prefetch_10Pairs_400steps.csv`.

| Time (s)       | PAD4     | PAD4 + prefetch | Variation |
|----------------|----------|-----------------|-----------|
| mean t_total   | 2.987901 | 3.076962        | +2.98 %   |
| median t_total | 2.987117 | 3.032499        | +1.52 %   |
| mean t_force   | 2.379615 | 2.464341        | +3.56 %   |
| median t_force | 2.374634 | 2.427656        | +2.23 %   |

The version with prefetch is slower in all 10 pairs, for both execution orders. The
variation of t_total per pair is between +0.50 % and +8.71 %. The first two pairs show a
larger slowdown (+6.23 % and +8.71 %); without them the variation is +1.85 % for t_total
and +2.32 % for t_force. These two pairs are kept in the results.

## 6. Static analysis (MAQAO CQA)

MAQAO 2026.1.0 (/opt/maqao.aarch64.2026.1.0/bin/maqao) was used with the same command
for the three binaries (Round 4 PAD4, reference, prefetch):

    maqao cqa <binary> --fct-loops=ForceLJ uarch=ARM_NEOVERSE_V2 --output-format=csv

The model ARM_NEOVERSE_V2 has to be given by hand because the M3 is not supported.
The values for the hot loop of the Round 4 binary and of the reference are exactly the
same (4.0625 cycles per iteration for the loop at lines 224-246), so the analysis is
consistent with Round 4.

In the binary, the inner loop of compute_halfneigh appears 8 times: 4 template instances,
each one duplicated by GCC (loops 50/51, 65/66, 88/89, 103/104, with identical values in
each pair). The loops with 2 paths correspond to GHOST_NEWTON = 1, which is the case used
in the tests. Loops 65/66 are used when the energy is not computed, loops 103/104 when it
is computed.

| Loop (GHOST_NEWTON = 1) | PAD4 (cycles) | PAD4 + prefetch (cycles) | Variation |
|-------------------------|---------------|--------------------------|-----------|
| 65/66 (EVFLAG = 0)      | 4.0625        | 4.46875                  | +10.0 %   |
| 103/104 (EVFLAG = 1)    | 4.6875        | 5.0                      | +6.7 %    |

(L1 cycles per iteration, average over the paths.) For loops 65/66 the average number of
instructions goes from 30.5 to 35.5, and the number of paths from 2 to 4 because of the
test `k + 8 < numneighs`. The path without force computation (rsq >= cutoff) goes from
2.125 to 3.0 cycles when the prefetch is done, and the path with force computation from
6.0 to 6.375 cycles.

It should be noted that the CQA "L1" values assume that all data are in the L1 cache.
With this assumption a prefetch can only add instructions, so this result is consistent
with the measured slowdown but cannot show whether the data were already in cache.
The static increase (+10 %) is also larger than the measured one (+3.6 % on t_force);
the model is a Neoverse V2 and not the M3, and out-of-order execution is not fully taken
into account.

CSV files and HTML reports: `maqao/`.

## 7. Conclusion
With a distance of 8 and a locality of 3, software prefetching increases the execution
time by about 3 % (total) and 3.6 % (force computation), without changing the physical
results. This modification is not kept.

The cause of the slowdown is not fully proven. The MAQAO analysis shows that the prefetch
adds about 5 instructions and 0.4 cycles per iteration in the hot loop, which is
consistent with the measurements. The most likely explanation is that the coordinates
are already in cache, so the prefetch brings no gain and only adds work, but no hardware
counters were measured to confirm it. Other distances (4, 16) and a locality of 1 were
not tested.