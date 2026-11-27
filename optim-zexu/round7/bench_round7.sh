#!/bin/bash
# Round 7 : 10 paires PAD4 (ctrl) / PAD4 + sigma6, epsilon constants (cst), ordre alterne
# 32000 atomes, 400 pas, 1 MPI, 1 thread

OUT=/root/round7-bench
mkdir -p $OUT/raw
CSV=$OUT/PPN_Round7_PAD4_constparams_10Pairs_400steps.csv
echo "pair,order,pad4_total,cst_total,pad4_force,cst_force" > $CSV

for i in 1 2 3 4 5 6 7 8 9 10
do
  # paire impaire : PAD4 puis CST, paire paire : CST puis PAD4
  if [ $((i % 2)) -eq 1 ]; then
    order="PAD4-CST"; list="ctrl cst"
  else
    order="CST-PAD4"; list="cst ctrl"
  fi

  for v in $list
  do
    cd /root/minimd-pad4-$v
    OMP_NUM_THREADS=1 ./miniMD_openmpi -i in.lj.miniMD -s 20 -n 400 -t 1 > $OUT/raw/pair${i}_$v.txt 2>&1
  done

  # colonne 5 = t_total, colonne 6 = t_force dans la ligne PERF_SUMMARY
  c_total=$(grep PERF_SUMMARY $OUT/raw/pair${i}_ctrl.txt | tail -1 | awk '{print $5}')
  c_force=$(grep PERF_SUMMARY $OUT/raw/pair${i}_ctrl.txt | tail -1 | awk '{print $6}')
  s_total=$(grep PERF_SUMMARY $OUT/raw/pair${i}_cst.txt | tail -1 | awk '{print $5}')
  s_force=$(grep PERF_SUMMARY $OUT/raw/pair${i}_cst.txt | tail -1 | awk '{print $6}')

  echo "$i,$order,$c_total,$s_total,$c_force,$s_force" >> $CSV
  echo "pair $i ($order) : PAD4 $c_total s, CST $s_total s"
done