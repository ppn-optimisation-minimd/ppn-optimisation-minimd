# Round 7 - Constant LJ parameters (sigma6, epsilon) in compute_halfneigh

## 1. Modification

The modification concerns only the function `compute_halfneigh` in `force_lj.cpp`.
In the same way as `cutforcesq0` in Round 2, the values `sigma6[0]` and `epsilon[0]`
are read once before the loops:

    //Round 7:sigma6 et epsilon identiques pour tous les types (ljs.cpp l.300-303)
    const MMD_float sigma6_0 = sigma6[0];
    const MMD_float epsilon_0 = epsilon[0];

In the inner loop, `type_j` and `type_ij` were removed and `sigma6[type_ij]`,
`epsilon[type_ij]` were replaced by `sigma6_0` and `epsilon_0` (force and energy).
`type_i` was removed since it is no longer used. The LJ formula is unchanged.
Base file: Round 3 + PAD4 (Docker version, `backup/force_lj.cpp.before`). Diff: `round7.diff`.

## 2. Justification and hypothesis

In MiniMD, all pairs of atom types use the same parameters:

- `ForceLJ::setup()` (force_lj.cpp, line 68) sets every element of `cutforcesq`
  to `cutforce * cutforce`;
- `ljs.cpp` (lines 300-303) sets every element of `epsilon`, `sigma` and `sigma6`
  from the single pair (epsilon, sigma) read in the input file.

The input file has no way to give different parameters to different types. So, with the
current MiniMD code, using the element 0 gives exactly the same values. This also shows
that the restriction noted for Round 2 (`cutforcesq0`) does not apply to MiniMD as it is.
Both modifications would become wrong only if MiniMD was changed to support
type-dependent parameters.

When the distance is below the cutoff, the original loop reads `type[j]` (indirect
access, like `x[j]`), computes `type_ij`, and reads `sigma6[type_ij]` and
`epsilon[type_ij]`. Unlike Round 3, these operations are removed completely, which the
compiler cannot do by itself since it does not know that all elements are equal.
A reduction of the time of the force computation was expected.

## 3. Experimental setup

- First edit was incomplete: the old line `force = ... epsilon[type_ij]` was not removed
  (double declaration). This was seen in the diff before compilation and corrected.
- Docker directory: `/root/minimd-pad4-cst` (copy of `/root/minimd-pad4`, old build
  removed). Reference: `/root/minimd-pad4-ctrl` from Round 5.
- Build command (same as Rounds 5 and 6):

      make openmpi AVX=no SIMD=no PAD4=yes DEBUG=yes CC="mpicxx -mcpu=native -fno-inline-functions -fno-omit-frame-pointer"

- Compiler options recorded in force_lj.o: identical to the reference.
- Build log: `build/build_cst.log`.

## 4. Generated code

- Text size of the executable: 136005 bytes (reference), 134973 bytes (constant
  parameters), i.e. -1032 bytes.
- Disassembly of `force_lj.o`: 2317 lines (reference), 2049 lines (constant parameters).

## 5. Correctness

One run (`build/check_cst.txt`) and the 20 benchmark runs: temperature, energy and
pressure are identical to the reference at every printed step (step 400:
T = 7.340117e-01, E = -5.723412e+00, P = 4.104783e-01).

## 6. Results

Same protocol as Rounds 5 and 6: 10 pairs with alternating order, 32000 atoms,
400 steps, 1 MPI process, 1 thread. Script: `bench_round7.sh`.
Data: `results/PPN_Round7_PAD4_constparams_10Pairs_400steps.csv`.

| Time (s)       | PAD4     | PAD4 + const. param. | Variation |
|----------------|----------|----------------------|-----------|
| mean t_total   | 2.955558 | 2.870414             | -2.88 %   |
| median t_total | 2.954560 | 2.870542             | -2.84 %   |
| mean t_force   | 2.353726 | 2.269702             | -3.57 %   |
| median t_force | 2.352155 | 2.270091             | -3.49 %   |

The modified version is faster in all 10 pairs, for both execution orders. The
variation per pair is between -2.41 % and -3.27 % for t_total and between -3.10 % and
-4.07 % for t_force. Mean and median are very close, so no isolated slow run affected
the result. All pairs are outside the noise measured with the A/A test of Round 6
(about +/- 0.8 % for most pairs).

## 7. Static analysis (MAQAO CQA)

Same command as Round 5:

    maqao cqa <binary> --fct-loops=ForceLJ uarch=ARM_NEOVERSE_V2 --output-format=csv

Files: `maqao/minimd-pad4-ctrl.csv`, `maqao/minimd-pad4-cst.csv`, HTML in `maqao/html-cst`.

For the loop used in the tests (GHOST_NEWTON = 1, EVFLAG = 0: loops 65/66 in the
reference, loop 64 in the modified version), path with force computation:

| Metric                 | PAD4 | Const. param. |
|------------------------|------|---------------|
| Instructions           | 44   | 37            |
| Front-end (cycles)     | 5.5  | 4.625         |
| Dispatch (cycles)      | 6.0  | 6.0           |
| RecMII min (cycles)    | 2    | 0             |
| L1 cycles              | 6.0  | 6.0           |

The average over the paths stays 4.0625 cycles per iteration. For the loop with energy
computation (103/104 -> 100), the instructions of the force path go from 50 to 42,
and the L1 cycles stay 7.25.

So 7 instructions are removed in the force path, but the predicted number of cycles
does not change, because the bottleneck in the model is the dispatch (6 cycles), probably
due to the division `1.0 / rsq`. Also, the inner loop is no longer duplicated by GCC:
4 loops instead of 8 in the reference (the reason was not studied).

## 8. Conclusion

Using constant LJ parameters reduces the execution time by about 2.9 % (total) and
3.5 % (force computation), in all 10 pairs, without changing the physical results.
This is the first source modification with a clear measured gain in this study.

The MAQAO static model does not predict this gain. A possible explanation is that the
removed access `type[j]` is an indirect memory access, whose cost is not represented
in the L1 model of CQA, but this was not verified with hardware counters. The model
being a Neoverse V2 and not the M3 can also explain part of the difference.

The modification is valid only because all type pairs have the same parameters in
MiniMD. This condition, with the references to `force_lj.cpp` line 68 and `ljs.cpp`
lines 300-303, should be cited in the report.