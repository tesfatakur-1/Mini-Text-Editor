#include "datasetGenerator.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>

using namespace std;
namespace fs = std::filesystem;

const int kDatasetSizes[] = {1000, 2000, 4000, 8000, 16000, 32000};
const int kNumDatasetSizes = sizeof(kDatasetSizes) / sizeof(kDatasetSizes[0]);

namespace {

const string kVocab[] = {
    "algorithm", "analysis", "array", "binary", "buffer", "compiler",
    "complexity", "cursor", "data", "delete", "document", "editor",
    "element", "experiment", "filter", "function", "graph", "history",
    "index", "insert", "iteration", "linked", "list", "memory",
    "module", "node", "operation", "pointer", "prefix", "process",
    "program", "progress", "project", "queue", "record", "redo",
    "replace", "search", "sequence", "sort", "stack", "string",
    "structure", "syntax", "target", "text", "tree", "trie",
    "undo", "update", "value", "vector", "word"
};
const int kVocabSize = sizeof(kVocab) / sizeof(kVocab[0]);

string toLowerCopy(const string& s) {
    string out = s;
    for (size_t i = 0; i < out.length(); i++) {
        out[i] = static_cast<char>(tolower(static_cast<unsigned char>(out[i])));
    }
    return out;
}

bool fileIsNonEmpty(const string& path) {
    error_code ec;
    return fs::exists(path, ec) && fs::is_regular_file(path, ec) && fs::file_size(path, ec) > 0;
}

bool writeLinesToFile(const string& path, const vector<string>& linesOut) {
    ofstream out(path.c_str());
    if (!out) {
        return false;
    }
    for (size_t i = 0; i < linesOut.size(); i++) {
        out << linesOut[i] << '\n';
    }
    return static_cast<bool>(out);
}

vector<string> buildRandomLines(int count, unsigned int seed) {
    mt19937 rng(seed);
    uniform_int_distribution<int> lenDist(3, 8);
    uniform_int_distribution<int> wordDist(0, kVocabSize - 1);

    vector<string> result;
    result.reserve(count);
    for (int i = 0; i < count; i++) {
        int wordsInLine = lenDist(rng);
        string line;
        for (int w = 0; w < wordsInLine; w++) {
            if (w > 0) line += ' ';
            line += kVocab[wordDist(rng)];
        }
        result.push_back(line);
    }
    return result;
}

vector<string> buildRepeatedLines(int count, unsigned int seed) {
    mt19937 rng(seed);
    uniform_int_distribution<int> wordDist(0, kVocabSize - 1);

    vector<string> result;
    result.reserve(count);
    for (int i = 0; i < count; i++) {
        string filler = kVocab[wordDist(rng)];
        // Every line contains repeated words ("repeat") plus varied words.
        string line = "repeat " + filler + " repeat " + kVocab[wordDist(rng)] + " repeat";
        result.push_back(line);
    }
    return result;
}

vector<string> buildSearchLines(int count, unsigned int seed) {
    mt19937 rng(seed);
    uniform_int_distribution<int> wordDist(0, kVocabSize - 1);

    vector<string> result;
    result.reserve(count);
    for (int i = 0; i < count; i++) {
        string line = kVocab[wordDist(rng)] + " " +
                      kVocab[wordDist(rng)] + " " +
                      kVocab[wordDist(rng)] + " " +
                      kVocab[wordDist(rng)];
        if (i == 0) {
            line = "needle_begin " + line;
        } else if (i == count / 2) {
            line = line + " needle_middle";
        } else if (i == count - 1) {
            line = line + " needle_end";
        }
        result.push_back(line);
    }
    return result;
}

} // namespace

string getDatasetFilePath(const string& datasetDir,
                          const string& datasetType,
                          int lineCount) {
    return datasetDir + "/" + datasetType + "_" + to_string(lineCount) + ".txt";
}

void ensureBenchmarkDatasetsExist(const string& datasetDir) {
    error_code ec;
    fs::create_directories(datasetDir, ec);

    int generatedCount = 0;

    for (int i = 0; i < kNumDatasetSizes; i++) {
        int n = kDatasetSizes[i];
        unsigned int seed = 1000u + static_cast<unsigned int>(n);

        string randomPath = getDatasetFilePath(datasetDir, "random", n);
        string sortedPath = getDatasetFilePath(datasetDir, "sorted", n);
        string reversePath = getDatasetFilePath(datasetDir, "reverse", n);
        string repeatedPath = getDatasetFilePath(datasetDir, "repeated", n);
        string searchPath = getDatasetFilePath(datasetDir, "search", n);

        vector<string> randomLines;
        if (!fileIsNonEmpty(randomPath) || !fileIsNonEmpty(sortedPath) || !fileIsNonEmpty(reversePath)) {
            randomLines = buildRandomLines(n, seed);
        }

        if (!fileIsNonEmpty(randomPath)) {
            if (writeLinesToFile(randomPath, randomLines)) generatedCount++;
        }

        if (!fileIsNonEmpty(sortedPath)) {
            vector<string> sortedLines = randomLines;
            sort(sortedLines.begin(), sortedLines.end(),
                 [](const string& a, const string& b) {
                     return toLowerCopy(a) < toLowerCopy(b);
                 });
            if (writeLinesToFile(sortedPath, sortedLines)) generatedCount++;
        }

        if (!fileIsNonEmpty(reversePath)) {
            vector<string> reverseLines = randomLines;
            sort(reverseLines.begin(), reverseLines.end(),
                 [](const string& a, const string& b) {
                     return toLowerCopy(a) > toLowerCopy(b);
                 });
            if (writeLinesToFile(reversePath, reverseLines)) generatedCount++;
        }

        if (!fileIsNonEmpty(repeatedPath)) {
            vector<string> repeatedLines = buildRepeatedLines(n, seed + 17u);
            if (writeLinesToFile(repeatedPath, repeatedLines)) generatedCount++;
        }

        if (!fileIsNonEmpty(searchPath)) {
            vector<string> searchLines = buildSearchLines(n, seed + 31u);
            if (writeLinesToFile(searchPath, searchLines)) generatedCount++;
        }
    }

    if (generatedCount > 0) {
        cout << "Generated " << generatedCount << " dataset file(s) in " << datasetDir << "/." << endl;
    } else {
        cout << "All dataset files already exist in " << datasetDir << "/." << endl;
    }
}

bool loadDatasetFile(const string& filePath, vector<string>& outLines) {
    outLines.clear();
    ifstream in(filePath.c_str());
    if (!in) {
        return false;
    }
    string line;
    while (getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        outLines.push_back(line);
    }
    return !outLines.empty();
}
