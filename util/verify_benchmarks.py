#!/usr/bin/env python3
"""
verify_benchmarks.py -- PIMbench dogrulama harness'i (HiPEAC kontrol listesi madde 2)

=============================================================================
NE KANITLAR, NE KANITLAMAZ
=============================================================================
Bu harness bir benchmark'in *kostugunu* ve *kendi ic dogrulamasinin ne dedigini*
kaydeder. Asagidaki durumlar farkli seylerdir ve karistirilmamalidir:

  OK          Kostu, gercek PIM isi yapti (komut tablosu dolu). Sayisal dogruluk
              HAKKINDA HICBIR SEY SOYLEMEZ. Yalniz smoke fazinda kullanilir.
  PASS        Benchmark'in kendi host-vs-PIM karsilastirmasi ACIK basari mesaji
              bastı. Kanit gucu: o girdi icin dogru.
  PASS?       Dogrulama kodu var ve calisiyor (mutasyon testiyle gosterildi) ama
              basarida mesaj basmiyor. "Hata mesaji yok" demektir. ZAYIF kanit.
  WRONG       Dogrulama acikca hata bildirdi.
  UNVERIFIED  Benchmark'ta gercek bir host-vs-PIM karsilastirmasi YOK. Sonucun
              yanlis oldugu anlamina GELMEZ; dogru oldugu gosterilemiyor demektir.
  FAIL        Kosma hatasi: exit != 0, Abort, tahsis hatasi, komut tablosu bos
              veya beklenen PIM komutu hic uretilmemis.
  TIMEOUT     Sure siniri asildi. Kismi cikti loglanir.
  MISSING     Ikili bulunamadi. SESSIZCE ATLANMAZ; paket basarisiz olur.

Hicbir durumda "butun benchmark'lar dogrulandi" sonucu cikarilamaz. Dogrulamasi
olmayan uygulamalar NO_VERIFY_REASON'da gerekcesiyle listelidir.

=============================================================================
PAKET CIKIS KODU
=============================================================================
  0  Hicbir FAIL/WRONG/TIMEOUT/MISSING yok. (--strict yoksa PASS?/UNVERIFIED
     satirlari cikis kodunu bozmaz; bu "hepsi dogrulandi" DEMEK DEGILDIR.)
  1  En az bir FAIL/WRONG/TIMEOUT/MISSING var.
  2  --strict verildi ve en az bir PASS?/UNVERIFIED/OK-only satiri var, yani
     tam sayisal dogrulama saglanamadi.
  3  Kullanim hatasi (bilinmeyen benchmark adi, mevcut cikti klasoru, vb.)

=============================================================================
KULLANIM
=============================================================================
  python3 util/verify_benchmarks.py                       # smoke + verify + negctl
  python3 util/verify_benchmarks.py --phase smoke
  python3 util/verify_benchmarks.py --only vec-add gemv
  python3 util/verify_benchmarks.py --config configs/taco/PIMeval_Bank_Rank4.cfg
  python3 util/verify_benchmarks.py --strict
  python3 util/verify_benchmarks.py --outdir /yol/klasor [--force]
"""
import argparse, csv, hashlib, json, os, platform, re, signal, subprocess, sys, time
from datetime import datetime

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BENCHDIR = os.path.join(REPO, "PIMbench")

EXPLICIT, SILENT, NONE = "EXPLICIT", "SILENT", "NONE"
STATS_MARKER = "PIM Command Stats"

# Kosma hatasi sinyalleri. Basari mesajindan ONCE degerlendirilir.
HARD_FAIL_PATTERNS = [
    r"\bAbort\b", r"pimAlloc\w* failed", r"PIM-Error", r"Unable to open file",
    r"terminate called", r"Assertion failed", r"Segmentation fault",
    r"std::bad_alloc", r"Failed to get file info", r"Failed to memory map",
]

