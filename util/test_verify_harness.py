#!/usr/bin/env python3
"""
test_verify_harness.py -- util/verify_benchmarks.py icin sinir testleri.

HiPEAC denetiminin E bolumunde istenen dokuz durumu kapsar. Ana kaynaklari veya
mevcut ikilileri KIRLETMEZ: her test kendi gecici dizinini ve sahte kucuk
programlarini olusturur.

Kosma:
    python3 util/test_verify_harness.py            # tumu
    python3 util/test_verify_harness.py -v
    python3 util/test_verify_harness.py TestClassify
"""
import os, shutil, stat, sys, tempfile, unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify_benchmarks as vb

STATS = ("PIM Command Stats:\n"
         "   PIM-CMD : CNT Runtime(ms) Energy(mJ) GOPS/W %R %W %L\n"
         "   add.int32.h :          7       0.000170       0.006938  0.59 60.74 33.33 5.93\n"
         "   TOTAL --------- :      7       0.000170       0.006938  0.59 60.74 33.33 5.93\n")
STATS_EMPTY = "PIM Command Stats:\n   PIM-CMD : CNT Runtime(ms)\n"
STATS_ZERO = ("PIM Command Stats:\n   PIM-CMD : CNT Runtime(ms)\n"
              "   add.int32.h :          0       0.000000\n"
              "   TOTAL --------- :      0       0.000000\n")


def make_prog(path, body):
    """Sahte kucuk program yazar ve calistirilabilir yapar."""
    with open(path, "w") as fh:
        fh.write("#!/bin/sh\n" + body)
    os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)
    return path


class TestDecode(unittest.TestCase):
    """_dec: bytes / str / None AYRI AYRI ve TypeError'siz."""

    def test_all_forms(self):
        self.assertEqual(vb._dec(None), "")
        self.assertEqual(vb._dec(b"abc"), "abc")
        self.assertEqual(vb._dec(bytearray(b"xy")), "xy")
        self.assertEqual(vb._dec("zt"), "zt")

    def test_invalid_utf8_does_not_raise(self):
        self.assertIn("�", vb._dec(b"\xff\xfe"))

    def test_mixed_streams_concatenate(self):
        # eski hata: bytes + str -> TypeError
        out, err = vb._dec(b"stdout-part"), vb._dec(None)
        self.assertEqual(out + err, "stdout-part")


class TestParseStats(unittest.TestCase):
    def test_missing_header(self):
        self.assertIsNone(vb.parse_stats("hicbir sey"))

    def test_empty_table(self):
        self.assertEqual(vb.parse_stats(STATS_EMPTY), [])

    def test_rows_and_total_excluded(self):
        self.assertEqual(vb.parse_stats(STATS), [("add.int32.h", 7)])

    def test_zero_count_row_kept_as_zero(self):
        self.assertEqual(vb.parse_stats(STATS_ZERO), [("add.int32.h", 0)])


