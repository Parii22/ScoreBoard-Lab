#ifndef SCOREBOARDLAB_HEAP_APPROACH_H
#define SCOREBOARDLAB_HEAP_APPROACH_H

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <queue>
#include <vector>

namespace sblab {

/**
 * Approach 2: Heap / Priority Queue (std::priority_queue)
 *
 * Uses bounded binary heaps of size k:
 *   - kthSmallest(k): Bounded Max-Heap of size k -> O(n log k) time, O(k) space.
 *     If the heap holds the k smallest elements seen so far, its root (maximum of those k)
 *     acts as the threshold; any smaller incoming score evicts the root.
 *   - kthLargest(k) & topK(k): Bounded Min-Heap of size k -> O(n log k) time, O(k) space.
 *     If the heap holds the k largest elements seen so far, its root (minimum of those k)
 *     acts as the threshold; any larger incoming score evicts the root.
 *
 * Limitation on arbitrary rank queries:
 *   A heap only maintains the parent-child heap property, not full sorted order across
 *   branches. Therefore, it cannot answer arbitrary rankOfScore(x) queries efficiently
 *   without scanning all n elements in O(n) or draining the heap in O(n log n).
 */
namespace HeapApproach {

inline std::optional<int> kthSmallest(const std::vector<int>& scores, std::size_t k) {
    if (k == 0 || k > scores.size()) return std::nullopt;

    // Max-Heap of capacity k stores the k smallest scores encountered so far
    std::priority_queue<int> maxHeap;
    for (int score : scores) {
        if (maxHeap.size() < k) {
            maxHeap.push(score);
        } else if (score < maxHeap.top()) {
            maxHeap.pop();
            maxHeap.push(score);
        }
    }
    return maxHeap.top();
}

inline std::optional<int> kthLargest(const std::vector<int>& scores, std::size_t k) {
    if (k == 0 || k > scores.size()) return std::nullopt;

    // Min-Heap of capacity k stores the k largest scores encountered so far
    std::priority_queue<int, std::vector<int>, std::greater<int>> minHeap;
    for (int score : scores) {
        if (minHeap.size() < k) {
            minHeap.push(score);
        } else if (score > minHeap.top()) {
            minHeap.pop();
            minHeap.push(score);
        }
    }
    return minHeap.top();
}

inline std::vector<int> topK(const std::vector<int>& scores, std::size_t k) {
    if (k == 0 || k > scores.size()) return {};

    // Bounded Min-Heap of size k finds the top-k largest scores in O(n log k) time, O(k) space
    std::priority_queue<int, std::vector<int>, std::greater<int>> minHeap;
    for (int score : scores) {
        if (minHeap.size() < k) {
            minHeap.push(score);
        } else if (score > minHeap.top()) {
            minHeap.pop();
            minHeap.push(score);
        }
    }

    std::vector<int> result;
    result.reserve(k);
    while (!minHeap.empty()) {
        result.push_back(minHeap.top());
        minHeap.pop();
    }
    std::reverse(result.begin(), result.end()); // convert ascending min-heap pops to descending order
    return result;
}

} // namespace HeapApproach

} // namespace sblab

#endif // SCOREBOARDLAB_HEAP_APPROACH_H