# name: dict(...)
#   binary        calistirilabilir dosya adi
#   args          KUCUK girdi argumanlari (liste; shell=False ile gecirilir)
#   config_flag   config dosyasinin gectigi bayrak (kaynaktan dogrulandi)
#   verify_class  EXPLICIT | SILENT | NONE
#   has_v_flag    -v bayragi var mi
#   ok            basari regex'i (EXPLICIT icin zorunlu)
#   bad           dogrulama hatasi regex'i
#   expect_cmds   bu komutlardan EN AZ BIRI istatistik tablosunda count>0 olmali
#   timeout       saniye
SPEC = {
 "vec-add": dict(binary="vec-add.out", args=["-l","65536"], config_flag="-c",
   verify_class=SILENT, has_v_flag=True, ok=None, bad=r"Wrong answer for addition",
   expect_cmds=[r"^add\.int32"], timeout=180),
 "axpy": dict(binary="axpy.out", args=["-l","65536"], config_flag="-c",
   verify_class=SILENT, has_v_flag=True, ok=None, bad=r"Wrong answer:",
   expect_cmds=[r"^scaled_add\.int32"], timeout=180),
 "prefix-sum": dict(binary="prefix-sum.out", args=["-l","8192"], config_flag="-c",
   verify_class=SILENT, has_v_flag=True, ok=None, bad=r"Wrong answer for prefix sum",
   expect_cmds=[r"^prefix_sum\.int32"], timeout=180),
 "gemv": dict(binary="gemv.out", args=["-r","256","-d","64"], config_flag="-c",
   verify_class=EXPLICIT, has_v_flag=True, ok=r"Correct Answer!!", bad=r"Wrong answer:",
   expect_cmds=[r"^scaled_add\.int32", r"^broadcast\.int32"], timeout=180),
 "gemm": dict(binary="gemm.out", args=["-r","64","-d","64","-z","64"], config_flag="-c",
   verify_class=SILENT, has_v_flag=True, ok=None, bad=r"Incorrect Result",
   expect_cmds=[r"^mul_scalar\.int32", r"^add\.int32"], timeout=300),
 "linear-regression": dict(binary="lr.out", args=["-l","65536"], config_flag="-c",
   verify_class=EXPLICIT, has_v_flag=True, ok=r"Correct Answer!", bad=r"Wrong answer",
   expect_cmds=[r"^mul\.int32", r"^redsum\.int32"], timeout=180),
 "relu": dict(binary="relu.out", args=["-r","32","-c","32","-d","4"], config_flag="-o",
   verify_class=EXPLICIT, has_v_flag=True, ok=r"Success: PIM results match with CPU",
   bad=r"Failure: PIM results", expect_cmds=[r"^max_scalar\.int32"], timeout=180),
 "convolution": dict(binary="conv.out", args=["-r","24","-c","24","-d","4","-z","4"],
   config_flag="-o", verify_class=EXPLICIT, has_v_flag=True,
   ok=r"Success: PIM results match with CPU", bad=r"Failure: PIM results",
   expect_cmds=[r"^scaled_add\.int32", r"^add\.int32"], timeout=300),
 "pooling": dict(binary="pool.out", args=["-r","24","-c","24","-d","4"], config_flag="-f",
   verify_class=EXPLICIT, has_v_flag=True, ok=r"Success: PIM results match with CPU",
   bad=r"Failure: PIM results", expect_cmds=[r"^max\.int32"], timeout=300),
 "brightness": dict(binary="brightness.out", args=[], config_flag="-c",
   verify_class=EXPLICIT, has_v_flag=True, ok=r"Correct!", bad=r"Wrong PIM answer",
   expect_cmds=[r"^min_scalar\.int16", r"^max_scalar\.int16", r"^add_scalar\.int16"],
   timeout=300),
 "histogram": dict(binary="hist.out", args=[], config_flag="-c",
   verify_class=EXPLICIT, has_v_flag=True, ok=r"Correct!", bad=r"Wrong PIM answer",
   expect_cmds=[r"^eq_scalar\.uint8", r"^redsum\.bool"], timeout=300),
 "image-downsampling": dict(binary="image-downsampling.out", args=[], config_flag="-c",
   verify_class=EXPLICIT, has_v_flag=True, ok=r"PIM Result matches CPU result",
   bad=r"(mismatch at byte|sizes do not match)",
   expect_cmds=[r"^add\.uint8", r"^shift_bits_r\.uint8"], timeout=300),
 "radix-sort": dict(binary="radix-sort.out", args=["-n","8192"], config_flag="-c",
   verify_class=EXPLICIT, has_v_flag=True, ok=r"All correct!", bad=r"Wrong answer!",
   expect_cmds=[r"^eq_scalar\.int32", r"^prefix_sum\.int64"], timeout=300),
 "knn": dict(binary="knn.out", args=["-n","4096","-m","20","-d","2","-k","5"],
   config_flag="-c", verify_class=EXPLICIT, has_v_flag=True,
   ok=r"succes?sfully verified against host", bad=r"KNN verification failed",
   expect_cmds=[r"^abs\.int32", r"^add\.int32"], timeout=300),
 "hdc": dict(binary="hdc.out", args=["-d","512","-R","128","-Q","128"], config_flag="-c",
   verify_class=SILENT, has_v_flag=True, ok=None, bad=r"Incorrect Result",
   expect_cmds=[r"^mul_scalar\.int32", r"^add\.int32"], timeout=600),
 "triangle-count": dict(binary="tc.out", args=["-i","../Dataset/v20_symmetric"],
   config_flag="-c", verify_class=EXPLICIT, has_v_flag=True,
   ok=r"PIM count \((\d+)\) matches CPU count\(\1\)", bad=r"does not match CPU count",
   expect_cmds=[r"^and\.int32", r"^popcount\.int32"], timeout=600),
 "aes": dict(binary="aes.out", args=["-l","4096","-i","@AESIN@"], config_flag="-d",
   verify_class=EXPLICIT, has_v_flag=True,
   ok=r"The input file and the output file are the same",
   bad=r"The input file and the output file are different",
   expect_cmds=[r"^aes_sbox\.uint8", r"^and_scalar\.uint8"], timeout=600),
 # --- dogrulamasi olmayan alti uygulama ---
 "kmeans": dict(binary="km.out", args=["-p","4096","-k","5","-d","2","-r","2"],
   config_flag="-c", verify_class=NONE, has_v_flag=True, ok=None, bad=None,
   expect_cmds=[r"^add\.int32", r"^abs\.int32"], timeout=300),
 "filter-by-key": dict(binary="filter.out", args=["-n","65536"], config_flag="-c",
   verify_class=NONE, has_v_flag=True, ok=None, bad=None,
   expect_cmds=[r"^lt_scalar\.uint64"], timeout=300),
 "random-forest": dict(binary="rf.out", args=["-n","10","-d","10","-m","5"],
   config_flag="-c", verify_class=NONE, has_v_flag=False, ok=None, bad=None,
   expect_cmds=[r"^eq\.int32", r"^lt\.int32", r"^and\.bool"], timeout=300),
 "vgg13": dict(binary="vgg13.out", args=[], config_flag="-c",
   verify_class=NONE, has_v_flag=True, ok=None, bad=None,
   expect_cmds=[r"^scaled_add\.int32", r"^max\.int32"], timeout=1800),
 "vgg16": dict(binary="vgg16.out", args=[], config_flag="-c",
   verify_class=NONE, has_v_flag=True, ok=None, bad=None,
   expect_cmds=[r"^scaled_add\.int32", r"^max\.int32"], timeout=1800),
 "vgg19": dict(binary="vgg19.out", args=[], config_flag="-c",
   verify_class=NONE, has_v_flag=True, ok=None, bad=None,
   expect_cmds=[r"^scaled_add\.int32", r"^max\.int32"], timeout=1800),
}

