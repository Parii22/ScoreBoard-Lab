#ifndef SCOREBOARDLAB_TEST_CASES_H
#define SCOREBOARDLAB_TEST_CASES_H

#include "FrequencyArray.h"
#include "HeapApproach.h"
#include "Scoreboard.h"
#include "SortingApproach.h"

#include <cstdio>
#include <random>
#include <string>
#include <vector>

namespace sblab {

struct TestCaseResult {
    std::string name;
    std::string expected;
    std::string actual;
    bool passed = false;
};

namespace TestSuite {

inline bool verifyEnginesMatch(const std::vector<int>& scores, const FrequencyArray& freq,
                               std::string& err) {
    std::size_t n = scores.size();
    if (freq.size() != n) {
        err = "Size mismatch: scores=" + std::to_string(n) + " freq=" + std::to_string(freq.size());
        return false;
    }
    if (n == 0) {
        if (SortingApproach::kthSmallest(scores, 1).has_value() ||
            HeapApproach::kthSmallest(scores, 1).has_value() ||
            freq.kthSmallest(1).has_value()) {
            err = "Expected nullopt for empty scoreboard";
            return false;
        }
        return true;
    }

    for (std::size_t k = 1; k <= n; ++k) {
        auto s1 = SortingApproach::kthSmallest(scores, k);
        auto h1 = HeapApproach::kthSmallest(scores, k);
        auto f1 = freq.kthSmallest(k);
        if (s1 != h1 || s1 != f1) {
            err = "kthSmallest(" + std::to_string(k) + ") mismatch";
            return false;
        }

        auto s2 = SortingApproach::kthLargest(scores, k);
        auto h2 = HeapApproach::kthLargest(scores, k);
        auto f2 = freq.kthLargest(k);
        if (s2 != h2 || s2 != f2) {
            err = "kthLargest(" + std::to_string(k) + ") mismatch";
            return false;
        }
    }

    for (std::size_t k : {std::size_t{1}, std::max<std::size_t>(1, n / 2), n}) {
        auto ts = SortingApproach::topK(scores, k);
        auto th = HeapApproach::topK(scores, k);
        auto tf = freq.topK(k);
        if (ts != th || ts != tf) {
            err = "topK(" + std::to_string(k) + ") mismatch";
            return false;
        }
    }

    for (int v : scores) {
        if (SortingApproach::rankOfScore(scores, v) != freq.rankOfScore(v)) {
            err = "rankOfScore(" + std::to_string(v) + ") mismatch";
            return false;
        }
    }
    return true;
}

inline std::vector<TestCaseResult> runAll() {
    std::vector<TestCaseResult> results;
    std::string err;

    // 1. Empty scoreboard
    {
        std::vector<int> scores;
        FrequencyArray fa;
        bool ok = verifyEnginesMatch(scores, fa, err) &&
                  !SortingApproach::rankOfScore(scores, 50).has_value() &&
                  !fa.rankOfScore(50).has_value();
        results.push_back({"01. Empty scoreboard", "All queries reject (nullopt)",
                           ok ? "All queries rejected safely" : err, ok});
    }

    // 2. One student
    {
        std::vector<int> scores = {75};
        FrequencyArray fa;
        fa.init(scores);
        auto r = fa.rankOfScore(75);
        auto ks = fa.kthSmallest(1);
        bool ok = verifyEnginesMatch(scores, fa, err) && ks == 75 && r == 1;
        results.push_back({"02. One student", "kthSmall(1)=75, rank(75)=1",
                           "kthSmall(1)=" + std::to_string(ks.value_or(-1)) +
                               ", rank(75)=" + std::to_string(r.value_or(-1)),
                           ok});
    }

    // 3. Multiple students
    {
        std::vector<int> scores = {64, 88, 72, 95, 51};
        FrequencyArray fa;
        fa.init(scores);
        bool ok = verifyEnginesMatch(scores, fa, err) && fa.kthSmallest(3) == 72 &&
                  fa.kthLargest(2) == 88 && fa.rankOfScore(88) == 2;
        results.push_back({"03. Multiple students", "kthSmall(3)=72, kthLarge(2)=88, rank=2",
                           ok ? "Matched Sorting, Heap & FreqArray" : err, ok});
    }

    // 4. Duplicate scores (and competition ranking 95,90,90,85,80 -> 1,2,2,4,5)
    {
        std::vector<int> scores = {95, 90, 90, 85, 80};
        FrequencyArray fa;
        fa.init(scores);
        bool ok = verifyEnginesMatch(scores, fa, err) &&
                  fa.kthSmallest(2) == 85 && fa.kthSmallest(3) == 90 &&
                  fa.kthSmallest(4) == 90 && fa.rankOfScore(95) == 1 &&
                  fa.rankOfScore(90) == 2 && fa.rankOfScore(85) == 4 && fa.rankOfScore(80) == 5;
        results.push_back({"04. Duplicate scores & ties", "Ranks 1,2,2,4,5; kthSmall(3,4)=90",
                           "Ranks=" + std::to_string(fa.rankOfScore(95).value_or(-1)) + "," +
                               std::to_string(fa.rankOfScore(90).value_or(-1)) + "," +
                               std::to_string(fa.rankOfScore(90).value_or(-1)) + "," +
                               std::to_string(fa.rankOfScore(85).value_or(-1)) + "," +
                               std::to_string(fa.rankOfScore(80).value_or(-1)),
                           ok});
    }

    // 5. All students having the same score
    {
        std::vector<int> scores(6, 50);
        FrequencyArray fa;
        fa.init(scores);
        bool ok = verifyEnginesMatch(scores, fa, err) && fa.rankOfScore(50) == 1;
        results.push_back({"05. All scores equal", "All 6 tied at rank 1, kth=50",
                           "rank(50)=" + std::to_string(fa.rankOfScore(50).value_or(-1)), ok});
    }

    // 6. Minimum score 0
    {
        std::vector<int> scores = {0, 40, 0, 80};
        FrequencyArray fa;
        fa.init(scores);
        bool ok = verifyEnginesMatch(scores, fa, err) && fa.kthSmallest(1) == 0 &&
                  fa.kthSmallest(2) == 0 && fa.rankOfScore(0) == 3;
        results.push_back({"06. Minimum score 0", "kthSmall(1,2)=0, rank(0)=3",
                           "kthSmall(1)=" + std::to_string(fa.kthSmallest(1).value_or(-1)) +
                               ", rank(0)=" + std::to_string(fa.rankOfScore(0).value_or(-1)),
                           ok});
    }

    // 7. Maximum score 100
    {
        std::vector<int> scores = {10, 100, 65, 100};
        FrequencyArray fa;
        fa.init(scores);
        bool ok = verifyEnginesMatch(scores, fa, err) && fa.kthLargest(1) == 100 &&
                  fa.kthLargest(2) == 100 && fa.rankOfScore(100) == 1;
        results.push_back({"07. Maximum score 100", "kthLarge(1,2)=100, rank(100)=1",
                           "kthLarge(1)=" + std::to_string(fa.kthLargest(1).value_or(-1)) +
                               ", rank(100)=" + std::to_string(fa.rankOfScore(100).value_or(-1)),
                           ok});
    }

    // 8. K = 1
    {
        std::vector<int> scores = {45, 12, 89, 34};
        FrequencyArray fa;
        fa.init(scores);
        bool ok = SortingApproach::kthSmallest(scores, 1) == 12 &&
                  HeapApproach::kthSmallest(scores, 1) == 12 && fa.kthSmallest(1) == 12 &&
                  SortingApproach::kthLargest(scores, 1) == 89 &&
                  HeapApproach::kthLargest(scores, 1) == 89 && fa.kthLargest(1) == 89;
        results.push_back({"08. K = 1", "kthSmall(1)=12, kthLarge(1)=89",
                           "kthSmall=" + std::to_string(fa.kthSmallest(1).value_or(-1)) +
                               ", kthLarge=" + std::to_string(fa.kthLargest(1).value_or(-1)),
                           ok});
    }

    // 9. K = n
    {
        std::vector<int> scores = {45, 12, 89, 34};
        std::size_t n = scores.size();
        FrequencyArray fa;
        fa.init(scores);
        bool ok = SortingApproach::kthSmallest(scores, n) == 89 &&
                  HeapApproach::kthSmallest(scores, n) == 89 && fa.kthSmallest(n) == 89 &&
                  SortingApproach::kthLargest(scores, n) == 12 &&
                  HeapApproach::kthLargest(scores, n) == 12 && fa.kthLargest(n) == 12;
        results.push_back({"09. K = n", "kthSmall(4)=89, kthLarge(4)=12",
                           "kthSmall=" + std::to_string(fa.kthSmallest(n).value_or(-1)) +
                               ", kthLarge=" + std::to_string(fa.kthLargest(n).value_or(-1)),
                           ok});
    }

    // 10. Invalid k (k=0 and k>n)
    {
        std::vector<int> scores = {10, 20, 30};
        FrequencyArray fa;
        fa.init(scores);
        bool ok = !SortingApproach::kthSmallest(scores, 0).has_value() &&
                  !HeapApproach::kthSmallest(scores, 0).has_value() &&
                  !fa.kthSmallest(0).has_value() &&
                  !SortingApproach::kthLargest(scores, 4).has_value() &&
                  !HeapApproach::kthLargest(scores, 4).has_value() &&
                  !fa.kthLargest(4).has_value() &&
                  SortingApproach::topK(scores, 4).empty() &&
                  HeapApproach::topK(scores, 4).empty() && fa.topK(4).empty();
        results.push_back({"10. Invalid k (k=0, k>n)", "All engines return empty/nullopt",
                           ok ? "All out-of-range k rejected" : "Guard failed", ok});
    }

    // 11. Adding a student
    {
        Scoreboard sb;
        std::string msg;
        bool ok = sb.addStudent("S1", "Alice", 85, msg) &&
                  sb.addStudent("S2", "Bob", 92, msg) &&
                  sb.size() == 2 && sb.rankOfScore(92) == 1 && sb.rankOfScore(85) == 2 &&
                  sb.kthLargest(1) == 92;
        results.push_back({"11. Adding a student", "size=2, rank(92)=1, rank(85)=2",
                           "size=" + std::to_string(sb.size()) + ", rank(85)=" +
                               std::to_string(sb.rankOfScore(85).value_or(-1)),
                           ok});
    }

    // 12. Removing a student
    {
        Scoreboard sb;
        std::string msg;
        sb.addStudent("S1", "Alice", 95, msg);
        sb.addStudent("S2", "Bob", 85, msg);
        bool removed = sb.removeStudent("S1", msg);
        bool missing = !sb.removeStudent("S99", msg);
        bool ok = removed && missing && sb.size() == 1 && sb.rankOfScore(85) == 1 &&
                  sb.kthLargest(1) == 85;
        results.push_back({"12. Removing a student", "size=1, S2 promoted to rank 1",
                           "size=" + std::to_string(sb.size()) + ", rank(85)=" +
                               std::to_string(sb.rankOfScore(85).value_or(-1)),
                           ok});
    }

    // 13. Updating a score (+ CSV round-trip)
    {
        Scoreboard sb;
        std::string msg;
        sb.addStudent("S1", "Alice", 95, msg);
        sb.addStudent("S2", "Bob", 80, msg);
        sb.addStudent("S3", "Carol", 90, msg);
        bool upd = sb.updateScore("S2", 99, msg);
        bool ok = upd && sb.rankOfScore(99) == 1 && sb.rankOfScore(95) == 2 &&
                  sb.kthSmallest(1) == 90 && sb.kthLargest(1) == 99;

        std::string tmpCsv = "/tmp/sblab_test.csv";
        ok = ok && sb.exportCSV(tmpCsv);
        Scoreboard sb2;
        ok = ok && sb2.importCSV(tmpCsv, msg) && sb2.size() == 3 && sb2.rankOfScore(99) == 1;
        std::remove(tmpCsv.c_str());

        results.push_back({"13. Updating a score & CSV", "S2->99 becomes rank 1; CSV preserved",
                           "rank(99)=" + std::to_string(sb.rankOfScore(99).value_or(-1)) +
                               ", kthSmall(1)=" + std::to_string(sb.kthSmallest(1).value_or(-1)),
                           ok});
    }

    // 14. Invalid score (<0 or >100)
    {
        Scoreboard sb;
        std::string msg;
        sb.addStudent("S1", "Alice", 80, msg);
        bool ok = !sb.addStudent("S2", "Neg", -1, msg) &&
                  !sb.addStudent("S3", "High", 101, msg) &&
                  !sb.updateScore("S1", 150, msg) &&
                  sb.size() == 1 && sb.findById("S1")->score == 80;
        results.push_back({"14. Invalid score (<0, >100)", "Reject -1, 101, 150; keep size=1",
                           ok ? "All invalid scores rejected" : "Invalid score accepted", ok});
    }

    // 15. Duplicate student ID (and empty name/ID)
    {
        Scoreboard sb;
        std::string msg;
        sb.addStudent("S1", "Alice", 80, msg);
        bool ok = !sb.addStudent("S1", "Bob", 90, msg) &&
                  !sb.addStudent("", "EmptyId", 70, msg) &&
                  !sb.addStudent("S2", "   ", 70, msg) &&
                  sb.size() == 1;
        results.push_back({"15. Duplicate student ID", "Reject duplicate ID & empty fields",
                           ok ? "Duplicate ID & blanks rejected" : "Validation failed", ok});
    }

    // 16. Randomly generated student records (differential comparison)
    {
        std::mt19937 rng(65);
        std::uniform_int_distribution<int> scoreDist(MIN_SCORE, MAX_SCORE);
        std::uniform_int_distribution<int> opDist(0, 99);

        Scoreboard sb;
        std::string msg;
        for (int i = 1; i <= 40; ++i) {
            sb.addStudent("R" + std::to_string(i), "Student_" + std::to_string(i),
                          scoreDist(rng), msg);
        }

        int nextId = 41;
        bool ok = true;
        for (int step = 0; step < 150; ++step) {
            int op = opDist(rng);
            if (op < 25 || sb.empty()) {
                sb.addStudent("R" + std::to_string(nextId++), "Random", scoreDist(rng), msg);
            } else if (op < 45 && sb.size() > 1) {
                std::size_t idx = static_cast<std::size_t>(rng() % sb.size());
                std::string id = sb.students()[idx].id;
                sb.removeStudent(id, msg);
            } else if (op < 75) {
                std::size_t idx = static_cast<std::size_t>(rng() % sb.size());
                std::string id = sb.students()[idx].id;
                sb.updateScore(id, scoreDist(rng), msg);
            } else {
                if (!verifyEnginesMatch(sb.scores(), sb.frequencyArray(), err)) {
                    ok = false;
                    break;
                }
            }
        }
        ok = ok && verifyEnginesMatch(sb.scores(), sb.frequencyArray(), err);
        results.push_back({"16. Random records (150 ops)", "All 3 engines match Sorting baseline",
                           ok ? "150 random ops matched baseline" : err, ok});
    }

    return results;
}

} // namespace TestSuite

} // namespace sblab

#endif // SCOREBOARDLAB_TEST_CASES_H
