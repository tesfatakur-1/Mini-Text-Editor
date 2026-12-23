#ifndef DATASET_GENERATOR_H
#define DATASET_GENERATOR_H

#include <string>
#include <vector>

// Supported benchmark dataset sizes (lines).
extern const int kDatasetSizes[];
extern const int kNumDatasetSizes;

// Ensures all 30 dataset files (random, sorted, reverse, repeated, search)
// for 1,000 through 32,000 lines exist under datasetDir. Missing or empty
// files are generated deterministically; existing non-empty files are kept.
void ensureBenchmarkDatasetsExist(const std::string& datasetDir);

// Loads all lines from a dataset file into memory (outside timed sections).
bool loadDatasetFile(const std::string& filePath, std::vector<std::string>& outLines);

// Builds the expected path for a dataset type ("random", "sorted", "reverse",
// "repeated", "search") and line count under datasetDir.
std::string getDatasetFilePath(const std::string& datasetDir,
                               const std::string& datasetType,
                               int lineCount);

#endif