NO_VERIFY_REASON = {
 "kmeans": "km.cpp: 'if (params.shouldVerify) { }' -- blok BOS, dogrulama kodu yok",
 "filter-by-key": "filter.cpp: -v t yalniz 'X out of Y selected' basiyor; host karsilastirmasi yok",
 "random-forest": "rf.cpp: -v bayragi yok, kaynakta hic dogrulama kodu yok",
 "vgg13": "vgg13.cpp: -v t dogrulama degil, agirlik nicemlemesi seciyor (floatToFixed/binarize); host karsilastirmasi yok. AYRICA util/utilML.h softMaxPIM tamsayi kirpmasi nedeniyle nihai cikti dejenere (tum degerler 0).",
 "vgg16": "vgg16.cpp: ayni -- host karsilastirmasi yok; nihai cikti dejenere (tum degerler 0)",
 "vgg19": "vgg19.cpp: ayni -- host karsilastirmasi yok; nihai cikti dejenere (tum degerler 0)",
}

# Bilinen sayisal sinirlamalar (rapora ayrica gider)
KNOWN_NUMERIC_LIMITATION = {
 n: "softMaxPIM (util/utilML.h) tamsayi uzerinde calisiyor; exp() sonucu int'e "
    "kirpildigi icin softmax cikti vektoru tamamen sifir. Komut karisimi ve "
    "sure modeli etkilenmiyor, sayisal cikti gecersiz."
 for n in ("vgg13","vgg16","vgg19")
}


