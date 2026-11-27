#!/bin/bash
# Final (decomposition) : 10 paires baseline original (PAD3) / PAD4 ctrl (R1-3 + PAD4), ordre alterne
# but : mesurer la part de R1-3 + PAD4 dans le gain total
# 32000 atomes, 400 pas, 1 MPI, 1 thread

OUT=/root/final-split-bench
mkdir -p $OUT/raw
CSV=$OUT/PPN_Final_baseline_vs_pad4_10Pairs_400steps.csv
echo "pair,order,base_total,pad4_total,base_force,pad4_force" > $CSV

for i in 1 2 3 4 5 6 7 8 9 10
do
  # paire impaire : BASE puis PAD4, paire paire : PAD4 puis BASE
  if [ $((i % 2)) -eq 1 ]; then
    order="BASE-PAD4"; list="base-ctrl pad4-ctrl"
  else
    order="PAD4-BASE"; list="pad4-ctrl base-ctrl"
  fi

  for v in $list
  do
    cd /root/minimd-$v
    OMP_NUM_THREADS=1 ./miniMD_openmpi -i in.lj.miniMD -s 20 -n 400 -t 1 > $OUT/raw/pair${i}_$v.txt 2>&1
  done

  # colonne 5 = t_total, colonne 6 = t_force dans la ligne PERF_SUMMARY
  b_total=$(grep PERF_SUMMARY $OUT/raw/pair${i}_base-ctrl.txt | tail -1 | awk '{print $5}')
  b_force=$(grep PERF_SUMMARY $OUT/raw/pair${i}_base-ctrl.txt | tail -1 | awk '{print $6}')
  p_total=$(grep PERF_SUMMARY $OUT/raw/pair${i}_pad4-ctrl.txt | tail -1 | awk '{print $5}')
  p_force=$(grep PERF_SUMMARY $OUT/raw/pair${i}_pad4-ctrl.txt | tail -1 | awk '{print $6}')

  echo "$i,$order,$b_total,$p_total,$b_force,$p_force" >> $CSV
  echo "pair $i ($order) : BASE $b_total s, PAD4 $p_total s"
done