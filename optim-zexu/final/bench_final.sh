#!/bin/bash
# Final : 10 paires baseline original (PAD3) / version finale (R1-3 + PAD4 + R7), ordre alterne
# 32000 atomes, 400 pas, 1 MPI, 1 thread

OUT=/root/final-bench
mkdir -p $OUT/raw
CSV=$OUT/PPN_Final_baseline_vs_best_10Pairs_400steps.csv
echo "pair,order,base_total,best_total,base_force,best_force" > $CSV

for i in 1 2 3 4 5 6 7 8 9 10
do
  # paire impaire : BASE puis BEST, paire paire : BEST puis BASE
  if [ $((i % 2)) -eq 1 ]; then
    order="BASE-BEST"; list="base-ctrl pad4-cst"
  else
    order="BEST-BASE"; list="pad4-cst base-ctrl"
  fi

  for v in $list
  do
    cd /root/minimd-$v
    OMP_NUM_THREADS=1 ./miniMD_openmpi -i in.lj.miniMD -s 20 -n 400 -t 1 > $OUT/raw/pair${i}_$v.txt 2>&1
  done

  # colonne 5 = t_total, colonne 6 = t_force dans la ligne PERF_SUMMARY
  b_total=$(grep PERF_SUMMARY $OUT/raw/pair${i}_base-ctrl.txt | tail -1 | awk '{print $5}')
  b_force=$(grep PERF_SUMMARY $OUT/raw/pair${i}_base-ctrl.txt | tail -1 | awk '{print $6}')
  f_total=$(grep PERF_SUMMARY $OUT/raw/pair${i}_pad4-cst.txt | tail -1 | awk '{print $5}')
  f_force=$(grep PERF_SUMMARY $OUT/raw/pair${i}_pad4-cst.txt | tail -1 | awk '{print $6}')

  echo "$i,$order,$b_total,$f_total,$b_force,$f_force" >> $CSV
  echo "pair $i ($order) : BASE $b_total s, BEST $f_total s"
done