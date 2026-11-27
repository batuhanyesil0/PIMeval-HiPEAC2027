# PIMeval: HiPEAC Student Challenge 2027

This branch contains the code, measurement data and scripts behind my report for the
HiPEAC Student Challenge 2027 (Option B, reproducing a published result). The report
reproduces PIMeval/PIMbench (Siddique et al., *Characterizing Digital DRAM PIM through
Modeling and Benchmarking*, ACM TACO) on a new platform and makes the simulator faster
without changing what it models.

- Base: upstream [UVA-LavaLab/PIMeval-PIMbench](https://github.com/UVA-LavaLab/PIMeval-PIMbench)
  at commit `19ae831`, unchanged. The original MIT license applies (see `LICENSE`).
- The code in this branch is the version measured in the report (`N`, commit `6b4922e`
  in my working repository).
- Upstream has since added two commits, including a fix to the DRAM activation and
  precharge energy calculation (#324). This branch is based on `19ae831` and does not
  include them, so its energy numbers match the original as it was at `19ae831`.

## What changed

1. **Move instead of copy.** The resource manager stored a deep copy of every newly
   allocated object, including its whole data buffer. Large objects are now moved
   (`libpimeval/src/pimResMgr.*`).
2. **Vectorizable fast paths.** The core per-element loops selected the operation and data
   type again for every element, so the compiler could not vectorize them (no ARM NEON
   instructions in the loop). Templated fast paths with inlined accessors and the command
   selection hoisted out of the loop now cover the common element-wise, single-operand and
   reduction paths (`libpimeval/src/pimCmd.cpp`, `pimUtils.*`). 32-bit integer reductions
   are not covered, because the simulator accumulates them in a 64-bit type.
3. **Thread pool and per-command dispatch.** With the default 12 threads, most CPU time went
   to the thread pool rather than to computation (on HDC, one thread was 3.4× faster than
   the default). The new pool uses per-worker mailboxes and wakes only the workers that are
   needed. Each command starts on the calling thread; from the measured time of its first
   region it either finishes serially or wakes enough workers.

Run-time options (environment variables):

| Variable | Default | Meaning |
| --- | --- | --- |
| `PIMEVAL_PAR_MIN_US` | 60 | Commands whose estimated remaining work is below this run serially |
| `PIMEVAL_PAR_GRAIN_US` | 20 | Estimated work per woken worker |
| `PIMEVAL_DISPATCH` | `probe` | `gshare` or `hybrid` select the experimental dispatch predictors |
| `PIMEVAL_DISPATCH_STATS` | off | `1` prints dispatch decision counters |

## Results (from the report)

Apple M4 Pro (12 cores), macOS 26.6.2, Apple clang 17.0.0 `-O3`. 14 PIMbench workloads,
12 threads, median of 5 runs. Geometric means exclude Brightness, which runs for only a few
milliseconds.

| PIM architecture | Speedup over original (geomean) |
| --- | --- |
| Bank-level | 8.5× |
| Fulcrum | 8.4× |
| Bit-serial | 4.3× |

Up to 70× on HDC. The modeled PIM runtime and energy are identical to the original in every
run (`stats_hash` column in the CSVs), and all 8,381 edge-case tests pass.

Negative results are kept: parallel first-touch allocation gave no measurable gain, and a
gshare-based dispatch predictor made fewer wrong decisions than the timing probe but was 21%
slower on geometric mean.

## Reproducibility issues found in the released artifact

1. The runtime breakdown printed by the simulator is weighted by command count, not by time.
2. The repository does not contain the paper's 10-rank configuration
   (`paper-config-comparison-20261119/cfg/` has the configurations used here).
3. Some benchmarks exit with success even when they fail, and the verification block of
   k-means is empty.

## Tests added

- `tests/test-fastpath-edge`: 8,381 edge cases for the fast paths (integer and FP types,
  odd sizes, ranges)
- `tests/test-prefix-sum`, `tests/test-thread-pool`
- `util/verify_benchmarks.py`, `util/test_verify_harness.py`: benchmark verification harness

## Data in this folder

| Folder | Content |
| --- | --- |
| `measurement-3arch-20261119/` | Main measurement: 3 versions × 3 architectures × 14 workloads. Raw runs `olcum/ham_olcum.csv`, summaries `olcum/ozet_*.csv`, per-run logs, correctness tests |
| `paper-config-comparison-20261119/` | Modeled PIM time with the paper's configuration and input sizes |
| `dispatch-gshare-20261113/`, `dispatch-hybrid-20261113/` | Dispatch predictor experiments (Fig. 5) |
| `figures/` | `figurler.m` (MATLAB) and the report figures |

Versions in the CSVs: `U` = original (`19ae831`), `H` = fast paths with the original thread
pool (`48b0387`), `N` = fast paths with the new thread pool (`6b4922e`, this branch).

The folder READMEs, column names and script comments are in Turkish. The scripts assume my
local layout (`~/pim-baseline` for `U`, `build/H` and `build/N` next to the script); change
these paths before running them.

Parts of the implementation and the verification harness were written with AI coding
assistants; I reviewed and validated every change.
