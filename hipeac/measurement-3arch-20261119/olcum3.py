#!/usr/bin/env python3
"""19 Kasim 2026 tam olcum. Kullanim: python3 olcum3.py ana|tarama|dagitim

Surumler (version):
  U = 19ae831  orijinal (upstream), ~/pim-baseline
  H = 48b0387  hizli yollar + eski thread havuzu, build/H
  N = 6b4922e  hizli yollar + yeni thread havuzu (probe), build/N
Mimariler: BANK_LEVEL, FULCRUM, BITSIMD_V_AP (PIMEVAL_SIM_TARGET ile).

ana     : faz 12T (1 isinma + 5 tekrar, 3 surum) ve faz 1T (1 isinma + 3 tekrar, 3 surum, relu haric)
tarama  : yalniz N, 12T, PIMEVAL_PAR_GRAIN_US in {5,10,20,40,80}, relu haric, 1 isinma + 3 tekrar
dagitim : yalniz N, 12T, PIMEVAL_DISPATCH_STATS=1, tek gecis (sure degil, karar sayaclari)

Her tekrarda (mimari, benchmark) sirasi ve surum sirasi rastgele karistirilir.
Her kosudan once ve sonra yalniz Terminal ve Finder acik olmali ve islemci isil kisitlamada olmamali;
degilse beklenir, kosu sirasinda bozulduysa kosu tekrarlanir.
Satirlar kosu biter bitmez CSV'ye yazilir; yarida kesilse bile o ana kadarki veri kalir.
"""
import csv, datetime, hashlib, os, random, re, subprocess, sys, time

S = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(S, "olcum")
LOGS = os.path.join(OUT, "logs")
os.makedirs(LOGS, exist_ok=True)
HOME = os.path.expanduser("~")
ROOT = {"U": HOME + "/pim-baseline", "H": S + "/build/H", "N": S + "/build/N"}
COMMIT = {"U": "19ae831", "H": "48b0387", "N": "6b4922e"}
ARCHS = ["PIM_DEVICE_BANK_LEVEL", "PIM_DEVICE_FULCRUM", "PIM_DEVICE_BITSIMD_V_AP"]
B = [("vec-add", "vec-add.out", "-l 800000000"), ("axpy", "axpy.out", "-l 600000000"),
     ("relu", "relu.out", "-r 2048 -c 2048 -d 256"), ("brightness", "brightness.out", ""),
     ("gemv", "gemv.out", "-r 4194304 -d 64"), ("gemm", "gemm.out", "-r 4096 -d 1024 -z 512"),
     ("linear-regression", "lr.out", "-l 100000000"), ("kmeans", "km.out", "-p 4000000 -k 10 -d 4 -r 5"),
     ("knn", "knn.out", "-n 4000000 -m 100 -d 4 -k 5"), ("hdc", "hdc.out", "-d 2048 -R 1024 -Q 1024"),
     ("prefix-sum", "prefix-sum.out", "-l 40000000"), ("radix-sort", "radix-sort.out", "-n 4000000 -v f"),
     ("histogram", "hist.out", ""), ("triangle-count", "tc.out", "-i ../Dataset/v18772_symetric")]
ALLOWED = {"Terminal", "Finder"}
TIMEOUT_S = 3600


def apps():
    r = subprocess.run(["osascript", "-e", 'tell application "System Events" to get name of (processes where background only is false)'],
                       capture_output=True, text=True)
    return {a.strip() for a in r.stdout.split(",") if a.strip()}


def clean():
    extra = apps() - ALLOWED
    t = re.search(r"CPU_Speed_Limit\s*=\s*(\d+)", subprocess.run(["pmset", "-g", "therm"], capture_output=True, text=True).stdout)
    return extra, int(t.group(1)) if t else 100


def wait_clean():
    while True:
        extra, sl = clean()
        if not extra and sl == 100:
            return
        print(f"BEKLE acik={sorted(extra)} hiz_siniri={sl}", flush=True)
        time.sleep(20)


def stats_hash(text):
    """Modellenen PIM istatistiklerinin ozeti (host suresi satirlari haric): surumler arasinda ayni olmali."""
    i = text.find("Data Copy Stats:")
    if i < 0:
        return "none"
    body = "\n".join(l for l in text[i:].splitlines() if l.strip() and "elapsed time" not in l)
    return hashlib.sha256(body.encode()).hexdigest()[:12]


def num(pat, text, cast=float):
    m = re.search(pat, text)
    return cast(m.group(1).replace(",", ".")) if m else ""


FIELDS = ["phase", "threads", "rep", "warmup", "arch", "bench", "version", "commit", "grain_us",
          "wall_s", "user_s", "sys_s", "maxrss_bytes", "invol_cs", "exit", "stats_hash", "load1", "start_time"]


