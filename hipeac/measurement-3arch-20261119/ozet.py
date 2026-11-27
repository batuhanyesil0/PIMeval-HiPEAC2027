#!/usr/bin/env python3
"""Ham CSV'lerden MATLAB icin ozet tablolar uretir (isinma turlari atilir). Yarim veride de calisir."""
import csv, math, os, statistics as st, collections

S = os.path.dirname(os.path.abspath(__file__))
O = os.path.join(S, "olcum")


def load(name):
    p = os.path.join(O, name)
    return list(csv.DictReader(open(p))) if os.path.exists(p) else []


def f(x):
    return float(x) if x not in ("", None) else float("nan")


rows = [r for r in load("ham_olcum.csv") if r["warmup"] == "0" and r["exit"] == "0"]
g = collections.defaultdict(list)
for r in rows:
    g[(r["arch"], r["threads"], r["bench"], r["version"])].append(r)

med = {}
with open(os.path.join(O, "ozet_medyan.csv"), "w", newline="") as fo:
    w = csv.writer(fo)
    w.writerow(["arch", "threads", "bench", "version", "n", "wall_median_s", "wall_min_s", "wall_max_s",
                "user_median_s", "sys_median_s", "invol_cs_median", "maxrss_median_mb", "speedup_vs_U", "stats_same_as_U"])
    for k in sorted(g):
        rs = g[k]
        wall = [f(r["wall_s"]) for r in rs]
        med[k] = st.median(wall)
    for k in sorted(g):
        rs = g[k]
        a, t, b, v = k
        wall = [f(r["wall_s"]) for r in rs]
        u = med.get((a, t, b, "U"))
        uh = {r["stats_hash"] for r in g.get((a, t, b, "U"), [])}
        same = int({r["stats_hash"] for r in rs} <= uh) if uh else ""
        w.writerow([a, t, b, v, len(rs), f"{med[k]:.4f}", f"{min(wall):.4f}", f"{max(wall):.4f}",
                    f"{st.median(f(r['user_s']) for r in rs):.3f}", f"{st.median(f(r['sys_s']) for r in rs):.3f}",
                    int(st.median(f(r['invol_cs']) for r in rs)), f"{st.median(f(r['maxrss_bytes']) for r in rs) / 1e6:.0f}",
                    f"{u / med[k]:.3f}" if u else "", same])

# geometrik ortalama: brightness haric (milisaniyelik, gurultu baskin), 1T'de relu zaten yok
with open(os.path.join(O, "ozet_geomean.csv"), "w", newline="") as fo:
    w = csv.writer(fo)
    w.writerow(["arch", "threads", "comparison", "n_bench", "geomean", "max", "max_bench", "min", "min_bench"])
    for a in sorted({k[0] for k in med}):
        for t in sorted({k[1] for k in med}):
            for num, den in (("U", "H"), ("U", "N"), ("H", "N")):
                xs = {b: med[(a, t, b, num)] / med[(a, t, b, den)] for (aa, tt, b, v) in med
                      if aa == a and tt == t and v == den and b != "brightness" and (a, t, b, num) in med}
                if not xs:
                    continue
                gm = math.exp(sum(math.log(x) for x in xs.values()) / len(xs))
                bmax, bmin = max(xs, key=xs.get), min(xs, key=xs.get)
                w.writerow([a, t, f"{num}/{den}", len(xs), f"{gm:.3f}", f"{xs[bmax]:.2f}", bmax, f"{xs[bmin]:.3f}", bmin])

# orijinalin en iyi thread ayarina gore (12T ve 1T medyanlarinin kucugu) yeni surumun 12T hizlanmasi
with open(os.path.join(O, "ozet_en_iyi_orijinale_gore.csv"), "w", newline="") as fo:
    w = csv.writer(fo)
    w.writerow(["arch", "bench", "U_12T_s", "U_1T_s", "U_best_s", "N_12T_s", "speedup_vs_U_best"])
    for (a, t, b, v) in sorted(med):
        if t == "12" and v == "N" and (a, "1", b, "U") in med and (a, "12", b, "U") in med:
            ub = min(med[(a, "12", b, "U")], med[(a, "1", b, "U")])
            w.writerow([a, b, f"{med[(a, '12', b, 'U')]:.4f}", f"{med[(a, '1', b, 'U')]:.4f}", f"{ub:.4f}",
                        f"{med[(a, t, b, v)]:.4f}", f"{ub / med[(a, t, b, v)]:.3f}"])

# grain taramasi
tr = [r for r in load("tarama_grain.csv") if r["warmup"] == "0" and r["exit"] == "0"]
gg = collections.defaultdict(list)
for r in tr:
    gg[(r["arch"], r["bench"], r["grain_us"])].append(f(r["wall_s"]))
with open(os.path.join(O, "ozet_tarama_grain.csv"), "w", newline="") as fo:
    w = csv.writer(fo)
    w.writerow(["arch", "bench", "grain_us", "n", "wall_median_s", "relative_to_grain20"])
    for (a, b, gr) in sorted(gg, key=lambda k: (k[0], k[1], float(k[2]))):
        m = st.median(gg[(a, b, gr)])
        ref = gg.get((a, b, "20"))
        w.writerow([a, b, gr, len(gg[(a, b, gr)]), f"{m:.4f}", f"{m / st.median(ref):.3f}" if ref else ""])
print("ozet yazildi:", len(rows), "ana satir,", len(tr), "tarama satiri")