# ---------------------------------------------------------------- yardimcilar
def _dec(x):
    """bytes / str / None -> str. Akislar AYRI AYRI donusturulur."""
    if x is None:
        return ""
    if isinstance(x, (bytes, bytearray)):
        return bytes(x).decode("utf-8", "replace")
    return str(x)


def run(argv, cwd, timeout):
    """shell=False ile kosar. Timeout'ta surec grubunu oldurur, kismi ciktiyi korur."""
    t0 = time.perf_counter()
    proc = subprocess.Popen(argv, cwd=cwd, stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE, start_new_session=True)
    timed_out = False
    try:
        out_b, err_b = proc.communicate(timeout=timeout)
    except subprocess.TimeoutExpired as exc:
        timed_out = True
        for sig in (signal.SIGTERM, signal.SIGKILL):
            try:
                os.killpg(os.getpgid(proc.pid), sig)
            except (ProcessLookupError, PermissionError):
                pass
            try:
                out_b, err_b = proc.communicate(timeout=15)
                break
            except subprocess.TimeoutExpired:
                out_b, err_b = _dec(exc.stdout), _dec(exc.stderr)
    secs = time.perf_counter() - t0
    return proc.returncode, _dec(out_b), _dec(err_b), secs, timed_out


def parse_stats(text):
    """PIM Command Stats tablosunu (komut, adet) listesine cevirir. Yoksa None."""
    lines = text.split("\n")
    start = None
    for i, line in enumerate(lines):
        if STATS_MARKER in line:
            start = i
            break
    if start is None:
        return None
    rows = []
    for line in lines[start + 2:]:
        if ":" not in line:
            break
        left, right = line.split(":", 1)
        name = left.strip()
        if name.startswith("TOTAL"):
            break
        fields = right.split()
        if not fields:
            break
        try:
            count = int(fields[0])
        except ValueError:
            break
        rows.append((name, count))
    return rows


def hard_failures(text):
    return [p for p in HARD_FAIL_PATTERNS if re.search(p, text)]


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def config_expected_target(cfg_path):
    """config dosyasindan simulation_target okur."""
    try:
        for line in open(cfg_path):
            if line.strip().startswith("simulation_target"):
                return line.split("=", 1)[1].strip()
    except OSError:
        return None
    return None