class Runner:
    def __init__(self, csv_name):
        path = os.path.join(OUT, csv_name)
        new = not os.path.exists(path)
        self.f = open(path, "a", newline="", buffering=1)
        self.w = csv.writer(self.f)
        if new:
            self.w.writerow(FIELDS)
        self.n = 0

    def run(self, phase, rep, arch, bench, version, threads, grain=None, extra_env=None):
        binary, args = next((b, a) for n, b, a in B if n == bench)
        env = {k: v for k, v in os.environ.items() if not k.startswith("PIMEVAL_")}
        env["PIMEVAL_SIM_TARGET"] = arch
        if threads == 1:
            env["PIMEVAL_MAX_NUM_THREADS"] = "1"
        if grain is not None:
            env["PIMEVAL_PAR_GRAIN_US"] = str(grain)
        env.update(extra_env or {})
        cwd = f"{ROOT[version]}/PIMbench/{bench}/PIM"
        while True:
            wait_clean()
            load = os.getloadavg()[0]
            start = datetime.datetime.now().isoformat(timespec="seconds")
            t0 = time.perf_counter()
            try:
                p = subprocess.run(["/usr/bin/time", "-l", "./" + binary] + args.split(), cwd=cwd, env=env,
                                   capture_output=True, text=True, timeout=TIMEOUT_S)
                out, err, code = p.stdout, p.stderr, p.returncode
            except subprocess.TimeoutExpired as e:
                out, err, code = (e.stdout or b"").decode(errors="replace"), (e.stderr or b"").decode(errors="replace"), "TIMEOUT"
            wall = time.perf_counter() - t0
            extra, sl = clean()
            if extra or sl < 100:
                print(f"BOZULDU {phase} {arch} {bench} {version} acik={sorted(extra)} hiz_siniri={sl} -> tekrar", flush=True)
                continue
            break
        tag = f"{phase}_r{rep}_{arch[11:]}_{bench}_{version}" + (f"_g{grain}" if grain is not None else "")
        with open(os.path.join(LOGS, tag + ".log"), "w") as lf:
            lf.write(out + "\n--- stderr\n" + err)
        self.w.writerow([phase, threads, rep, int(rep == 0), arch[11:], bench, version, COMMIT[version],
                         grain if grain is not None else "",
                         f"{wall:.4f}", num(r"([\d,\.]+) user", err), num(r"([\d,\.]+) sys", err),
                         num(r"(\d+)\s+maximum resident", err, int), num(r"(\d+)\s+involuntary context", err, int),
                         code, stats_hash(out), f"{load:.2f}", start])
        self.n += 1
        print(f"[{self.n}] {datetime.datetime.now():%H:%M:%S} {phase} r{rep} {arch[11:]:13s} {bench:18s} {version}"
              + (f" g{grain}" if grain is not None else "") + f" {wall:8.3f}s exit={code}", flush=True)
        return out, err


def ana():
    r = Runner("ham_olcum.csv")
    rng = random.Random(20261119)
    for phase, threads, reps, skip in (("12T", 12, 5, set()), ("1T", 1, 3, {"relu"})):
        for rep in range(reps + 1):  # rep 0 = isinma
            order = [(a, b[0]) for a in ARCHS for b in B if b[0] not in skip]
            rng.shuffle(order)
            for arch, bench in order:
                arms = ["U", "H", "N"]
                rng.shuffle(arms)
                for v in arms:
                    r.run(phase, rep, arch, bench, v, threads)
    print("ANA_BITTI", flush=True)


def tarama():
    r = Runner("tarama_grain.csv")
    rng = random.Random(201911190)
    for rep in range(4):  # rep 0 = isinma
        order = [(a, b[0], g) for a in ARCHS for b in B if b[0] != "relu" for g in (5, 10, 20, 40, 80)]
        rng.shuffle(order)
        for arch, bench, g in order:
            r.run("GRAIN", rep, arch, bench, "N", 12, grain=g)
    print("TARAMA_BITTI", flush=True)


def dagitim():
    r = Runner("dagitim_sure.csv")
    path = os.path.join(OUT, "dagitim_kararlari.csv")
    new = not os.path.exists(path)
    f = open(path, "a", newline="", buffering=1)
    w = csv.writer(f)
    keys = ["cmds", "measured", "long", "cold", "acted_wrong", "acted_wrong_clear"]
    if new:
        w.writerow(["arch", "bench", "version", "commit"] + keys)
    for arch in ARCHS:
        for bench, _, _ in B:
            out, err = r.run("DISPATCH", 1, arch, bench, "N", 12, extra_env={"PIMEVAL_DISPATCH_STATS": "1"})
            m = re.search(r"PIM-Dispatch: .*", err)
            vals = [num(rf"\b{k}=(\d+)", m.group(0), int) if m else "" for k in keys]
            w.writerow([arch[11:], bench, "N", COMMIT["N"]] + vals)
    print("DAGITIM_BITTI", flush=True)


def relu1t():
    """Ek olcum: ana olcumde 1T fazinda atlanan relu. Ayni protokol (1 isinma + 3, mimari ve surum sirasi rastgele),
    ayni dosyaya (ham_olcum.csv) phase=1T olarak eklenir."""
    r = Runner("ham_olcum.csv")
    rng = random.Random(20261120)
    for rep in range(4):  # rep 0 = isinma
        order = list(ARCHS)
        rng.shuffle(order)
        for arch in order:
            arms = ["U", "H", "N"]
            rng.shuffle(arms)
            for v in arms:
                r.run("1T", rep, arch, "relu", v, 1)
    print("RELU1T_BITTI", flush=True)


if __name__ == "__main__":
    {"ana": ana, "tarama": tarama, "dagitim": dagitim, "relu1t": relu1t}[sys.argv[1]]()
