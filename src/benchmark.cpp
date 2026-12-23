#include "benchmark.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

#include "Autocomplete.h"
#include "FindReplace.h"
#include "LineList.h"
#include "Trie.h"
#include "datasetGenerator.h"
#include "history.h"

using namespace std;
namespace fs = std::filesystem;

namespace {

// Volatile sink prevents dead-code elimination under -O2 / -O3.
volatile size_t gBenchmarkSink = 0;

constexpr int kTrials = 3;
const string kDatasetDir = "benchmark_datasets";
const string kResultsDir = "benchmark_results";

struct BenchmarkRow {
    string operation;
    string datasetType;
    int datasetSize;
    string expectedComplexity;
    bool skipped;
    string skipReason;
    double trials[kTrials];
    double minMs;
    double maxMs;
    double avgMs;
    double medianMs;
};

struct LoadedDatasets {
    vector<string> randomLines;
    vector<string> sortedLines;
    vector<string> reverseLines;
    vector<string> repeatedLines;
    vector<string> searchLines;
};

string currentTimestamp() {
    auto now = chrono::system_clock::now();
    time_t tt = chrono::system_clock::to_time_t(now);
    tm localTm = *localtime(&tt);
    ostringstream oss;
    oss << put_time(&localTm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

int findNextRunNumber(const string& resultsDir) {
    error_code ec;
    fs::create_directories(resultsDir, ec);

    int maxRun = 0;
    const string prefix = "benchmark_run_";
    for (const auto& entry : fs::directory_iterator(resultsDir, ec)) {
        if (!entry.is_regular_file()) continue;
        string name = entry.path().filename().string();
        if (name.rfind(prefix, 0) != 0) continue;

        size_t dotPos = name.find('.', prefix.length());
        if (dotPos == string::npos) continue;
        string numPart = name.substr(prefix.length(), dotPos - prefix.length());
        if (numPart.empty()) continue;

        bool allDigits = true;
        for (char c : numPart) {
            if (c < '0' || c > '9') {
                allDigits = false;
                break;
            }
        }
        if (allDigits) {
            int val = stoi(numPart);
            if (val > maxRun) maxRun = val;
        }
    }
    return maxRun + 1;
}

// Loads a vector of lines into the global LineList outside timed regions.
void loadIntoEditor(const vector<string>& source) {
    lines.clear();
    clearHistory();
    for (size_t i = 0; i < source.size(); i++) {
        lines.addAtEnd(source[i]);
    }
}

template <typename Fn>
double measureMs(Fn&& fn) {
    auto start = chrono::steady_clock::now();
    fn();
    auto end = chrono::steady_clock::now();
    return chrono::duration<double, milli>(end - start).count();
}

void computeStats(BenchmarkRow& row) {
    double sorted[kTrials];
    double sum = 0.0;
    for (int t = 0; t < kTrials; t++) {
        sorted[t] = row.trials[t];
        sum += row.trials[t];
    }
    sort(sorted, sorted + kTrials);
    row.minMs = sorted[0];
    row.maxMs = sorted[kTrials - 1];
    row.avgMs = sum / static_cast<double>(kTrials);
    row.medianMs = sorted[kTrials / 2];
}

template <typename SetupFn, typename OpFn>
BenchmarkRow runWithSetup(const string& operation,
                          const string& datasetType,
                          int datasetSize,
                          const string& expectedComplexity,
                          SetupFn&& setup,
                          OpFn&& op) {
    BenchmarkRow row{};
    row.operation = operation;
    row.datasetType = datasetType;
    row.datasetSize = datasetSize;
    row.expectedComplexity = expectedComplexity;
    row.skipped = false;

    for (int t = 0; t < kTrials; t++) {
        setup();
        row.trials[t] = measureMs(op);
    }
    computeStats(row);
    return row;
}

template <typename OpFn>
BenchmarkRow runReadOnly(const string& operation,
                         const string& datasetType,
                         int datasetSize,
                         const string& expectedComplexity,
                         OpFn&& op) {
    BenchmarkRow row{};
    row.operation = operation;
    row.datasetType = datasetType;
    row.datasetSize = datasetSize;
    row.expectedComplexity = expectedComplexity;
    row.skipped = false;

    for (int t = 0; t < kTrials; t++) {
        row.trials[t] = measureMs(op);
    }
    computeStats(row);
    return row;
}

BenchmarkRow makeSkippedRow(const string& operation,
                            const string& datasetType,
                            int datasetSize,
                            const string& expectedComplexity,
                            const string& reason) {
    BenchmarkRow row{};
    row.operation = operation;
    row.datasetType = datasetType;
    row.datasetSize = datasetSize;
    row.expectedComplexity = expectedComplexity;
    row.skipped = true;
    row.skipReason = reason;
    return row;
}

string formatMs(double ms) {
    ostringstream oss;
    oss << fixed << setprecision(4) << ms << " ms";
    return oss.str();
}

string buildSummaryReport(int runNumber,
                          const string& timestamp,
                          double sortTimeoutMs,
                          const vector<BenchmarkRow>& rows) {
    ostringstream out;

    out << "=================================================================================================================\n";
    out << "                   MINI TEXT EDITOR - PHASE 3 EXPERIMENTAL PERFORMANCE REPORT (Run #" << runNumber << ")\n";
    out << "=================================================================================================================\n";
    out << "Timestamp       : " << timestamp << "\n";
    out << "Clock           : std::chrono::steady_clock | Trials per test: " << kTrials << " (Primary metric: Median)\n";
    out << "Datasets Folder : " << kDatasetDir << "/ (1,000 / 2,000 / 4,000 / 8,000 / 16,000 / 32,000 lines)\n";
    out << "Sort Guard      : " << (sortTimeoutMs > 0.0 ? to_string(static_cast<int>(sortTimeoutMs)) + " ms per O(n^2) median threshold" : "Disabled") << "\n\n";

    out << left << setw(30) << "Operation"
        << right << setw(13) << "Dataset size"
        << "  " << left << setw(12) << "Dataset type"
        << right << setw(14) << "Minimum"
        << setw(14) << "Average"
        << setw(14) << "Median"
        << setw(14) << "Maximum"
        << "  " << left << "Expected\n";
    out << string(122, '-') << "\n";

    for (size_t i = 0; i < rows.size(); i++) {
        const BenchmarkRow& r = rows[i];
        out << left << setw(30) << r.operation
            << right << setw(13) << r.datasetSize
            << "  " << left << setw(12) << r.datasetType;
        if (r.skipped) {
            out << "  " << left << setw(56) << ("SKIPPED (" + r.skipReason + ")")
                << "  " << r.expectedComplexity << "\n";
        } else {
            out << right << setw(14) << formatMs(r.minMs)
                << setw(14) << formatMs(r.avgMs)
                << setw(14) << formatMs(r.medianMs)
                << setw(14) << formatMs(r.maxMs)
                << "  " << left << r.expectedComplexity << "\n";
        }
    }

    // Doubling-factor scaling summary grouped by (operation, datasetType).
    out << "\n-----------------------------------------------------------------------------------------------------------------\n";
    out << "                              SCALING SUMMARY (MEDIAN ms ACROSS DATASET SIZES)\n";
    out << "-----------------------------------------------------------------------------------------------------------------\n";
    out << left << setw(29) << "Operation"
        << setw(10) << "Type"
        << right << setw(12) << "1k"
        << setw(12) << "2k"
        << setw(12) << "4k"
        << setw(12) << "8k"
        << setw(12) << "16k"
        << setw(12) << "32k"
        << "  " << left << "8k/4k" << "\n";
    out << string(120, '-') << "\n";

    vector<pair<string, string>> seriesKeys;
    for (const auto& r : rows) {
        pair<string, string> key(r.operation, r.datasetType);
        if (find(seriesKeys.begin(), seriesKeys.end(), key) == seriesKeys.end()) {
            seriesKeys.push_back(key);
        }
    }

    for (const auto& key : seriesKeys) {
        double medians[6] = {-1, -1, -1, -1, -1, -1};
        bool skipped[6] = {false, false, false, false, false, false};
        for (const auto& r : rows) {
            if (r.operation == key.first && r.datasetType == key.second) {
                for (int s = 0; s < kNumDatasetSizes; s++) {
                    if (r.datasetSize == kDatasetSizes[s]) {
                        medians[s] = r.medianMs;
                        skipped[s] = r.skipped;
                    }
                }
            }
        }
        out << left << setw(29) << key.first
            << setw(10) << key.second;
        for (int s = 0; s < kNumDatasetSizes; s++) {
            if (skipped[s] || medians[s] < 0.0) {
                out << right << setw(12) << "SKIP";
            } else {
                ostringstream val;
                val << fixed << setprecision(3) << medians[s];
                out << right << setw(12) << val.str();
            }
        }
        out << "  " << left;
        if (!skipped[2] && !skipped[3] && medians[2] > 0.0001) {
            ostringstream ratio;
            ratio << fixed << setprecision(2) << (medians[3] / medians[2]) << "x";
            out << ratio.str();
        } else {
            out << "n/a";
        }
        out << "\n";
    }

    out << "\n-----------------------------------------------------------------------------------------------------------------\n";
    out << "                           THEORETICAL vs. EXPERIMENTAL COMPLEXITY ANALYSIS\n";
    out << "-----------------------------------------------------------------------------------------------------------------\n";
    out << "1. Constant-Time O(1) Operations:\n"
        << "   - Append 1 line (tail pointer), Insert at beginning (pos 1), Delete at beginning (pos 1),\n"
        << "     Undo/Redo at pos 1, and Trie autocomplete queries (bounded by prefix length + 10 results)\n"
        << "     do not scan the full list. Measured times stay near 0.0003-0.2 ms across 1k-32k lines.\n"
        << "   - At sub-microsecond scales, OS scheduling and cache effects can introduce small fluctuations.\n\n"
        << "2. Linear-Time O(n) Operations:\n"
        << "   - Append N lines, Insert/Delete/Undo/Redo at middle (findNode walks N/2 links), Word count,\n"
        << "     Search/Find word (begin/middle/end/not-found all scan every node in findWordInDocument),\n"
        << "     Find & Replace All, Trie insertion, and Insertion Sort on already-sorted input scale ~2x\n"
        << "     when dataset size doubles.\n"
        << "   - Note on Search positions: Because findWordInDocument counts ALL occurrences across every\n"
        << "     line (no early exit), searching near beginning, middle, end, or absent words all take O(n).\n\n"
        << "3. Quadratic-Time O(n^2) Operations vs. O(n log n) Expectation:\n"
        << "   - Our implemented LineList::sort(1) uses doubly-linked-list insertion sort, which performs\n"
        << "     O(n^2) comparisons/shifts (and per-comparison string lowercasing) on random and reverse-\n"
        << "     sorted datasets (~4x increase when N doubles), unlike O(n log n) algorithms such as merge\n"
        << "     sort. Reverse-sorted input is the worst case (~2x slower than random input), while\n"
        << "     already-sorted input achieves insertion sort's O(n) best case across all 32,000 lines.\n"
        << "   - LineList::allText() builds a string via `result = result + current->text`, exhibiting O(n^2)\n"
        << "     scaling as N grows to 32,000 lines.\n";
    out << "=================================================================================================================\n";

    return out.str();
}

bool saveRunCsv(const string& path,
                int runNumber,
                const string& timestamp,
                const vector<BenchmarkRow>& rows) {
    ofstream csv(path.c_str());
    if (!csv) {
        return false;
    }

    csv << "Run,Timestamp,Operation,Dataset_Type,Dataset_Size,Expected_Complexity,Status,"
        << "Trial1_ms,Trial2_ms,Trial3_ms,Min_ms,Avg_ms,Median_ms,Max_ms\n";

    csv << fixed << setprecision(6);
    for (const auto& r : rows) {
        csv << runNumber << ",\"" << timestamp << "\",\"" << r.operation << "\",\""
            << r.datasetType << "\"," << r.datasetSize << ",\"" << r.expectedComplexity << "\",";
        if (r.skipped) {
            csv << "\"SKIPPED (" << r.skipReason << ")\",0,0,0,0,0,0,0\n";
        } else {
            csv << "\"OK\","
                << r.trials[0] << "," << r.trials[1] << "," << r.trials[2] << ","
                << r.minMs << "," << r.avgMs << "," << r.medianMs << "," << r.maxMs << "\n";
        }
    }
    return static_cast<bool>(csv);
}

bool saveRunTxt(const string& path,
                const string& reportText,
                const vector<BenchmarkRow>& rows) {
    ofstream txt(path.c_str());
    if (!txt) {
        return false;
    }

    txt << reportText << "\n";
    txt << "RAW TRIAL MEASUREMENTS (ms)\n";
    txt << "-----------------------------------------------------------------------------------------------------------------\n";
    txt << fixed << setprecision(4);
    for (const auto& r : rows) {
        txt << r.operation << " | " << r.datasetType << " | N=" << r.datasetSize
            << " (" << r.expectedComplexity << "): ";
        if (r.skipped) {
            txt << "SKIPPED (" << r.skipReason << ")\n";
        } else {
            txt << "trials=[" << r.trials[0] << ", " << r.trials[1] << ", " << r.trials[2]
                << "] | min=" << r.minMs << ", avg=" << r.avgMs
                << ", median=" << r.medianMs << ", max=" << r.maxMs << " ms\n";
        }
    }
    return static_cast<bool>(txt);
}

} // namespace

void runBenchmark(double sortTimeoutMs) {
    // Preserve any active editor document & history before running benchmarks.
    bool hadActiveDoc = (lines.size() > 0);
    string savedDoc = hadActiveDoc ? lines.allText() : "";

    cout << "\n=== MINI TEXT EDITOR: PHASE 3 BENCHMARKING SYSTEM ===" << endl;
    ensureBenchmarkDatasetsExist(kDatasetDir);

    int runNumber = findNextRunNumber(kResultsDir);
    string timestamp = currentTimestamp();
    cout << "Starting Benchmark Run #" << runNumber << " (" << timestamp << ")..." << endl;

    vector<BenchmarkRow> rows;
    const string testLine = "benchmark inserted line sample";
    const string autocompletePrefixes[] = {
        "al", "an", "ar", "bi", "bu", "co", "cu", "da", "de", "do",
        "ed", "el", "ex", "fi", "fu", "gr", "hi", "in", "it", "li"
    };
    const int numPrefixes = sizeof(autocompletePrefixes) / sizeof(autocompletePrefixes[0]);

    bool skipSortRandom = false;
    bool skipSortReverse = false;
    double lastRandomSortMedian = 0.0;
    double lastReverseSortMedian = 0.0;

    for (int s = 0; s < kNumDatasetSizes; s++) {
        int n = kDatasetSizes[s];
        cout << "  Loading " << n << "-line datasets and running trials..." << flush;

        LoadedDatasets data;
        if (!loadDatasetFile(getDatasetFilePath(kDatasetDir, "random", n), data.randomLines) ||
            !loadDatasetFile(getDatasetFilePath(kDatasetDir, "sorted", n), data.sortedLines) ||
            !loadDatasetFile(getDatasetFilePath(kDatasetDir, "reverse", n), data.reverseLines) ||
            !loadDatasetFile(getDatasetFilePath(kDatasetDir, "repeated", n), data.repeatedLines) ||
            !loadDatasetFile(getDatasetFilePath(kDatasetDir, "search", n), data.searchLines)) {
            cout << " FAILED to load datasets for N=" << n << endl;
            continue;
        }

        // 1. Append N lines (random)
        rows.push_back(runWithSetup("Append lines (all N)", "random", n, "O(n)",
            [&]() { lines.clear(); clearHistory(); },
            [&]() {
                for (size_t i = 0; i < data.randomLines.size(); i++) {
                    lines.addAtEnd(data.randomLines[i]);
                }
                gBenchmarkSink += static_cast<size_t>(lines.size());
            }));

        // 2. Append 1 line at end (random)
        rows.push_back(runWithSetup("Append 1 line (end)", "random", n, "O(1)",
            [&]() { loadIntoEditor(data.randomLines); },
            [&]() {
                lines.addAtEnd(testLine);
                gBenchmarkSink += static_cast<size_t>(lines.size());
            }));

        // 3. Insert at beginning (pos 1)
        rows.push_back(runWithSetup("Insert at beginning (pos 1)", "random", n, "O(1)",
            [&]() { loadIntoEditor(data.randomLines); },
            [&]() {
                bool ok = lines.insertAt(1, testLine);
                gBenchmarkSink += ok ? 1 : 0;
            }));

        // 4. Insert in middle (pos N/2)
        rows.push_back(runWithSetup("Insert in middle (N/2)", "random", n, "O(n)",
            [&]() { loadIntoEditor(data.randomLines); },
            [&]() {
                bool ok = lines.insertAt(n / 2, testLine);
                gBenchmarkSink += ok ? 1 : 0;
            }));

        // 5. Delete at beginning (pos 1)
        rows.push_back(runWithSetup("Delete line (pos 1)", "random", n, "O(1)",
            [&]() { loadIntoEditor(data.randomLines); },
            [&]() {
                bool ok = lines.deleteAt(1);
                gBenchmarkSink += ok ? 1 : 0;
            }));

        // 6. Delete in middle (pos N/2)
        rows.push_back(runWithSetup("Delete line (middle)", "random", n, "O(n)",
            [&]() { loadIntoEditor(data.randomLines); },
            [&]() {
                bool ok = lines.deleteAt(n / 2);
                gBenchmarkSink += ok ? 1 : 0;
            }));

        // 7. Search/find word across 4 positions on search_<N>.txt
        loadIntoEditor(data.searchLines);
        rows.push_back(runReadOnly("Search (near beginning)", "search", n, "O(n)", [&]() {
            gBenchmarkSink += static_cast<size_t>(findWordInDocument("needle_begin", false));
        }));
        rows.push_back(runReadOnly("Search (middle)", "search", n, "O(n)", [&]() {
            gBenchmarkSink += static_cast<size_t>(findWordInDocument("needle_middle", false));
        }));
        rows.push_back(runReadOnly("Search (near end)", "search", n, "O(n)", [&]() {
            gBenchmarkSink += static_cast<size_t>(findWordInDocument("needle_end", false));
        }));
        rows.push_back(runReadOnly("Search (not found)", "search", n, "O(n)", [&]() {
            gBenchmarkSink += static_cast<size_t>(findWordInDocument("needle_absent_xyz", false));
        }));

        // 8. Find & Replace All (repeated dataset)
        rows.push_back(runWithSetup("Find & Replace All", "repeated", n, "O(n)",
            [&]() { loadIntoEditor(data.repeatedLines); },
            [&]() {
                int changed = 0;
                int replaced = replaceAllInDocument("repeat", "updated", true, changed);
                gBenchmarkSink += static_cast<size_t>(replaced + changed);
            }));

        // 9. Word count (random & repeated datasets)
        loadIntoEditor(data.randomLines);
        rows.push_back(runReadOnly("Word count", "random", n, "O(n)", [&]() {
            gBenchmarkSink += static_cast<size_t>(lines.totalWords() + lines.totalChars());
        }));

        loadIntoEditor(data.repeatedLines);
        rows.push_back(runReadOnly("Word count", "repeated", n, "O(n)", [&]() {
            gBenchmarkSink += static_cast<size_t>(lines.totalWords() + lines.totalChars());
        }));

        // 10. Undo & Redo (pos 1)
        BenchmarkRow undoPos1{"Undo (edit pos 1)", "random", n, "O(1)", false, "", {}, 0, 0, 0, 0};
        BenchmarkRow redoPos1{"Redo (edit pos 1)", "random", n, "O(1)", false, "", {}, 0, 0, 0, 0};
        for (int t = 0; t < kTrials; t++) {
            loadIntoEditor(data.randomLines);
            string oldT = lines.getAt(1);
            lines.editAt(1, testLine);
            recordAction(EDIT_LINE, 1, oldT, testLine, newGroupId());

            undoPos1.trials[t] = measureMs([&]() { gBenchmarkSink += static_cast<size_t>(undoSilent()); });
            redoPos1.trials[t] = measureMs([&]() { gBenchmarkSink += static_cast<size_t>(redoSilent()); });
        }
        computeStats(undoPos1);
        computeStats(redoPos1);
        rows.push_back(undoPos1);
        rows.push_back(redoPos1);

        // 11. Undo & Redo (middle)
        BenchmarkRow undoMid{"Undo (edit middle)", "random", n, "O(n)", false, "", {}, 0, 0, 0, 0};
        BenchmarkRow redoMid{"Redo (edit middle)", "random", n, "O(n)", false, "", {}, 0, 0, 0, 0};
        for (int t = 0; t < kTrials; t++) {
            loadIntoEditor(data.randomLines);
            int mid = n / 2;
            string oldT = lines.getAt(mid);
            lines.editAt(mid, testLine);
            recordAction(EDIT_LINE, mid, oldT, testLine, newGroupId());

            undoMid.trials[t] = measureMs([&]() { gBenchmarkSink += static_cast<size_t>(undoSilent()); });
            redoMid.trials[t] = measureMs([&]() { gBenchmarkSink += static_cast<size_t>(redoSilent()); });
        }
        computeStats(undoMid);
        computeStats(redoMid);
        rows.push_back(undoMid);
        rows.push_back(redoMid);

        // 12. Insertion sort: Random, Already Sorted, Reverse Sorted (with timeout guard)
        if (skipSortRandom) {
            rows.push_back(makeSkippedRow("Insertion sort", "random", n, "O(n^2)",
                "prev median " + formatMs(lastRandomSortMedian) + " > guard"));
        } else {
            BenchmarkRow r = runWithSetup("Insertion sort", "random", n, "O(n^2)",
                [&]() { loadIntoEditor(data.randomLines); },
                [&]() {
                    lines.sort(1);
                    gBenchmarkSink += static_cast<size_t>(lines.size());
                });
            rows.push_back(r);
            lastRandomSortMedian = r.medianMs;
            if (sortTimeoutMs > 0.0 && r.medianMs > sortTimeoutMs) {
                skipSortRandom = true;
            }
        }

        rows.push_back(runWithSetup("Insertion sort", "sorted", n, "O(n)",
            [&]() { loadIntoEditor(data.sortedLines); },
            [&]() {
                lines.sort(1);
                gBenchmarkSink += static_cast<size_t>(lines.size());
            }));

        if (skipSortReverse) {
            rows.push_back(makeSkippedRow("Insertion sort", "reverse", n, "O(n^2)",
                "prev median " + formatMs(lastReverseSortMedian) + " > guard"));
        } else {
            BenchmarkRow r = runWithSetup("Insertion sort", "reverse", n, "O(n^2)",
                [&]() { loadIntoEditor(data.reverseLines); },
                [&]() {
                    lines.sort(1);
                    gBenchmarkSink += static_cast<size_t>(lines.size());
                });
            rows.push_back(r);
            lastReverseSortMedian = r.medianMs;
            if (sortTimeoutMs > 0.0 && r.medianMs > sortTimeoutMs) {
                skipSortReverse = true;
            }
        }

        // 13. Document copy (LineList::allText)
        loadIntoEditor(data.randomLines);
        rows.push_back(runReadOnly("Document copy (allText)", "random", n, "O(n^2)", [&]() {
            string copy = lines.allText();
            gBenchmarkSink += copy.length();
        }));

        // 14. Trie insertion (random & repeated)
        Trie benchTrie;
        loadIntoEditor(data.randomLines);
        rows.push_back(runWithSetup("Trie insertion", "random", n, "O(n)",
            [&]() { benchTrie.clear(); },
            [&]() { buildTrieFromDocument(benchTrie); }));

        loadIntoEditor(data.repeatedLines);
        rows.push_back(runWithSetup("Trie insertion", "repeated", n, "O(n)",
            [&]() { benchTrie.clear(); },
            [&]() { buildTrieFromDocument(benchTrie); }));

        // 15. Trie search / autocomplete (20 prefix queries on populated random Trie)
        loadIntoEditor(data.randomLines);
        buildTrieFromDocument(benchTrie);
        rows.push_back(runReadOnly("Trie autocomplete (20x)", "random", n, "O(1)", [&]() {
            string suggestions[11];
            int foundCount = 0;
            for (int q = 0; q < numPrefixes; q++) {
                foundCount += benchTrie.suggest(autocompletePrefixes[q], suggestions, 10);
            }
            gBenchmarkSink += static_cast<size_t>(foundCount);
        }));

        cout << " done." << endl;
    }

    // Restore original editor document and clear benchmark history.
    lines.clear();
    clearHistory();
    if (hadActiveDoc) {
        lines.setAllText(savedDoc);
    }

    string reportText = buildSummaryReport(runNumber, timestamp, sortTimeoutMs, rows);
    cout << "\n" << reportText << endl;

    string runTxtPath = kResultsDir + "/benchmark_run_" + to_string(runNumber) + ".txt";
    string runCsvPath = kResultsDir + "/benchmark_run_" + to_string(runNumber) + ".csv";
    string latestResultsTxtPath = kResultsDir + "/benchmark_report_latest.txt";
    string rootLatestTxtPath = "benchmark_report.txt";

    if (saveRunTxt(runTxtPath, reportText, rows)) {
        cout << "Saved run TXT report  : " << runTxtPath << endl;
    }
    if (saveRunCsv(runCsvPath, runNumber, timestamp, rows)) {
        cout << "Saved run CSV report  : " << runCsvPath << endl;
    }
    if (saveRunTxt(latestResultsTxtPath, reportText, rows)) {
        cout << "Updated latest report : " << latestResultsTxtPath << endl;
    }
    if (saveRunTxt(rootLatestTxtPath, reportText, rows)) {
        cout << "Updated latest report : " << rootLatestTxtPath << endl;
    }
}