def classify(name, rc, text, timed_out, verify_on, phase):
    """(durum, not) dondurur. Hata sinyalleri basari mesajindan ONCELIKLI."""
    spec = SPEC[name]
    if timed_out:
        return "TIMEOUT", "sure siniri asildi; kismi cikti loglandi"

    hard = hard_failures(text)
    if hard:
        return "FAIL", "kosma hatasi sinyali: " + ", ".join(hard)
    if rc != 0:
        return "FAIL", f"exit={rc}"

    # Acikca bildirilmis yanlis cevap en guclu olumsuz sinyal: hem basari
    # mesajindan hem "gercek is" kontrollerinden ONCE degerlendirilir.
    if spec["bad"] and re.search(spec["bad"], text):
        return "WRONG", "dogrulama HATA bildirdi"

    rows = parse_stats(text)
    if rows is None:
        return "FAIL", "PIM Command Stats basligi yok (simulator kosmadi)"
    if not rows:
        return "FAIL", "PIM Command Stats tablosu BOS (hic komut uretilmedi)"
    total = sum(c for _, c in rows)
    if total <= 0:
        return "FAIL", f"komut sayisi toplami {total} (pozitif olmali)"
    want = spec["expect_cmds"]
    hit = [w for w in want
           if any(re.search(w, cmd) and cnt > 0 for cmd, cnt in rows)]
    if not hit:
        got = ", ".join(c for c, _ in rows[:6])
        return "FAIL", f"beklenen komut uretilmedi ({' | '.join(want)}); gorulen: {got}"

    work = f"{len(rows)} komut tipi, toplam {total} komut"

    # verify fazinda dogrulamasi olmayan uygulama HER ZAMAN UNVERIFIED olmali;
    # -v bayragi olmamasi (ornegin random-forest) bunu "OK"a cevirmemeli.
    if spec["verify_class"] == NONE and phase == "verify":
        return "UNVERIFIED", NO_VERIFY_REASON.get(name, "gercek dogrulama kodu yok")

    if not verify_on:
        return "OK", f"kostu, gercek is yapti ({work}); sayisal dogrulama YAPILMADI"

    if spec["verify_class"] == NONE:
        return "UNVERIFIED", NO_VERIFY_REASON.get(name, "gercek dogrulama kodu yok")
    if spec["verify_class"] == EXPLICIT:
        if spec["ok"] and re.search(spec["ok"], text):
            return "PASS", f"acik basari mesaji ({work})"
        return "FAIL", "acik basari mesaji YOK (beklenirdi) -- dogrulama kosmadi mi?"
    return "PASS?", f"hata mesaji yok; basari mesaji da yok -- ZAYIF kanit ({work})"


