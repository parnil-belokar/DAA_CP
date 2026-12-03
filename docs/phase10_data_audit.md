# Phase 10: Data and Repository Audit

## Stage 1 - Repository Audit

### Project Structure
- **Core Engine (`src/`, `include/`)**: Contains implementations of `BruteForce`, `UniformGrid`, `QuadTree`, `SweepAndPrune`, and `AdaptiveCollisionDetector`. The architecture isolates the collision logic via the `ICollisionDetector` interface and injects it into the `Scene`.
- **Tests (`tests/`)**: Contains `test_adaptive.cpp`, verifying `Adaptive` boundaries and its correct parity against `BruteForce`.
- **Benchmarks (`src/main.cpp`, `src/Benchmark.cpp`)**: A configurable workload loop generating structured scenarios scaling up to extreme object counts.
- **Data & Analysis (`benchmark_results.csv`, `analysis/`)**: Python scripts, primarily `analyze_scaling.py`, parsing the raw measurements and outputting plots in `analysis/results/`.

### Adaptive Strategy Rules
The current implementation evaluates thresholds derived experimentally in Phase 8D:
- **$N < 2,000$**: `SweepAndPrune`
- **$2,000 \le N < 50,000$**: `UniformGrid` (CellSize = 10)
- **$N \ge 50,000$**: `QuadTree` (MaxObj = 32, MaxDepth = 8)

### Audit Checklist and Findings
- [x] Collision Algorithms: Functional, modular, correctly interfaced.
- [x] Benchmarking infrastructure: Outputs correctly formatted CSV values.
- [x] CSV Data Integrity: Timeouts and allocation failures explicitly noted.
- [ ] Adaptive Selection Overhead Tracking: The logic is naturally wrapped inside `buildOrUpdate`, so total time is accurate, but we lack an explicit sub-timer isolating *just* the evaluation microseconds.
- [ ] Oracle Leakage in Analysis: `analyze_scaling.py` currently allows the `Adaptive` strategy to be selected as the overall "Best Strategy", which breaks the requirement for Stage 5 ("Exclude Adaptive from the definition of the best fixed strategy").

---

## Stage 2 - Experimental Data Audit

### Data Integrity
I analyzed `benchmark_results.csv`. The schema contains 24 columns clearly defining parameters, metrics, and correctness guarantees. 
- **Time Types**: Consistent millisecond representation.
- **Failure Representation**: Explicitly marked as `TIMEOUT` or `INFEASIBLE`. The Python script correctly drops these rows via boolean filtering `df[df['correctness_status'] == 'Valid']`.
- **Missing Data**: The `memory_usage_mb` column reads exactly `0` across all runs. The memory instrumentation was never properly hooked into the OS-level heap metrics. Memory evaluation is practically unavailable.

### Benchmark Comparability
- The dataset is perfectly normalized by passing the exact same `WorkloadConfig` parameters and fixed Random Seed (`1337`). 
- Every algorithm handles the same exact object coordinates.
- Timing correctly delineates Broad Phase vs Narrow Phase execution.

### Plot Consistency and Errors
1. **`plot_D_memory_vs_n.png`**: Plots a flat $0.0$ line. Since memory metrics are unsupported, this plot is misleading and must be removed or documented as unavailable.
2. **Oracle Selection**: In `analyze_scaling.py`, the `fastest` calculation checks all algorithms. We must filter `df[df['algorithm'] != 'Adaptive']` before finding the Best Fixed Strategy to calculate valid Regret and Speedup metrics.
3. **Adaptive Evaluation Metrics**: We lack specific Regret and Speedup definitions in the current plots as requested by Phase 10 Stage 5. I will need to introduce calculating $S = T_{best} / T_{adaptive}$ and $R = (T_{adaptive} - T_{best}) / T_{best}$.
4. **Candidate Pairs Baseline**: `BruteForce` is mathematically $N(N-1)/2$. At high counts ($N \ge 25000$), Brute Force is `INFEASIBLE`, but the script successfully defaults to the equation.

## Conclusion and Next Steps
The core pipeline is sound and the data is highly valid. However, the analysis pipeline (`analyze_scaling.py`) needs structural modifications to fairly evaluate Adaptive against the Fixed Strategies, and memory measurements must be completely ignored.

I am now ready to proceed to **Stage 3 (Collision Correctness Validation)**.
