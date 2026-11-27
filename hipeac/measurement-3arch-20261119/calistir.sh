#!/bin/zsh
# Tam olcum: ana olcum -> grain taramasi -> dagitim sayaclari -> testler -> ozet -> kapatilanlari geri ac.
# Ne olursa olsun (hata, yarida kesme) sonunda geri_ac.sh calisir.
S=${0:A:h}
cd $S
caffeinate -dimsu -w $$ &
geri() { zsh $S/geri_ac.sh > $S/geri_ac.log 2>&1 }
trap geri EXIT
{
  echo "BASLADI $(date '+%Y-%m-%d %H:%M:%S')"
  sw_vers; sysctl -n machdep.cpu.brand_string hw.ncpu hw.memsize; clang++ --version | head -1
  pmset -g | grep powermode; pmset -g batt | head -1
  for a in U H N; do d=$([[ $a == U ]] && echo $HOME/pim-baseline || echo $S/build/$a); echo "$a $(git -C $d log -1 --format=%h 2>/dev/null || echo tar) lib=$(shasum -a 256 $d/libpimeval/lib/libpimeval.a | cut -c1-16)"; done
} > $S/manifest.txt 2>&1
python3 -u olcum3.py ana     > $S/konsol_ana.txt 2>&1
python3 -u olcum3.py tarama  > $S/konsol_tarama.txt 2>&1
python3 -u olcum3.py dagitim > $S/konsol_dagitim.txt 2>&1
python3 -u ozet.py           > $S/konsol_ozet.txt 2>&1
zsh testler.sh               > $S/konsol_testler.txt 2>&1
echo "BITTI $(date '+%Y-%m-%d %H:%M:%S')" >> $S/manifest.txt
