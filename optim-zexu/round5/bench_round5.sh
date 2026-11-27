#!/bin/bash
# Round 5 : 10 paires PAD4 (ctrl) / PAD4 + prefetch (pf), ordre alterne
# 32000 atomes, 400 pas, 1 MPI, 1 thread

OUT=/root/round5-bench
mkdir -p $OUT/raw
CSV=$OUT/PPN_Round5_PAD4_prefetch_10Pairs_400steps.csv
echo "pair,order,pad4_total,pf_total,pad4_force,pf_force" > $CSV

for i in 1 2 3 4 5 6 7 8 9 10
do
  # paire impaire : PAD4 puis PF, paire paire : PF puis PAD4
  if [ $((i % 2)) -eq 1 ]; then
    order="PAD4-PF"; list="ctrl pf"
  else
    order="PF-PAD4"; list="pf ctrl"
  fi

  for v in $list
  do
    cd /root/minimd-pad4-$v
    OMP_NUM_THREADS=1 ./miniMD_openmpi -i in.lj.miniMD -s 20 -n 400 -t 1 > $OUT/raw/pair${i}_$v.txt 2>&1
  done

  # colonne 5 = t_total, colonne 6 = t_force dans la ligne PERF_SUMMARY
  c_total=$(grep PERF_SUMMARY $OUT/raw/pair${i}_ctrl.txt | tail -1 | awk '{print $5}')
  c_force=$(grep PERF_SUMMARY $OUT/raw/pair${i}_ctrl.txt | tail -1 | awk '{print $6}')
  p_total=$(grep PERF_SUMMARY $OUT/raw/pair${i}_pf.txt | tail -1 | awk '{print $5}')
  p_force=$(grep PERF_SUMMARY $OUT/raw/pair${i}_pf.txt | tail -1 | awk '{print $6}')

  echo "$i,$order,$c_total,$p_total,$c_force,$p_force" >> $CSV
  echo "pair $i ($order) : PAD4 $c_total s, PF $p_total s"
done