class TestClassify(unittest.TestCase):
    """Denetimin istedigi oncelik ve durum ayrimlari."""

    def c(self, name, rc, text, timed_out=False, verify_on=True, phase="verify"):
        return vb.classify(name, rc, text, timed_out, verify_on, phase)

    def test_abort_plus_stats_plus_exit0_is_not_success(self):
        status, note = self.c("vec-add", 0, "Abort: pimAlloc failed\n" + STATS)
        self.assertEqual(status, "FAIL")
        self.assertIn("kosma hatasi", note)

    def test_stats_header_but_no_expected_command(self):
        text = ("PIM Command Stats:\n   PIM-CMD : CNT\n"
                "   redsum.bool.h :          3       0.1\n"
                "   TOTAL --------- :      3       0.1\n")
        status, note = self.c("vec-add", 0, text)
        self.assertEqual(status, "FAIL")
        self.assertIn("beklenen komut uretilmedi", note)

    def test_empty_stats_table_is_fail(self):
        self.assertEqual(self.c("vec-add", 0, STATS_EMPTY)[0], "FAIL")

    def test_zero_total_count_is_fail(self):
        self.assertEqual(self.c("vec-add", 0, STATS_ZERO)[0], "FAIL")

    def test_error_beats_success_message(self):
        # dogru gemv komutlari + HEM basari HEM hata mesaji -> hata kazanmali
        text = (STATS.replace("add.int32.h", "scaled_add.int32.h")
                + "\nCorrect Answer!!\n Wrong answer: 5 (expected 4)\n")
        self.assertEqual(self.c("gemv", 0, text)[0], "WRONG")

    def test_wrong_beats_missing_expected_command(self):
        # beklenen komut yok AMA dogrulama acikca hata bildirdi -> WRONG
        text = ("PIM Command Stats:\n   PIM-CMD : CNT\n"
                "   redsum.bool.h :          2       0.1\n"
                "   TOTAL --------- :      2       0.1\n"
                " Wrong answer: 5 (expected 4)\n")
        self.assertEqual(self.c("gemv", 0, text)[0], "WRONG")

    def test_hard_failure_beats_wrong(self):
        # Abort, dogrulama hatasindan da onceliklidir (kosma hatasi)
        text = "Abort: pimAlloc failed\n Wrong answer: 1 (expected 0)\n"
        self.assertEqual(self.c("gemv", 0, text)[0], "FAIL")

    def test_explicit_success(self):
        text = STATS.replace("add.int32.h", "scaled_add.int32.h") + "\n\nCorrect Answer!!\n\n"
        self.assertEqual(self.c("gemv", 0, text)[0], "PASS")

    def test_explicit_without_success_message_is_fail(self):
        text = STATS.replace("add.int32.h", "scaled_add.int32.h")
        self.assertEqual(self.c("gemv", 0, text)[0], "FAIL")

    def test_silent_verification_is_weak_not_pass(self):
        status, note = self.c("vec-add", 0, STATS)
        self.assertEqual(status, "PASS?")
        self.assertIn("ZAYIF", note)

    def test_no_verification_is_unverified_not_pass(self):
        text = STATS.replace("add.int32.h", "scaled_add.int32.h")
        for name in ("kmeans", "filter-by-key", "random-forest",
                     "vgg13", "vgg16", "vgg19"):
            text_n = STATS.replace("add.int32.h", "scaled_add.int32.h") \
                if name.startswith("vgg") else \
                STATS.replace("add.int32.h",
                              {"kmeans": "add.int32.h",
                               "filter-by-key": "lt_scalar.uint64.h",
                               "random-forest": "eq.int32.h"}[name]) \
                if name in ("kmeans", "filter-by-key", "random-forest") else text
            status, _ = self.c(name, 0, text_n)
            self.assertEqual(status, "UNVERIFIED", f"{name} -> {status}")

    def test_no_v_flag_program_is_unverified_in_verify_phase(self):
        # random-forest'ta -v bayragi yok; bu "OK" degil "UNVERIFIED" olmali
        text = STATS.replace("add.int32.h", "eq.int32.h")
        status, note = vb.classify("random-forest", 0, text, False,
                                   verify_on=False, phase="verify")
        self.assertEqual(status, "UNVERIFIED")
        self.assertIn("-v bayragi yok", note)

    def test_no_v_flag_program_is_ok_in_smoke_phase(self):
        text = STATS.replace("add.int32.h", "eq.int32.h")
        status, _ = vb.classify("random-forest", 0, text, False,
                                verify_on=False, phase="smoke")
        self.assertEqual(status, "OK")

    def test_smoke_ok_is_not_a_correctness_claim(self):
        status, note = self.c("vec-add", 0, STATS, verify_on=False, phase="smoke")
        self.assertEqual(status, "OK")
        self.assertIn("sayisal dogrulama YAPILMADI", note)

    def test_timeout_wins(self):
        self.assertEqual(self.c("vec-add", None, "", timed_out=True)[0], "TIMEOUT")

    def test_nonzero_exit_is_fail(self):
        self.assertEqual(self.c("vec-add", 3, STATS)[0], "FAIL")


