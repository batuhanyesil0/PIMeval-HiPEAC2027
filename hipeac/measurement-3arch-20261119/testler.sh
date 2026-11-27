#!/bin/zsh
# Dogruluk testleri. U = 19ae831, H = 48b0387, N = 6b4922e; Nf = N, her komutu zorla paralel calistirir.
S=${0:A:h}
OUT=$S/testler
mkdir -p $OUT
typeset -A ROOT; ROOT=(U $HOME/pim-baseline H $S/build/H N $S/build/N)
filt() { grep -v "Number of Threads\|Created thread pool\|Host elapsed\|PIM-Dispatch\|elapsed time" }
LIM=(perl -e 'alarm shift; exec @ARGV')
for a in U; do for t in ${ROOT[$a]}/tests/*(/); do make -C $t perf > /dev/null 2>&1; done; done
# test-fastpath-edge upstream'de yok: kaynagini upstream kutuphanesine karsi derle
clang++ -std=c++17 -O3 ${ROOT[H]}/tests/test-fastpath-edge/test-fastpath-edge.cpp -I ${ROOT[U]}/libpimeval/include -L ${ROOT[U]}/libpimeval/lib -lpimeval -o $OUT/edge_U.out 2>/dev/null; echo "edge (upstream kutuphanesi) derleme exit=$?"
echo "== her test, her surum"
for t in ${ROOT[N]}/tests/*(/); do
  name=${t:t}; [[ $name == test-functional ]] && continue
  for v in U H N Nf; do
    a=${v[1]}; env=(); [[ $v == Nf ]] && env=(PIMEVAL_PAR_MIN_US=0 PIMEVAL_PAR_GRAIN_US=0.001)
    dir=${ROOT[$a]}/tests/$name; bin=($dir/*.out(N))
    if [[ $name == test-fastpath-edge && $a == U ]]; then dir=$OUT; bin=($OUT/edge_U.out); fi
    [[ ${#bin} -eq 0 ]] && { echo "$name $v: ikili yok"; continue; }
    (cd $dir && env $env $LIM 900 ${bin[1]} > $OUT/${name}_$v.raw 2>&1); ec=$?
    filt < $OUT/${name}_$v.raw > $OUT/${name}_$v.txt
    echo "$name $v exit=$ec satir=$(wc -l < $OUT/${name}_$v.txt | tr -d ' ')"
  done
  for v in H N Nf; do [[ -f $OUT/${name}_$v.txt && -f $OUT/${name}_U.txt ]] && echo "   fark U~$v: $(diff $OUT/${name}_U.txt $OUT/${name}_$v.txt | grep -c '^[<>]')"; done
done
echo "== test-functional, 3 mimari"
for tg in PIM_DEVICE_BITSIMD_V_AP PIM_DEVICE_FULCRUM PIM_DEVICE_BANK_LEVEL; do
  for v in U H N Nf; do
    a=${v[1]}; env=(); [[ $v == Nf ]] && env=(PIMEVAL_PAR_MIN_US=0 PIMEVAL_PAR_GRAIN_US=0.001)
    (cd ${ROOT[$a]}/tests/test-functional && env PIMEVAL_SIM_TARGET=$tg $env $LIM 900 ./test-functional.out 2>&1 | filt > $OUT/functional_${tg}_$v.txt)
  done
  echo "$tg satir=$(wc -l < $OUT/functional_${tg}_U.txt | tr -d ' ') fark U~H=$(diff $OUT/functional_${tg}_U.txt $OUT/functional_${tg}_H.txt | grep -c '^[<>]') U~N=$(diff $OUT/functional_${tg}_U.txt $OUT/functional_${tg}_N.txt | grep -c '^[<>]') U~Nf=$(diff $OUT/functional_${tg}_U.txt $OUT/functional_${tg}_Nf.txt | grep -c '^[<>]')"
done
echo "== thread havuzu stres testi (N)"
clang++ -std=c++17 -O3 -I ${ROOT[N]}/libpimeval/src $S/../pool_stress.cpp ${ROOT[N]}/libpimeval/lib/libpimeval.a -o $OUT/pool_stress 2>$OUT/pool_stress_build.log && $LIM 1800 $OUT/pool_stress 100000 2>&1 | tail -3 || echo "pool_stress derlenemedi ya da hata verdi (bkz. pool_stress_build.log)"
echo "== benchmark kendi dogrulamasi (H ve N, vgg sure yuzunden atlandi)"
for a in H N; do
  (cd ${ROOT[$a]} && $LIM 3000 python3 util/verify_benchmarks.py --phase verify --skip vgg13 vgg16 vgg19 --skip-reason "uzun kosu" --outdir $OUT/harness_$a > $OUT/harness_$a.log 2>&1); echo "harness $a exit=$?"
  tail -4 $OUT/harness_$a.log
done
echo TESTLER_BITTI
