#!/usr/bin/env python3
"""Makaleyle karsilastirma: makalenin konfigurasyonu (10 rank, 128 bank, 16 subarray, 4096x8192; Bolum 6 ve Tablo 2)
ve Tablo 1 girdi boyutlariyla, 3 mimaride modellenen PIM suresini toplar. Surum: N (6b4922e); model ciktisi U ile ayni
(stats_hash esitligi, 19 Kasim olcumu). Bu bir sure olcumu degil, modelin ciktisi; makine yuku sonucu etkilemez.
Cikti: sonuc.csv (bir satir = bir kosu), logs/."""
import csv, os, re, subprocess, sys, time

S = os.path.dirname(os.path.abspath(__file__))
N = os.path.expanduser("~/PIMeval-HIPEAC-deney5/hipeac/deney5/olcum-3mimari-20261119/build/N/PIMbench")
ARCHS = ["BITSIMD_V_AP", "FULCRUM", "BANK_LEVEL"]
# (ad, dizin, ikili, argumanlar, config bayragi, not)
B = [
    ("axpy", "axpy/PIM", "axpy.out", "-l 263435456", "-c", "Tablo 1"),
    ("gemm", "gemm/PIM", "gemm.out", "-r 16384 -d 4096 -z 256", "-c", "Tablo 1: z=16384; z=256 ile kosuldu, sure z ile dogrusal (z=128 ile kontrol)"),
    ("gemm-z128", "gemm/PIM", "gemm.out", "-r 16384 -d 4096 -z 128", "-c", "dogrusallik kontrolu"),
    ("prefix-sum", "prefix-sum/PIM", "prefix-sum.out", "-l 1073741824", "-c", "Tablo 1"),
    ("radix-sort", "radix-sort/PIM", "radix-sort.out", "-n 134217728 -v f", "-c", "Tablo 1"),
    ("kmeans", "kmeans/PIM", "km.out", "-p 134217728 -k 20 -d 2 -r 2", "-c", "Tablo 1; iterasyon sayisi makalede yok, oran iterasyondan bagimsiz"),
    ("aes", "aes/PIM", "aes.out", "-l 1073741824", "-d", "Tablo 1"),
]
FIELDS = ["arch", "bench", "args", "copy_bytes", "copy_ms", "copy_mj", "pim_cmds", "pim_ms", "pim_mj", "host_ms",
          "exit", "wall_s", "maxrss_gb", "note"]


def parse(txt):
    r = {}
    m = re.search(r"TOTAL -+ :\s+(\d+) bytes\s+([\d.]+) ms Estimated Runtime\s+([\d.]+) mj", txt)
    if m: r["copy_bytes"], r["copy_ms"], r["copy_mj"] = m.groups()
    m = re.findall(r"TOTAL -+ :\s+(\d+)\s+([\d.]+)\s+([\d.]+)\s", txt)
    if m: r["pim_cmds"], r["pim_ms"], r["pim_mj"] = m[-1]
    m = re.search(r"Host elapsed time: ([\d.]+) ms", txt)
    r["host_ms"] = m.group(1) if m else ""
    m = re.search(r"(\d+)\s+maximum resident set size", txt)
    if m: r["maxrss_gb"] = f"{int(m.group(1)) / 1e9:.1f}"
    return r


only = set(sys.argv[1:])
out = os.path.join(S, "sonuc.csv")
new = not os.path.exists(out)
with open(out, "a", newline="", buffering=1) as f:
    w = csv.DictWriter(f, fieldnames=FIELDS)
    if new: w.writeheader()
    for name, d, binary, args, cflag, note in B:
        if only and name not in only: continue
        for a in ARCHS:
            cfg = os.path.join(S, "cfg", f"makale_{a}_Rank10.cfg")
            log = os.path.join(S, "logs", f"{name}_{a}.log")
            t0 = time.time()
            try:
                p = subprocess.run(["/usr/bin/time", "-l", "./" + binary] + args.split() + [cflag, cfg],
                                   cwd=os.path.join(N, d), capture_output=True, text=True, timeout=3600)
                txt, ec = p.stdout + "\n--- stderr\n" + p.stderr, str(p.returncode)
            except subprocess.TimeoutExpired as e:
                txt, ec = (e.stdout or b"").decode(errors="replace") if isinstance(e.stdout, bytes) else (e.stdout or ""), "TIMEOUT"
            open(log, "w").write(txt)
            row = {"arch": a, "bench": name, "args": args, "exit": ec, "wall_s": f"{time.time() - t0:.1f}", "note": note}
            row.update(parse(txt))
            w.writerow(row)
            print(f"{time.strftime('%H:%M:%S')} {name:12s} {a:13s} exit={ec} pim_ms={row.get('pim_ms')} copy_ms={row.get('copy_ms')} host_ms={row.get('host_ms')} wall={row['wall_s']}s rss={row.get('maxrss_gb')}GB", flush=True)