class TestRunTimeouts(unittest.TestCase):
    """Timeout: uc cikti bicimi de TypeError'siz TIMEOUT + kismi log vermeli."""

    def setUp(self):
        self.d = tempfile.mkdtemp(prefix="vbtest-")

    def tearDown(self):
        shutil.rmtree(self.d, ignore_errors=True)

    def _timeout_case(self, body):
        p = make_prog(os.path.join(self.d, "hang.sh"), body)
        rc, out, err, secs, timed_out = vb.run([p], self.d, timeout=1)
        self.assertTrue(timed_out, "timeout bayragi set edilmeli")
        self.assertIsInstance(out, str)
        self.assertIsInstance(err, str)
        return out, err

    def test_timeout_no_output(self):
        out, err = self._timeout_case("sleep 30\n")
        self.assertEqual(out + err, "")

    def test_timeout_stdout_only(self):
        out, err = self._timeout_case("echo STDOUT-KISMI\nsleep 30\n")
        self.assertIn("STDOUT-KISMI", out)

    def test_timeout_stderr_only(self):
        out, err = self._timeout_case("echo STDERR-KISMI 1>&2\nsleep 30\n")
        self.assertIn("STDERR-KISMI", err)

    def test_timeout_both_streams(self):
        out, err = self._timeout_case(
            "echo O-KISMI\necho E-KISMI 1>&2\nsleep 30\n")
        self.assertIn("O-KISMI", out)
        self.assertIn("E-KISMI", err)

    def test_child_process_killed_after_timeout(self):
        marker = os.path.join(self.d, "child-still-alive")
        p = make_prog(os.path.join(self.d, "spawn.sh"),
                      f"( sleep 4; touch {marker} ) &\nsleep 30\n")
        vb.run([p], self.d, timeout=1)
        time_waited = 0.0
        while time_waited < 6.0:
            if os.path.exists(marker):
                break
            os.system("sleep 0.5")
            time_waited += 0.5
        self.assertFalse(os.path.exists(marker),
                         "alt surec timeout sonrasi geride kalmamali")


class TestPathsWithSpaces(unittest.TestCase):
    """shell=False: bosluk iceren yollar dogru aktarilmali."""

    def setUp(self):
        self.d = tempfile.mkdtemp(prefix="vb test ")

    def tearDown(self):
        shutil.rmtree(self.d, ignore_errors=True)

    def test_argv_with_spaces_arrives_intact(self):
        p = make_prog(os.path.join(self.d, "echo args.sh"),
                      'for a in "$@"; do echo "ARG=[$a]"; done\n')
        cfg = os.path.join(self.d, "my config.cfg")
        open(cfg, "w").write("simulation_target = PIM_DEVICE_BANK_LEVEL\n")
        rc, out, err, _, to = vb.run([p, "-i", cfg, "-l", "4096"], self.d, timeout=30)
        self.assertEqual(rc, 0)
        self.assertFalse(to)
        self.assertIn(f"ARG=[{cfg}]", out)
        self.assertIn("ARG=[-l]", out)
        self.assertIn("ARG=[4096]", out)

    def test_config_target_parsed_from_spaced_path(self):
        cfg = os.path.join(self.d, "spaced cfg.cfg")
        open(cfg, "w").write("num_ranks = 4\nsimulation_target = PIM_DEVICE_FULCRUM\n")
        self.assertEqual(vb.config_expected_target(cfg), "PIM_DEVICE_FULCRUM")


