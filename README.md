# N-Queens Algorithm Benchmark

This project compares three single-threaded N-Queens solvers implemented in
C++20:

- **StandardBacktracking**: row-by-row depth-first search with linear conflict
  checks against earlier rows.
- **BitmaskBacktracking**: depth-first search with column and diagonal bitmasks.
  Inputs greater than 64 are reported as `UNSUPPORTED`.
- **MinConflicts**: randomized local search with restart after more than `4 * N`
  move attempts. It solves one board and does not enumerate all solutions.

The benchmark has two separate tracks:

| Track | Goal | Algorithms | Board sizes |
|---|---|---|---|
| A | Enumerate all solutions | StandardBacktracking, BitmaskBacktracking | 8, 10, 12, 14, 15, 16 |
| B | Find one solution | StandardBacktracking, BitmaskBacktracking, MinConflicts | 8, 12, 16, 20, 24, 28, 32, 50, 100, 500, 1000 |

## Project layout

```text
Makefile
README.md
src/
  main.cpp
  nqueen.cpp
  nqueen.hpp
scripts/
  plot_results.py
results/
  track_a_all.csv
  track_b_single.csv
  track_a_time.png
  track_b_time.png
  track_b_transitions.png
```

`results/` is created automatically by the benchmark. Generated CSV files and
plots are kept there.

## Build and run

Requirements: a C++20-capable `g++`, GNU Make, Python 3, pandas, and matplotlib.
If the Python packages are not installed yet:

```sh
python3 -m pip install pandas matplotlib
```

```sh
make verify
make benchmark
python3 scripts/plot_results.py
```

`make verify` compiles with `-std=c++20 -O3 -Wall -Wextra` and checks the known
solution counts for N=8 and N=12, validates single-solution outputs including
MinConflicts at N=1000, and checks the bitmask size limit.

`make benchmark` builds the executable, creates `results/`, and runs both
tracks (`--all`). Individual tracks can be run with:

```sh
./build/nqueen --track-a
./build/nqueen --track-b
```

Each algorithm/N combination has up to 50 repetitions and a 10,000 ms
per-execution limit. Backtracking checks the deadline every 65,536 visited
nodes; MinConflicts checks each search iteration. A timeout ends repetitions
for that combination, records `TIMEOUT`, and advances to the next N for that
algorithm. Unsupported bitmask inputs are recorded as `UNSUPPORTED`.

The completed execution times are sorted and the minimum and maximum are
excluded from `trimmed_mean_ms` when at least three successful measurements
exist. `std_ms` is the sample standard deviation over successful executions;
`avg_transitions` is the mean state-transition count over those executions.
Timeout executions are excluded from these statistics. `attempts` and
`completed_runs` make partial measurements explicit. The command prints
per-run progress and a final summary including a checksum so benchmark work
cannot be optimized away.

CSV columns:

- `track`, `algorithm`, `n`, `status`: measurement identity and outcome.
- `attempts`, `completed_runs`: attempted and successful repetitions.
- `trimmed_mean_ms`, `std_ms`, `avg_transitions`: timing and search statistics.
- `aux_bytes`: theoretical logical search-state estimate in bytes. It excludes
  runtime and allocator metadata.
- `peak_rss_kb`: process peak resident set size from `getrusage(RUSAGE_SELF)`.
  This is a process high-water mark, not a per-run allocation measurement.
- `timeout_ms`: elapsed duration of the timed-out execution, when applicable.
- `solutions`, `checksum`: solution count from the final attempt and an
  accumulated result checksum.

The plotting script reads the two CSV files and writes three 300 DPI images:
`track_a_time.png`, `track_b_time.png`, and `track_b_transitions.png`.
Timeouts are marked in the runtime plots.

## Environment record for a report

Record the actual machine and toolchain used for each final run:

| Item | Value |
|---|---|
| Date and time | |
| Operating system and version | |
| CPU model / core count | |
| Physical memory | |
| Compiler (`g++ --version`) | |
| Compiler flags | `-std=c++20 -O3 -Wall -Wextra` |
| Python version | |
| pandas version | |
| matplotlib version | |
| Benchmark command | `make benchmark` |
| Notes (power mode, background load, etc.) | |

To collect versions, use `g++ --version`, `python3 --version`, and
`python3 -c "import pandas, matplotlib; print(pandas.__version__, matplotlib.__version__)"`.
