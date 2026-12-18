#ifndef SCOREBOARDLAB_SORTING_APPROACH_H
#define SCOREBOARDLAB_SORTING_APPROACH_H

#include "Student.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

namespace sblab {

/**
 * Approach 1: Repeated Sorting (Correctness Baseline)
 *
 * Uses C++ std::sort() (Introsort: Quicksort + Heapsort + Insertion Sort).
 * Because every query copies and sorts the score list from scratch:
 *   - Time Complexity:  O(n log n) per query (kthSmallest, kthLargest, topK, rankOfScore)
 *   - Auxiliary Space:  O(n) for the temporary sorted copy (plus O(log n) sort recursion stack)
 *
 * Advantage: Simple and serves as an exact correctness baseline.
 * Drawback:  Expensive when queries occur frequently on large scoreboards.
 */
namespace SortingApproach {

inline std::optional<int> kthSmallest(const std::vector<int>& scores, std::size_t k) {
    if (k == 0 || k > scores.size()) return std::nullopt;
    std::vector<int> sorted = scores;
    std::sort(sorted.begin(), sorted.end());
    return sorted[k - 1];
}

inline std::optional<int> kthLargest(const std::vector<int>& scores, std::size_t k) {
    if (k == 0 || k > scores.size()) return std::nullopt;
    std::vector<int> sorted = scores;
    std::sort(sorted.begin(), sorted.end());
    return sorted[sorted.size() - k];
}

inline std::vector<int> topK(const std::vector<int>& scores, std::size_t k) {
    if (k == 0 || k > scores.size()) return {};
    std::vector<int> sorted = scores;
    std::sort(sorted.begin(), sorted.end(), std::greater<int>());
    sorted.resize(k);
    return sorted;
}

// Competition ranking: rank(score) = 1 + number of scores strictly greater than score
inline std::optional<int> rankOfScore(const std::vector<int>& scores, int targetScore) {
    if (scores.empty()) return std::nullopt;
    std::vector<int> sorted = scores;
    std::sort(sorted.begin(), sorted.end());

    // std::upper_bound points to the first element strictly greater than targetScore
    auto it = std::upper_bound(sorted.begin(), sorted.end(), targetScore);
    int strictlyGreater = static_cast<int>(sorted.end() - it);
    return 1 + strictlyGreater;
}

// Builds a descending leaderboard with Competition ranking (95, 90, 90, 85 -> 1, 2, 2, 4)
inline std::vector<RankedStudent> buildLeaderboard(const std::vector<Student>& students) {
    std::vector<Student> sorted = students;
    std::sort(sorted.begin(), sorted.end(), [](const Student& a, const Student& b) {
        if (a.score != b.score) return a.score > b.score;
        return a.id < b.id; // tie-break by student ID for stable display
    });

    std::vector<RankedStudent> board;
    board.reserve(sorted.size());
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        int rank = 1;
        if (i > 0 && sorted[i].score == sorted[i - 1].score) {
            rank = board.back().rank; // tied score shares the same rank
        } else {
            rank = static_cast<int>(i + 1); // next distinct score skips tied positions
        }
        board.push_back(RankedStudent{sorted[i], rank});
    }
    return board;
}

} // namespace SortingApproach

} // namespace sblab

#endif // SCOREBOARDLAB_SORTING_APPROACH_H