class TestEndToEnd(unittest.TestCase):
    """main() davranisi: eksik ikili, bilinmeyen ad, cikti klasoru, cikis kodlari."""

    def setUp(self):
        self.root = tempfile.mkdtemp(prefix="vbe2e-")
        self.bench = os.path.join(self.root, "PIMbench")
        self.out = os.path.join(self.root, "out")
        os.makedirs(self.bench)

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def _mkbench(self, name, binary, body):
        d = os.path.join(self.bench, name, "PIM")
        os.makedirs(d, exist_ok=True)
        make_prog(os.path.join(d, binary), body)

    def _main(self, argv):
        with mock.patch.object(vb, "BENCHDIR", self.bench), \
             mock.patch.object(sys, "argv", ["verify_benchmarks.py"] + argv):
            return vb.main()

    def test_missing_binary_is_explicit_failure_not_empty_success(self):
        # hicbir ikili olusturulmadi
        rc = self._main(["--only", "vec-add", "--phase", "smoke", "--outdir", self.out])
        self.assertEqual(rc, 1, "eksik ikili paketi basarisiz yapmali")
        import json
        rows = json.load(open(os.path.join(self.out, "results.json")))
        self.assertTrue(rows, "sonuc listesi BOS olmamali")
        self.assertTrue(any(r["status"] == "MISSING" for r in rows))

    def test_unknown_benchmark_name_rejected(self):
        rc = self._main(["--only", "diye-bir-sey-yok", "--outdir", self.out])
        self.assertEqual(rc, 3)

    def test_existing_nonempty_outdir_refused(self):
        os.makedirs(self.out); open(os.path.join(self.out, "x"), "w").write("1")
        rc = self._main(["--only", "vec-add", "--phase", "smoke", "--outdir", self.out])
        self.assertEqual(rc, 3)

    def test_skip_requires_reason(self):
        rc = self._main(["--skip", "vgg19", "--outdir", self.out])
        self.assertEqual(rc, 3)

    def test_negctl_crash_is_not_a_pass(self):
        # exit 139 (crash benzeri), secenek hatasi mesaji yok
        self._mkbench("vec-add", "vec-add.out",
                      f'echo "{STATS}"\nexit 139\n')
        rc = self._main(["--only", "vec-add", "--phase", "smoke", "--outdir", self.out])
        import json
        rows = json.load(open(os.path.join(self.out, "results.json")))
        neg = [r for r in rows if r["phase"] == "negctl"][0]
        self.assertEqual(neg["status"], "FAIL")
        self.assertEqual(rc, 1)

    def test_negctl_expected_cli_error_passes(self):
        body = ('case "$1" in\n'
                '  -ZZZ) echo "Unrecognized option!" 1>&2; exit 1 ;;\n'
                f'esac\ncat <<"EOS"\n{STATS}EOS\nexit 0\n')
        self._mkbench("vec-add", "vec-add.out", body)
        rc = self._main(["--only", "vec-add", "--phase", "smoke", "--outdir", self.out])
        import json
        rows = json.load(open(os.path.join(self.out, "results.json")))
        neg = [r for r in rows if r["phase"] == "negctl"][0]
        self.assertEqual(neg["status"], "PASS")
        smoke = [r for r in rows if r["phase"] == "smoke"][0]
        self.assertEqual(smoke["status"], "OK")
        self.assertEqual(rc, 0)

    def test_strict_mode_flags_unverified(self):
        body = ('case "$1" in\n'
                '  -ZZZ) echo "Unrecognized option!" 1>&2; exit 1 ;;\n'
                'esac\ncat <<"EOS"\n'
                "PIM Command Stats:\n   PIM-CMD : CNT\n"
                "   scaled_add.int32.h :          4       0.1\n"
                "   TOTAL --------- :      4       0.1\n"
                'EOS\nexit 0\n')
        self._mkbench("vgg13", "vgg13.out", body)
        rc = self._main(["--only", "vgg13", "--phase", "verify", "--outdir", self.out])
        self.assertEqual(rc, 0, "strict yokken UNVERIFIED cikisi bozmaz")
        out2 = self.out + "-strict"
        rc2 = self._main(["--only", "vgg13", "--phase", "verify",
                          "--outdir", out2, "--strict"])
        self.assertEqual(rc2, 2, "strict kipinde UNVERIFIED tam basari sayilmaz")

    def test_config_not_loaded_is_failure(self):
        # program config yolunu hic basmiyor -> config aktarilmadi sayilmali
        body = ('case "$1" in\n'
                '  -ZZZ) echo "Unrecognized option!" 1>&2; exit 1 ;;\n'
                f'esac\ncat <<"EOS"\n{STATS}EOS\nexit 0\n')
        self._mkbench("vec-add", "vec-add.out", body)
        cfgdir = os.path.join(self.root, "configs")
        os.makedirs(cfgdir)
        cfg = os.path.join(cfgdir, "t.cfg")
        open(cfg, "w").write("simulation_target = PIM_DEVICE_BANK_LEVEL\n")
        with mock.patch.object(vb, "REPO", self.root):
            rc = self._main(["--only", "vec-add", "--phase", "smoke",
                             "--outdir", self.out, "--config", "configs/t.cfg"])
        self.assertEqual(rc, 1)
        import json
        rows = json.load(open(os.path.join(self.out, "results.json")))
        smoke = [r for r in rows if r["phase"] == "smoke"][0]
        self.assertEqual(smoke["status"], "FAIL")
        self.assertIn("config aktarilmadi", smoke["note"])

    def test_missing_config_file_rejected(self):
        with mock.patch.object(vb, "REPO", self.root):
            rc = self._main(["--only", "vec-add", "--outdir", self.out,
                             "--config", "configs/yok.cfg"])
        self.assertEqual(rc, 3)


if __name__ == "__main__":
    unittest.main(verbosity=2)
