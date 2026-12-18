#ifndef SCOREBOARDLAB_FREQUENCY_ARRAY_H
#define SCOREBOARDLAB_FREQUENCY_ARRAY_H

#include "Student.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <vector>

namespace sblab {

/**
 * Approach 3: Frequency Array over Bounded Scores [0, 100]
 *
 * Maintains a fixed-size array `frequency[0..100]` (M = 101 buckets), where
 * frequency[s] stores how many students currently have score s.
 *
 * Complexity (where M = 101 is constant):
 *   - Frequency update (add / remove / update): O(1)
 *   - kthSmallest (scan 0 -> 100):              O(M)
 *   - kthLargest  (scan 100 -> 0):              O(M)
 *   - topK        (scan 100 -> 0):              O(M + k)
 *   - Competition rank (sum > score):           O(M)
 *   - Auxiliary space:                          O(M) fixed (101 integers)
 */
class FrequencyArray {
public:
    FrequencyArray() { clear(); }

    void clear() {
        frequency_.fill(0);
        totalCount_ = 0;
    }

    void init(const std::vector<int>& scores) {
        clear();
        for (int s : scores) {
            addScore(s);
        }
    }

    std::size_t size() const { return totalCount_; }

    int countOf(int score) const {
        if (score < MIN_SCORE || score > MAX_SCORE) return 0;
        return frequency_[static_cast<std::size_t>(score)];
    }

    bool addScore(int score) {
        if (score < MIN_SCORE || score > MAX_SCORE) return false;
        ++frequency_[static_cast<std::size_t>(score)];
        ++totalCount_;
        return true;
    }

    bool removeScore(int score) {
        if (score < MIN_SCORE || score > MAX_SCORE) return false;
        std::size_t idx = static_cast<std::size_t>(score);
        if (frequency_[idx] <= 0) return false;
        --frequency_[idx];
        --totalCount_;
        return true;
    }

    bool updateScore(int oldScore, int newScore) {
        if (oldScore < MIN_SCORE || oldScore > MAX_SCORE ||
            newScore < MIN_SCORE || newScore > MAX_SCORE) {
            return false;
        }
        std::size_t oldIdx = static_cast<std::size_t>(oldScore);
        if (frequency_[oldIdx] <= 0) return false;
        --frequency_[oldIdx];
        ++frequency_[static_cast<std::size_t>(newScore)];
        return true;
    }

    // Traverse scores 0 -> 100, accumulating counts until cumulative >= k
    std::optional<int> kthSmallest(std::size_t k) const {
        if (k == 0 || k > totalCount_) return std::nullopt;
        std::size_t cumulative = 0;
        for (int score = MIN_SCORE; score <= MAX_SCORE; ++score) {
            cumulative += static_cast<std::size_t>(frequency_[static_cast<std::size_t>(score)]);
            if (cumulative >= k) {
                return score;
            }
        }
        return std::nullopt;
    }

    // Traverse scores 100 -> 0, accumulating counts until cumulative >= k
    std::optional<int> kthLargest(std::size_t k) const {
        if (k == 0 || k > totalCount_) return std::nullopt;
        std::size_t cumulative = 0;
        for (int score = MAX_SCORE; score >= MIN_SCORE; --score) {
            cumulative += static_cast<std::size_t>(frequency_[static_cast<std::size_t>(score)]);
            if (cumulative >= k) {
                return score;
            }
        }
        return std::nullopt;
    }

    std::vector<int> topK(std::size_t k) const {
        if (k == 0 || k > totalCount_) return {};
        std::vector<int> result;
        result.reserve(k);
        for (int score = MAX_SCORE; score >= MIN_SCORE && result.size() < k; --score) {
            int freq = frequency_[static_cast<std::size_t>(score)];
            int take = std::min(freq, static_cast<int>(k - result.size()));
            for (int c = 0; c < take; ++c) {
                result.push_back(score);
            }
        }
        return result;
    }

    // Competition rank = 1 + sum of frequencies for all scores strictly > score
    std::optional<int> rankOfScore(int score) const {
        if (totalCount_ == 0) return std::nullopt;
        int start = std::max(MIN_SCORE, score + 1);
        int strictlyHigher = 0;
        for (int s = start; s <= MAX_SCORE; ++s) {
            strictlyHigher += frequency_[static_cast<std::size_t>(s)];
        }
        return 1 + strictlyHigher;
    }

private:
    std::array<int, SCORE_RANGE> frequency_{};
    std::size_t totalCount_ = 0;
};

} // namespace sblab

#endif // SCOREBOARDLAB_FREQUENCY_ARRAY_H
