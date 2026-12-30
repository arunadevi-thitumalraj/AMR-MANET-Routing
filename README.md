# Age-Aware Minimax Routing (AMR)

Research code for *Age-Aware Minimax Routing in Mobile Ad Hoc Networks with Recoverable Paths and Bounded Discovery*.

The planner projects node positions from delayed samples and minimizes worst-case penalized regret over a finite path menu. It can purchase one link observation and reserve new arcs for a prefix-preserving repair. Wireless discovery uses only the predicted hop count. Relays exchange six-byte reports, with reverse search at 40 ms if required and installation at 80 ms.

## Verify the archived experiments

Use Linux x86-64, Bash, GNU tools and CPython 3.12. Run from the repository root. The analysis requires no external datasets, ns-3 installation or GPU.

```bash
sha256sum -c SHA256SUMS
python -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
bash check.sh
```

The manuscript directory contains the seven tables transcribed directly from the Word file. Table 1 specifies the design. The checks validate seed coverage, problem sizes, mobility speeds and run counts. The remaining settings can be inspected in the simulator and planner. Tables 2–7 are recalculated from per-run records into generated/ and compared as printed, including rounding, standard deviations, significance thresholds and unavailable entries. The checker exits with an error on disagreement. Do not run Python with optimization enabled because validation uses assertions.

## Reproduce from source

Use a fresh checkout for the simulation. The commands below assume the environment above, GCC 14 with C++20 and access to the Linux ns-3 wheel. Only the wheel's C++ headers and shared libraries are used. Preserve an untouched copy to compare individual records. Run checksums before regeneration because CPU timings change.

```bash
python -m pip install --no-deps ns3==3.44.post0
bash reproduce.sh
```

The script compiles the planners and three radio executables, generates traces, runs the experiments, audits paths, merges records and tests causal independence of the guide. It overwrites local data files. Each job group uses up to seven workers. Reduce xargs -P settings on smaller machines. Compiler, architecture and library changes may affect event ordering. To compare with a pristine extraction, run `python compare.py /path/to/pristine/AMR` from the regenerated directory. This excludes only CPU timing columns and allows numerical tolerance of 1e-10.

## Reading the results

| Comparison | Observed result |
|---|---|
| Planner against age-only routing | Mean penalized regret 5.694 versus 8.512 |
| AMR against guided path-vector discovery, 500 s UDP | 98.788% PDR for both across 30 matched runs |
| Discovery payload and broadcasts | 70.09% and 55.05% reductions |
| Time to first path | 4.524 ms longer on average, paired 95% CI 4.050 to 4.997 ms |

Graph loss includes planning charges. Installed-route excess measures realized path cost above the current shortest path. They are different endpoints. Discovery savings exclude position dissemination, centralized installation, link-layer overhead and physical preambles. The packet study uses one low-rate flow and 50 nodes. Identical delivery counts on these seeds do not establish general equivalence. The comparison arms were developed on the same seeds.

See [Experiment guide](EXPERIMENTS.md) for method identifiers, data layout and statistical procedures. [Verification record](VERIFICATION.md) describes the release checks.