# ------------------------------------------------------------------ ana akis
def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--phase", choices=["smoke", "verify", "both"], default="both")
    ap.add_argument("--only", nargs="*")
    ap.add_argument("--config", default=None, help="PIMeval .cfg (repo kokune gore)")
    ap.add_argument("--outdir", default=None)
    ap.add_argument("--force", action="store_true",
                    help="mevcut ve bos olmayan cikti klasorunu kullan")
    ap.add_argument("--strict", action="store_true",
                    help="PASS?/UNVERIFIED/OK satirlari da tam basari sayilmaz (exit 2)")
    ap.add_argument("--skip", nargs="*", default=[],
                    help="belgelenmis dislama: bu benchmark'lar atlanir ve raporda SKIPPED goruntulenir")
    ap.add_argument("--skip-reason", default="", help="--skip icin gerekce (rapora yazilir)")
    args = ap.parse_args()

    # --- kullanim hatalari: bilinmeyen ad reddedilir -------------------------
    known = set(SPEC)
    for flag, vals in (("--only", args.only or []), ("--skip", args.skip)):
        bad = [v for v in vals if v not in known]
        if bad:
            print(f"HATA: {flag} icin bilinmeyen benchmark adi: {', '.join(bad)}",
                  file=sys.stderr)
            print(f"Gecerli adlar: {', '.join(sorted(known))}", file=sys.stderr)
            return 3
    if args.skip and not args.skip_reason:
        print("HATA: --skip kullanildi ama --skip-reason verilmedi. Dislama "
              "belgelenmeden atlama yapilamaz.", file=sys.stderr)
        return 3

    requested = args.only or sorted(SPEC)
    names = [n for n in requested if n not in args.skip]
    skipped = [n for n in requested if n in args.skip]

    tag = datetime.now().strftime("%Y%m%d-%H%M%S")
    outdir = args.outdir or os.path.join(os.path.expanduser("~"), "pim-results",
                                         f"verify-{tag}")
    if os.path.isdir(outdir) and os.listdir(outdir) and not args.force:
        print(f"HATA: cikti klasoru bos degil: {outdir}\n"
              f"Onceki kosunun uzerine sessizce yazilmaz. --force veya --outdir kullan.",
              file=sys.stderr)
        return 3
    logdir = os.path.join(outdir, "logs")
    os.makedirs(logdir, exist_ok=True)

    # --- config kontrolu ----------------------------------------------------
    cfg_abs = expected_target = None
    if args.config:
        cfg_abs = os.path.abspath(os.path.join(REPO, args.config))
        if not os.path.isfile(cfg_abs):
            print(f"HATA: config dosyasi yok: {cfg_abs}", file=sys.stderr)
            return 3
        expected_target = config_expected_target(cfg_abs)
        if expected_target is None:
            print(f"HATA: config'te simulation_target bulunamadi: {cfg_abs}",
                  file=sys.stderr)
            return 3
        print(f"config: {args.config}  ->  beklenen hedef: {expected_target}")

    # --- aes girdisi: sabit tohumlu -----------------------------------------
    import random
    aes_in = os.path.join(outdir, "aes_input_4096.bin")
    AES_SEED = 20260926
    rng = random.Random(AES_SEED)
    with open(aes_in, "wb") as fh:
        fh.write(bytes(rng.randrange(256) for _ in range(4096)))

    phases = ["smoke", "verify"] if args.phase == "both" else [args.phase]
    rows = []

    def record(**kw):
        rows.append(kw)

    for phase in phases:
        print(f"\n{'=' * 96}\nFAZ: {phase}   (config: {args.config or 'VARSAYILAN'})\n{'=' * 96}")
        print(f"{'benchmark':22} {'durum':11} {'sure(s)':>9}  not")
        print("-" * 96)
        for name in names:
            spec = SPEC[name]
            cwd = os.path.join(BENCHDIR, name, "PIM")
            binpath = os.path.join(cwd, spec["binary"])
            if not os.path.isfile(binpath):
                print(f"{name:22} {'MISSING':11} {'-':>9}  ikili yok: {binpath}")
                record(phase=phase, benchmark=name, status="MISSING",
                       note=f"ikili bulunamadi: {binpath}", argv=None, cwd=cwd,
                       exit_code=None, wall_s=None, timed_out=False,
                       verify_class=spec["verify_class"], log=None, binary_sha256=None)
                continue

            argv = [binpath] + [a.replace("@AESIN@", aes_in) for a in spec["args"]]
            verify_on = (phase == "verify" and spec["has_v_flag"])
            if verify_on:
                argv += ["-v", "t"]
            if cfg_abs:
                argv += [spec["config_flag"], cfg_abs]

            rc, out, err, secs, timed_out = run(argv, cwd, spec["timeout"])
            text = out + err
            status, note = classify(name, rc, text, timed_out, verify_on, phase)

            # config gercekten yuklendi mi
            cfg_note = ""
            if cfg_abs and not timed_out:
                loaded = cfg_abs in text
                tgt_ok = expected_target and (expected_target in text)
                if not loaded or not tgt_ok:
                    status = "FAIL"
                    cfg_note = (f"config aktarilmadi (yol goruldu={loaded}, "
                                f"hedef '{expected_target}' goruldu={tgt_ok})")
                    note = cfg_note

            logpath = os.path.join(logdir, f"{name}__{phase}.log")
            with open(logpath, "w") as fh:
                fh.write(f"# argv: {argv!r}\n# cwd: {cwd}\n# exit: {rc}\n"
                         f"# timed_out: {timed_out}\n# wall_s: {secs!r}\n"
                         f"# status: {status}\n# note: {note}\n"
                         f"{'=' * 70} STDOUT {'=' * 70}\n{out}"
                         f"{'=' * 70} STDERR {'=' * 70}\n{err}")
            record(phase=phase, benchmark=name, status=status, note=note,
                   argv=argv, cwd=cwd, exit_code=rc, wall_s=secs,
                   timed_out=timed_out, verify_class=spec["verify_class"],
                   log=os.path.relpath(logpath, outdir),
                   binary_sha256=sha256(binpath),
                   config=cfg_abs, expected_target=expected_target,
                   known_numeric_limitation=KNOWN_NUMERIC_LIMITATION.get(name))
            print(f"{name:22} {status:11} {secs:9.3f}  {note[:60]}")
        for name in skipped:
            print(f"{name:22} {'SKIPPED':11} {'-':>9}  {args.skip_reason}")
            record(phase=phase, benchmark=name, status="SKIPPED",
                   note=f"belgelenmis dislama: {args.skip_reason}", argv=None,
                   cwd=None, exit_code=None, wall_s=None, timed_out=False,
                   verify_class=SPEC[name]["verify_class"], log=None,
                   binary_sha256=None)

    # --- negatif kontrol: exit 1 VE secenek hatasi mesaji -------------------
    print(f"\n{'=' * 96}\nNEGATIF KONTROL: gecersiz bayrak -> exit 1 VE secenek-hatasi mesaji\n{'=' * 96}")
    print(f"{'benchmark':22} {'durum':11} {'exit':>6}  not")
    print("-" * 96)
    OPT_ERR = r"Unrecognized option"
    for name in names:
        spec = SPEC[name]
        cwd = os.path.join(BENCHDIR, name, "PIM")
        binpath = os.path.join(cwd, spec["binary"])
        if not os.path.isfile(binpath):
            print(f"{name:22} {'MISSING':11} {'-':>6}  ikili yok")
            record(phase="negctl", benchmark=name, status="MISSING",
                   note="ikili bulunamadi", argv=None, cwd=cwd, exit_code=None,
                   wall_s=None, timed_out=False, verify_class="-", log=None,
                   binary_sha256=None)
            continue
        argv = [binpath, "-ZZZ"]
        rc, out, err, secs, timed_out = run(argv, cwd, 60)
        text = out + err
        if timed_out:
            status, note = "FAIL", "timeout -- gecersiz bayrak timeout'a dusmemeli"
        elif rc != 1:
            status, note = "FAIL", f"exit={rc} (tam olarak 1 beklenir; crash da gecerli degil)"
        elif not re.search(OPT_ERR, text):
            status, note = "FAIL", "exit 1 ama 'Unrecognized option' mesaji yok"
        else:
            status, note = "PASS", "exit 1 + secenek-hatasi mesaji"
        logpath = os.path.join(logdir, f"{name}__negctl.log")
        with open(logpath, "w") as fh:
            fh.write(f"# argv: {argv!r}\n# cwd: {cwd}\n# exit: {rc}\n"
                     f"# timed_out: {timed_out}\n# status: {status}\n# note: {note}\n"
                     f"{'=' * 70} STDOUT {'=' * 70}\n{out}"
                     f"{'=' * 70} STDERR {'=' * 70}\n{err}")
        record(phase="negctl", benchmark=name, status=status, note=note, argv=argv,
               cwd=cwd, exit_code=rc, wall_s=secs, timed_out=timed_out,
               verify_class="-", log=os.path.relpath(logpath, outdir),
               binary_sha256=sha256(binpath))
        print(f"{name:22} {status:11} {str(rc):>6}  {note[:60]}")

    # --- manifest ----------------------------------------------------------
    manifest = build_manifest(outdir, args, names, skipped, cfg_abs,
                              expected_target, aes_in, AES_SEED)
    with open(os.path.join(outdir, "manifest.json"), "w") as fh:
        json.dump(manifest, fh, indent=2)
    with open(os.path.join(outdir, "results.json"), "w") as fh:
        json.dump(rows, fh, indent=2)
    fields = ["phase", "benchmark", "status", "exit_code", "wall_s", "timed_out",
              "verify_class", "note", "log", "binary_sha256"]
    with open(os.path.join(outdir, "results.csv"), "w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=fields, extrasaction="ignore")
        w.writeheader()
        for r in rows:
            w.writerow({k: (repr(r[k]) if k == "wall_s" and r[k] is not None else r.get(k))
                        for k in fields})

    return summarize(rows, outdir, args.strict)


def build_manifest(outdir, args, names, skipped, cfg_abs, expected_target,
                   aes_in, aes_seed):
    def git(*a):
        try:
            return subprocess.run(["git"] + list(a), cwd=REPO, capture_output=True,
                                  text=True, check=False).stdout.strip()
        except OSError:
            return "BILINMIYOR"
    dirty = git("status", "--porcelain")
    lib = os.path.join(REPO, "libpimeval", "lib", "libpimeval.a")
    return {
        "generated_at": datetime.now().isoformat(timespec="seconds"),
        "repo": REPO,
        "git_commit": git("rev-parse", "HEAD"),
        "git_branch": git("rev-parse", "--abbrev-ref", "HEAD"),
        "git_dirty": bool(dirty),
        "git_status_porcelain": dirty,
        "git_diff_sha256": hashlib.sha256(git("diff").encode()).hexdigest(),
        "os": platform.platform(),
        "machine": platform.machine(),
        "cpu_count": os.cpu_count(),
        "compiler_version": subprocess.run(["g++", "--version"], capture_output=True,
                                           text=True).stdout.split("\n")[0],
        "build_command_example": "make -B perf  (her PIMbench/<ad>/PIM dizininde)",
        "libpimeval_a_sha256": sha256(lib) if os.path.isfile(lib) else None,
        "config_file": cfg_abs,
        "config_expected_target": expected_target,
        "config_sha256": sha256(cfg_abs) if cfg_abs else None,
        "aes_input_file": os.path.relpath(aes_in, outdir),
        "aes_input_seed": aes_seed,
        "aes_input_sha256": sha256(aes_in),
        "requested": names + skipped,
        "skipped": skipped,
        "skip_reason": args.skip_reason or None,
        "strict_mode": args.strict,
        "phases": args.phase,
        "unspecified_defaults": [
            "PIM device/config: --config verilmediyse simulatorun DERLEME ICI "
            "varsayilani kullanilir (PIM_DEVICE_BANK_LEVEL, DDR). Bu manifest'te "
            "acikca sabitlenmemistir.",
            "Benchmark girdileri rastgele uretilir (aes disinda); tohum "
            "benchmark kaynaginda sabit degildir.",
        ],
        "no_verify_reasons": NO_VERIFY_REASON,
        "known_numeric_limitations": KNOWN_NUMERIC_LIMITATION,
    }


def summarize(rows, outdir, strict):
    real_bad = [r for r in rows if r["status"] in ("FAIL", "WRONG", "TIMEOUT", "MISSING")]
    ver = [r for r in rows if r["phase"] == "verify"]
    n_pass = sum(1 for r in ver if r["status"] == "PASS")
    n_weak = sum(1 for r in ver if r["status"] == "PASS?")
    n_unver = sum(1 for r in ver if r["status"] == "UNVERIFIED")
    n_skip = sum(1 for r in ver if r["status"] == "SKIPPED")
    print(f"\n{'=' * 96}\nOZET\n{'=' * 96}")
    print(f"  Sayisal dogrulama GECTI (acik mesaj)     : {n_pass}")
    print(f"  Zayif kanit (PASS?, sessiz dogrulama)    : {n_weak}")
    print(f"  DOGRULANMADI (dogrulama kodu yok)        : {n_unver}")
    if n_skip:
        print(f"  Belgelenmis dislama (SKIPPED)            : {n_skip}")
    print(f"  Gercek basarisizlik (FAIL/WRONG/TIMEOUT/MISSING): {len(real_bad)}")
    for r in real_bad:
        print(f"      - [{r['phase']}] {r['benchmark']}: {r['status']} -- {r['note']}")
    print(f"\n  NOT: cikis kodu 0 'butun benchmark'lar dogrulandi' DEMEK DEGILDIR.")
    print(f"  Cikti: {outdir}")
    if real_bad:
        return 1
    if strict and (n_weak or n_unver):
        print(f"  --strict: {n_weak} zayif + {n_unver} dogrulanmamis satir var -> exit 2")
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
