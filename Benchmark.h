#ifndef SCOREBOARDLAB_BENCHMARK_H
#define SCOREBOARDLAB_BENCHMARK_H

#include "FrequencyArray.h"
#include "HeapApproach.h"
#include "SortingApproach.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <random>
#include <string>
#include <vector>

namespace sblab {

struct BenchmarkRow {
    std::string algorithm;
    std::size_t datasetSize = 0;
    std::size_t queriesExecuted = 0;
    std::size_t updatesExecuted = 0;
    double medianQueryMs = 0.0;
    double medianUpdateMs = 0.0;
    double medianTotalMs = 0.0;
    std::string note;
};

namespace BenchmarkRunner {

inline double medianOf(std::vector<double> vals) {
    if (vals.empty()) return 0.0;
    std::sort(vals.begin(), vals.end());
    std::size_t mid = vals.size() / 2;
    return (vals.size() % 2 == 1) ? vals[mid] : 0.5 * (vals[mid - 1] + vals[mid]);
}

inline volatile long long& sink() {
    static volatile long long val = 0;
    return val;
}

/**
 * Benchmarks Repeated Sorting, Bounded Heap, and Frequency Array across
 * dataset sizes {100, 1000, 10000, 100000} using a fixed random seed.
 *
 * Workload per size: 50 queries (kthSmallest, kthLargest, topK, rankOfScore) + 50 updates.
 * Sorting and Frequency Array execute all 50 queries.
 * Heap executes only kthSmallest, kthLargest, and topK (rankOfScore is skipped because
 * binary heaps do not natively support efficient arbitrary rank queries).
 */
inline std::vector<BenchmarkRow> runSuite(const std::vector<std::size_t>& sizes = {100, 1000, 10000, 100000},
                                          std::size_t numQueries = 50,
                                          std::size_t numUpdates = 50,
                                          int repetitions = 5,
                                          unsigned int seed = 65) {
    using clock = std::chrono::steady_clock;
    std::vector<BenchmarkRow> rows;

    struct Op {
        bool isUpdate = false;
        int type = 0; // 0=kthSmallest, 1=kthLargest, 2=topK, 3=rankOfScore
        std::size_t idx = 0;
        std::size_t k = 1;
        int targetScore = 0;
        int newScore = 0;
    };

    for (std::size_t n : sizes) {
        std::mt19937 rng(seed + static_cast<unsigned int>(n));
        std::uniform_int_distribution<int> scoreDist(MIN_SCORE, MAX_SCORE);
        std::uniform_int_distribution<std::size_t> idxDist(0, n - 1);
        std::uniform_int_distribution<std::size_t> kDist(1, n);
        std::uniform_int_distribution<std::size_t> topKDist(1, std::min<std::size_t>(n, 10));
        std::uniform_int_distribution<int> qTypeDist(0, 3);

        std::vector<int> initial(n);
        for (std::size_t i = 0; i < n; ++i) initial[i] = scoreDist(rng);

        std::vector<Op> ops;
        ops.reserve(numQueries + numUpdates);
        std::size_t heapQueryCount = 0;
        for (std::size_t i = 0; i < numQueries; ++i) {
            Op op;
            op.isUpdate = false;
            op.type = qTypeDist(rng);
            if (op.type == 2) op.k = topKDist(rng);
            else if (op.type == 3) op.targetScore = scoreDist(rng);
            else op.k = kDist(rng);
            if (op.type != 3) ++heapQueryCount;
            ops.push_back(op);
        }
        for (std::size_t i = 0; i < numUpdates; ++i) {
            Op op;
            op.isUpdate = true;
            op.idx = idxDist(rng);
            op.newScore = scoreDist(rng);
            ops.push_back(op);
        }
        std::shuffle(ops.begin(), ops.end(), rng);

        std::vector<double> sortQ, sortU, sortT;
        std::vector<double> heapQ, heapU, heapT;
        std::vector<double> freqQ, freqU, freqT;

        for (int rep = 0; rep < repetitions; ++rep) {
            // 1. Repeated Sorting
            {
                std::vector<int> arr = initial;
                double qNs = 0.0, uNs = 0.0;
                long long sum = 0;
                for (const auto& op : ops) {
                    if (op.isUpdate) {
                        auto t0 = clock::now();
                        arr[op.idx] = op.newScore;
                        auto t1 = clock::now();
                        uNs += std::chrono::duration<double, std::nano>(t1 - t0).count();
                    } else {
                        auto t0 = clock::now();
                        if (op.type == 0) sum += SortingApproach::kthSmallest(arr, op.k).value_or(0);
                        else if (op.type == 1) sum += SortingApproach::kthLargest(arr, op.k).value_or(0);
                        else if (op.type == 2) {
                            auto tk = SortingApproach::topK(arr, op.k);
                            if (!tk.empty()) sum += tk[0];
                        } else {
                            sum += SortingApproach::rankOfScore(arr, op.targetScore).value_or(0);
                        }
                        auto t1 = clock::now();
                        qNs += std::chrono::duration<double, std::nano>(t1 - t0).count();
                    }
                }
                sink() = sum;
                sortQ.push_back(qNs / 1e6);
                sortU.push_back(uNs / 1e6);
                sortT.push_back((qNs + uNs) / 1e6);
            }

            // 2. Heap / Priority Queue (rankOfScore skipped: unsupported natively)
            {
                std::vector<int> arr = initial;
                double qNs = 0.0, uNs = 0.0;
                long long sum = 0;
                for (const auto& op : ops) {
                    if (op.isUpdate) {
                        auto t0 = clock::now();
                        arr[op.idx] = op.newScore;
                        auto t1 = clock::now();
                        uNs += std::chrono::duration<double, std::nano>(t1 - t0).count();
                    } else if (op.type != 3) {
                        auto t0 = clock::now();
                        if (op.type == 0) sum += HeapApproach::kthSmallest(arr, op.k).value_or(0);
                        else if (op.type == 1) sum += HeapApproach::kthLargest(arr, op.k).value_or(0);
                        else {
                            auto tk = HeapApproach::topK(arr, op.k);
                            if (!tk.empty()) sum += tk[0];
                        }
                        auto t1 = clock::now();
                        qNs += std::chrono::duration<double, std::nano>(t1 - t0).count();
                    }
                }
                sink() = sum;
                heapQ.push_back(qNs / 1e6);
                heapU.push_back(uNs / 1e6);
                heapT.push_back((qNs + uNs) / 1e6);
            }

            // 3. Frequency Array
            {
                std::vector<int> arr = initial;
                FrequencyArray fa;
                auto init0 = clock::now();
                fa.init(arr);
                auto init1 = clock::now();
                double initNs = std::chrono::duration<double, std::nano>(init1 - init0).count();

                double qNs = 0.0, uNs = 0.0;
                long long sum = 0;
                for (const auto& op : ops) {
                    if (op.isUpdate) {
                        auto t0 = clock::now();
                        int oldS = arr[op.idx];
                        arr[op.idx] = op.newScore;
                        fa.updateScore(oldS, op.newScore);
                        auto t1 = clock::now();
                        uNs += std::chrono::duration<double, std::nano>(t1 - t0).count();
                    } else {
                        auto t0 = clock::now();
                        if (op.type == 0) sum += fa.kthSmallest(op.k).value_or(0);
                        else if (op.type == 1) sum += fa.kthLargest(op.k).value_or(0);
                        else if (op.type == 2) {
                            auto tk = fa.topK(op.k);
                            if (!tk.empty()) sum += tk[0];
                        } else {
                            sum += fa.rankOfScore(op.targetScore).value_or(0);
                        }
                        auto t1 = clock::now();
                        qNs += std::chrono::duration<double, std::nano>(t1 - t0).count();
                    }
                }
                sink() = sum;
                freqQ.push_back(qNs / 1e6);
                freqU.push_back(uNs / 1e6);
                freqT.push_back((initNs + qNs + uNs) / 1e6);
            }
        }

        rows.push_back({"Sorting", n, numQueries, numUpdates,
                        medianOf(sortQ), medianOf(sortU), medianOf(sortT),
                        "Includes rankOfScore"});
        rows.push_back({"Heap", n, heapQueryCount, numUpdates,
                        medianOf(heapQ), medianOf(heapU), medianOf(heapT),
                        "Rank unsupported (kth/topK only)"});
        rows.push_back({"FrequencyArray", n, numQueries, numUpdates,
                        medianOf(freqQ), medianOf(freqU), medianOf(freqT),
                        "Includes rankOfScore"});
    }
    return rows;
}

inline bool exportCSV(const std::string& filepath, const std::vector<BenchmarkRow>& rows) {
    std::ofstream fout(filepath);
    if (!fout.is_open()) return false;
    fout << "algorithm,dataset_size,queries,updates,median_query_ms,median_update_ms,median_total_ms,note\n";
    fout << std::fixed << std::setprecision(4);
    for (const auto& r : rows) {
        fout << r.algorithm << "," << r.datasetSize << "," << r.queriesExecuted << ","
             << r.updatesExecuted << "," << r.medianQueryMs << "," << r.medianUpdateMs << ","
             << r.medianTotalMs << ",\"" << r.note << "\"\n";
    }
    return fout.good();
}

} // namespace BenchmarkRunner

} // namespace sblab

#endif // SCOREBOARDLAB_BENCHMARK_H
