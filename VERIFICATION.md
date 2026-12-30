# Release verification

A fresh CPU build and simulation run completed using CPython 3.12.16, GCC 14.2.0, ns-3 3.44.post0 and the pinned Python dependencies on Linux. The comparison below uses the archived observations after method renaming. Row order and machine-dependent CPU timing fields were excluded. Numeric comparisons used relative and absolute tolerance 1e-10. The results were then independently aggregated from the regenerated CSVs and compared with the Word manuscript at printed precision.

The 1200 exact rows comprise two search settings on each of 600 instances. There are 189000 graph decisions, 1140 short and 660 long simulations, and 26400 route audit records. The conceptual algorithm name is AMR. The planner and radio identifiers differ to keep the graph ablation distinct from discovery.

~~~text
PASS graph.csv 135000
PASS forecast.csv 54000
PASS exact.csv 1200
PASS menus.csv 600
PASS checks.csv 30
PASS short.csv 780
PASS runs.csv 300
PASS vs.csv 180
PASS vl.csv 180
PASS finalS.csv 60
PASS finalL.csv 60
PASS ls3.csv 60
PASS ll3.csv 60
PASS ws3.csv 60
PASS wl3.csv 60
PASS route_audit.csv 26400
PASS guide unchanged through each of four perturbed forecast epochs
PASS both windows, path audit, control payload and all exploratory arms
Table 1 design and mobility grid checked
Table 2 compared 5 rows
Table 3 compared 7 rows
Table 4 compared 3 rows
Table 5 compared 11 rows
Table 6 compared 5 rows
Table 7 compared 8 rows
PASS all six result tables and principal paired claims
~~~
