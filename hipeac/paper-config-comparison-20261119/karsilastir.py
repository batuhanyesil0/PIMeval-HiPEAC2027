#!/usr/bin/env python3
"""Makalenin Sekil 6'si (CPU'ya gore hizlanma, PDF vektor ciziminden okundu: makale_sekil6.csv) ile bizim modelin
ciktisini (sonuc.csv) karsilastirir. CPU suresi bizde yok (EPYC 7742), ama ayni benchmark icin iki mimarinin
hizlanma orani CPU suresinden bagimsizdir:  S_a / S_ref = T_ref / T_a.  Referans: Fulcrum.
Kernel suresi = modellenen PIM komut suresi + host suresi (host suresi bizim makinede olculur; makalede EPYC).
Ayrica kernel+veri tasima: makalenin S_dm/S_k = T_k / (T_k + T_kopya / u) iliskisinden u (efektif bant genisligi
orani) her benchmark/mimari icin geri hesaplanir. Cikti: karsilastirma.csv, kopya_u.csv"""
import csv, math, os

S = os.path.dirname(os.path.abspath(__file__))
P = {(r["arch"], r["bench"], r["metric"]): float(r["speedup_over_cpu"]) for r in csv.DictReader(open(os.path.join(S, "makale_sekil6.csv")))}
O = {}
for r in csv.DictReader(open(os.path.join(S, "sonuc.csv"))):
    if r["exit"] != "0": continue
    O[(r["arch"], r["bench"])] = r
REF = "FULCRUM"
NAME = {"BITSIMD_V_AP": "Bit-serial", "BANK_LEVEL": "Bank-level", "FULCRUM": "Fulcrum"}


def kernel_ms(r):
    return float(r["pim_ms"]) + (float(r["host_ms"]) if r["host_ms"] else 0.0)


rows, urows = [], []
for bench in ["axpy", "gemm", "kmeans", "radix-sort", "prefix-sum", "aes"]:
    if (REF, bench) not in O: continue
    tref = kernel_ms(O[(REF, bench)])
    for a in ["BITSIMD_V_AP", "BANK_LEVEL"]:
        if (a, bench) not in O: continue
        paper = P[(a, bench, "kernel")] / P[(REF, bench, "kernel")]
        ours = tref / kernel_ms(O[(a, bench)])
        rows.append([bench, f"{NAME[a]}/{NAME[REF]}", f"{paper:.4g}", f"{ours:.4g}", f"{ours / paper:.3f}",
                     "evet" if O[(a, bench)]["host_ms"] not in ("", "0.000") else "hayir"])
    for a in ["BITSIMD_V_AP", "FULCRUM", "BANK_LEVEL"]:
        if (a, bench) not in O: continue
        k, dm = P[(a, bench, "kernel")], P[(a, bench, "kernel_dm")]
        tk, tc = kernel_ms(O[(a, bench)]), float(O[(a, bench)]["copy_ms"])
        if dm < k * 0.999 and tc > 0:
            u = tc / (tk * (k / dm - 1))
            urows.append([bench, NAME[a], f"{k:.4g}", f"{dm:.4g}", f"{tk:.4g}", f"{tc:.4g}", f"{u:.3f}"])

with open(os.path.join(S, "karsilastirma.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["bench", "pair", "paper_ratio", "ours_ratio", "ours_over_paper", "host_time_included"])
    w.writerows(rows)
with open(os.path.join(S, "kopya_u.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["bench", "arch", "paper_S_kernel", "paper_S_kernel_dm", "ours_kernel_ms", "ours_copy_ms_peak", "implied_u"])
    w.writerows(urows)
for r in rows: print(*r, sep="\t")
print()
for r in urows: print(*r, sep="\t")
d = [abs(math.log(float(r[4]))) for r in rows]
print(f"\n{len(rows)} oran; |sapma| medyan {math.exp(sorted(d)[len(d) // 2]):.3f}x")
