#!/bin/bash
# Round 6 : 10 paires PAD4 (ctrl) / PAD4 + __restrict__ (rs), ordre alterne
# le code machine de ctrl et rs est identique -> test A/A (bruit de mesure)
# 32000 atomes, 400 pas, 1 MPI, 1 thread

OUT=/root/round6-bench
mkdir -p $OUT/raw
CSV=$OUT/PPN_Round6_PAD4_restrict_10Pairs_400steps.csv
echo "pair,order,pad4_total,rs_total,pad4_force,rs_force" > $CSV

for i in 1 2 3 4 5 6 7 8 9 10
do
  # paire impaire : PAD4 puis RS, paire paire : RS puis PAD4
  if [ $((i % 2)) -eq 1 ]; then
    order="PAD4-RS"; list="ctrl rs"
  else
    order="RS-PAD4"; list="rs ctrl"
  fi

  for v in $list
  do
    cd /root/minimd-pad4-$v
    OMP_NUM_THREADS=1 ./miniMD_openmpi -i in.lj.miniMD -s 20 -n 400 -t 1 > $OUT/raw/pair${i}_$v.txt 2>&1
  done

  # colonne 5 = t_total, colonne 6 = t_force dans la ligne PERF_SUMMARY
  c_total=$(grep PERF_SUMMARY $OUT/raw/pair${i}_ctrl.txt | tail -1 | awk '{print $5}')
  c_force=$(grep PERF_SUMMARY $OUT/raw/pair${i}_ctrl.txt | tail -1 | awk '{print $6}')
  r_total=$(grep PERF_SUMMARY $OUT/raw/pair${i}_rs.txt | tail -1 | awk '{print $5}')
  r_force=$(grep PERF_SUMMARY $OUT/raw/pair${i}_rs.txt | tail -1 | awk '{print $6}')

  echo "$i,$order,$c_total,$r_total,$c_force,$r_force" >> $CSV
  echo "pair $i ($order) : PAD4 $c_total s, RS $r_total s"
done