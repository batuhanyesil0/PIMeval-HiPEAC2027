#!/bin/zsh
# Ek olcum: relu, 1 thread, 3 surum x 3 mimari x (1 isinma + 3). Yaklasik 1-1.5 saat.
# Once uygulamalari kapat (yalniz Terminal ve Finder acik kalsin), yoksa olcum bekler.
# Sonunda ozet tablolari yeniden uretir ve geri_ac.sh ile kapatilanlari geri acar.
S=${0:A:h}
cd $S
caffeinate -dimsu -w $$ &
geri() { zsh $S/geri_ac_relu1t.sh > $S/geri_ac_relu1t.log 2>&1 }
trap geri EXIT
echo "RELU1T BASLADI $(date '+%Y-%m-%d %H:%M:%S')" >> $S/manifest.txt
python3 -u olcum3.py relu1t > $S/konsol_relu1t.txt 2>&1
python3 -u ozet.py          > $S/konsol_ozet.txt 2>&1
echo "RELU1T BITTI $(date '+%Y-%m-%d %H:%M:%S')" >> $S/manifest.txt
