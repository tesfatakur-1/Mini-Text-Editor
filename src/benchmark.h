#ifndef BENCHMARK_H
#define BENCHMARK_H

// Runs the automated Phase 3 experimental benchmark suite across
// 1,000, 2,000, 4,000, 8,000, 16,000, and 32,000-line datasets,
// prints the report and complexity analysis, and saves unique numbered
// TXT/CSV reports in benchmark_results/ plus latest report files.
// sortTimeoutMs bounds quadratic O(n^2) sort runs so large datasets do
// not freeze the machine (larger sizes are skipped if the previous size
// median exceeded sortTimeoutMs; pass 0.0 to disable the guard).
void runBenchmark(double sortTimeoutMs = 5000.0);

#endif
