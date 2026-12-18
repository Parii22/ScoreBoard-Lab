#include "Benchmark.h"
#include "FrequencyArray.h"
#include "HeapApproach.h"
#include "Scoreboard.h"
#include "SortingApproach.h"
#include "Student.h"
#include "TestCases.h"

#include <cctype>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace sblab;

namespace {

bool readInt(const std::string& prompt, int& out) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) return false;
    try {
        std::size_t pos = 0;
        out = std::stoi(line, &pos);
        while (pos < line.size() && std::isspace(static_cast<unsigned char>(line[pos]))) ++pos;
        return pos == line.size();
    } catch (...) {
        return false;
    }
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) return "";
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

void displayAllStudents(const Scoreboard& sb) {
    if (sb.empty()) {
        std::cout << "\n(Scoreboard is empty. Add a student [1] or import a CSV [12] first.)\n";
        return;
    }
    std::cout << "\n" << std::left << std::setw(10) << "ID"
              << std::setw(24) << "Name"
              << std::right << std::setw(8) << "Score" << "\n";
    std::cout << "------------------------------------------\n";
    for (const auto& s : sb.students()) {
        std::cout << std::left << std::setw(10) << s.id
                  << std::setw(24) << s.name
                  << std::right << std::setw(8) << s.score << "\n";
    }
}

void displayLeaderboard(const std::vector<RankedStudent>& board) {
    if (board.empty()) {
        std::cout << "\n(Scoreboard is empty. Add a student [1] or import a CSV [12] first.)\n";
        return;
    }
    std::cout << "\n" << std::right << std::setw(6) << "Rank" << "  "
              << std::left << std::setw(10) << "ID"
              << std::setw(24) << "Name"
              << std::right << std::setw(8) << "Score" << "\n";
    std::cout << "--------------------------------------------------\n";
    for (const auto& rs : board) {
        std::cout << std::right << std::setw(6) << rs.rank << "  "
                  << std::left << std::setw(10) << rs.student.id
                  << std::setw(24) << rs.student.name
                  << std::right << std::setw(8) << rs.student.score << "\n";
    }
}

bool runTestsConsole() {
    std::cout << "\n=== SCOREBOARD LAB - CORRECTNESS TEST SUITE ===\n";
    auto results = TestSuite::runAll();
    int passed = 0;
    std::cout << std::left << std::setw(32) << "Test Case"
              << std::setw(7) << "Result"
              << std::setw(39) << "Expected"
              << "Actual\n";
    std::cout << "-----------------------------------------------------------------------------------------------------------\n";
    for (const auto& r : results) {
        if (r.passed) ++passed;
        std::cout << std::left << std::setw(32) << r.name
                  << std::setw(7) << (r.passed ? "PASS" : "FAIL")
                  << std::setw(39) << r.expected
                  << r.actual << "\n";
    }
    std::cout << "Summary: " << passed << "/" << results.size() << " tests passed.\n";
    return passed == static_cast<int>(results.size());
}

void compareApproaches(const Scoreboard& sb) {
    if (sb.empty()) {
        std::cout << "\nScoreboard is empty. Add or import students first.\n";
        return;
    }
    int kIn = 0;
    if (!readInt("Enter k (1.." + std::to_string(sb.size()) + "): ", kIn) ||
        kIn <= 0 || static_cast<std::size_t>(kIn) > sb.size()) {
        std::cout << "Invalid k. Must be between 1 and " << sb.size() << ".\n";
        return;
    }
    std::size_t k = static_cast<std::size_t>(kIn);

    int targetScore = 0;
    if (!readInt("Enter score (0..100) for rank comparison: ", targetScore) ||
        targetScore < MIN_SCORE || targetScore > MAX_SCORE) {
        std::cout << "Invalid score. Must be between 0 and 100.\n";
        return;
    }

    std::vector<int> scores = sb.scores();
    using clock = std::chrono::steady_clock;

    auto t0 = clock::now();
    auto sSmall = SortingApproach::kthSmallest(scores, k);
    auto sLarge = SortingApproach::kthLargest(scores, k);
    auto sTop = SortingApproach::topK(scores, k);
    auto sRank = SortingApproach::rankOfScore(scores, targetScore);
    auto t1 = clock::now();

    auto t2 = clock::now();
    auto hSmall = HeapApproach::kthSmallest(scores, k);
    auto hLarge = HeapApproach::kthLargest(scores, k);
    auto hTop = HeapApproach::topK(scores, k);
    auto t3 = clock::now();

    auto t4 = clock::now();
    auto fSmall = sb.frequencyArray().kthSmallest(k);
    auto fLarge = sb.frequencyArray().kthLargest(k);
    auto fTop = sb.frequencyArray().topK(k);
    auto fRank = sb.frequencyArray().rankOfScore(targetScore);
    auto t5 = clock::now();

    auto us = [](clock::time_point a, clock::time_point b) {
        return std::chrono::duration<double, std::micro>(b - a).count();
    };

    std::cout << "\nComparison on n=" << scores.size() << " (Competition Ranking):\n";
    std::cout << std::left << std::setw(20) << "Approach"
              << std::right << std::setw(10) << "kthSmall"
              << std::setw(10) << "kthLarge"
              << std::setw(10) << "Top-1"
              << std::setw(10) << "Rank"
              << std::setw(12) << "Time(us)" << "\n";
    std::cout << "------------------------------------------------------------------------\n";
    std::cout << std::fixed << std::setprecision(2);

    std::cout << std::left << std::setw(20) << "1. Repeated Sorting"
              << std::right << std::setw(10) << sSmall.value_or(-1)
              << std::setw(10) << sLarge.value_or(-1)
              << std::setw(10) << (sTop.empty() ? -1 : sTop[0])
              << std::setw(10) << sRank.value_or(-1)
              << std::setw(12) << us(t0, t1) << "\n";

    std::cout << std::left << std::setw(20) << "2. Heap (PQ)"
              << std::right << std::setw(10) << hSmall.value_or(-1)
              << std::setw(10) << hLarge.value_or(-1)
              << std::setw(10) << (hTop.empty() ? -1 : hTop[0])
              << std::setw(10) << "N/A*"
              << std::setw(12) << us(t2, t3) << "\n";

    std::cout << std::left << std::setw(20) << "3. Frequency Array"
              << std::right << std::setw(10) << fSmall.value_or(-1)
              << std::setw(10) << fLarge.value_or(-1)
              << std::setw(10) << (fTop.empty() ? -1 : fTop[0])
              << std::setw(10) << fRank.value_or(-1)
              << std::setw(12) << us(t4, t5) << "\n";

    std::cout << "*Heap only preserves parent-child partial order, so arbitrary rank queries require O(n) scan.\n";
}

void runBenchmarksConsole() {
    if (!runTestsConsole()) {
        std::cout << "Tests failed; aborting benchmark.\n";
        return;
    }

    std::cout << "\nRunning benchmarks (N = 100, 1000, 10000, 100000 | 50 queries + 50 updates | 5 reps)...\n";
    auto rows = BenchmarkRunner::runSuite({100, 1000, 10000, 100000}, 50, 50, 5, 65);

    std::cout << "\n" << std::left << std::setw(16) << "Algorithm"
              << std::right << std::setw(9) << "N"
              << std::setw(9) << "Queries"
              << std::setw(12) << "Query(ms)"
              << std::setw(12) << "Update(ms)"
              << std::setw(12) << "Total(ms)"
              << "  " << std::left << "Note\n";
    std::cout << "-------------------------------------------------------------------------------------------------------\n";
    std::cout << std::fixed << std::setprecision(4);
    for (const auto& r : rows) {
        std::cout << std::left << std::setw(16) << r.algorithm
                  << std::right << std::setw(9) << r.datasetSize
                  << std::setw(9) << r.queriesExecuted
                  << std::setw(12) << r.medianQueryMs
                  << std::setw(12) << r.medianUpdateMs
                  << std::setw(12) << r.medianTotalMs
                  << "  " << std::left << r.note << "\n";
    }
    std::cout << "\nNote: Sorting and FrequencyArray run all 50 queries including rankOfScore.\n"
              << "Heap skips rankOfScore because heaps do not support efficient arbitrary rank queries.\n";

    if (BenchmarkRunner::exportCSV("results/benchmark_results.csv", rows)) {
        std::cout << "Exported benchmark results to results/benchmark_results.csv\n";
    } else {
        std::cout << "Failed to write results/benchmark_results.csv\n";
    }
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc > 1) {
        std::string flag = argv[1];
        if (flag == "--test") {
            return runTestsConsole() ? 0 : 1;
        }
        if (flag == "--benchmark") {
            runBenchmarksConsole();
            return 0;
        }
    }

    Scoreboard sb;
    while (true) {
        std::cout << "\n========================================\n"
                  << "SCOREBOARD LAB (CASE STUDY 65)\n"
                  << "Students: " << sb.size() << " | Competition Ranking\n"
                  << "========================================\n"
                  << " 1. Add student\n"
                  << " 2. Remove student\n"
                  << " 3. Update student score\n"
                  << " 4. Search student by ID\n"
                  << " 5. Display all students\n"
                  << " 6. Display leaderboard\n"
                  << " 7. Find k-th smallest score\n"
                  << " 8. Find k-th largest score\n"
                  << " 9. Find top-k students\n"
                  << "10. Find rank of a score\n"
                  << "11. Compare all three approaches\n"
                  << "12. Import students from CSV\n"
                  << "13. Export students to CSV\n"
                  << "14. Run correctness tests\n"
                  << "15. Run benchmarks\n"
                  << " 0. Exit\n";

        int ch = -1;
        if (!readInt("\nChoice: ", ch)) {
            if (std::cin.eof()) break;
            std::cout << "Please enter a valid menu number.\n";
            continue;
        }
        if (ch == 0) break;

        std::string msg;
        switch (ch) {
            case 1: {
                std::string id = readLine("Student ID: ");
                std::string name = readLine("Student Name: ");
                int score = -1;
                if (!readInt("Score (0..100): ", score)) {
                    std::cout << "Invalid integer score.\n";
                    break;
                }
                sb.addStudent(id, name, score, msg);
                std::cout << msg << "\n";
                break;
            }
            case 2: {
                std::string id = readLine("Student ID to remove: ");
                sb.removeStudent(id, msg);
                std::cout << msg << "\n";
                break;
            }
            case 3: {
                std::string id = readLine("Student ID to update: ");
                int newScore = -1;
                if (!readInt("New Score (0..100): ", newScore)) {
                    std::cout << "Invalid integer score.\n";
                    break;
                }
                sb.updateScore(id, newScore, msg);
                std::cout << msg << "\n";
                break;
            }
            case 4: {
                std::string id = readLine("Search Student ID: ");
                const Student* st = sb.findById(id);
                if (!st) {
                    std::cout << "Student ID not found.\n";
                } else {
                    int rank = sb.rankOfScore(st->score).value_or(0);
                    std::cout << "ID: " << st->id << " | Name: " << st->name
                              << " | Score: " << st->score << " | Rank: " << rank << "\n";
                }
                break;
            }
            case 5:
                displayAllStudents(sb);
                break;
            case 6:
                displayLeaderboard(sb.leaderboard());
                break;
            case 7: {
                if (sb.empty()) {
                    std::cout << "Scoreboard is empty.\n";
                    break;
                }
                int k = 0;
                if (!readInt("Enter k (1.." + std::to_string(sb.size()) + "): ", k) ||
                    k <= 0 || static_cast<std::size_t>(k) > sb.size()) {
                    std::cout << "Invalid k. Must be between 1 and " << sb.size() << ".\n";
                    break;
                }
                auto ans = sb.kthSmallest(static_cast<std::size_t>(k));
                std::cout << k << "-th smallest score = " << ans.value_or(-1) << "\n";
                break;
            }
            case 8: {
                if (sb.empty()) {
                    std::cout << "Scoreboard is empty.\n";
                    break;
                }
                int k = 0;
                if (!readInt("Enter k (1.." + std::to_string(sb.size()) + "): ", k) ||
                    k <= 0 || static_cast<std::size_t>(k) > sb.size()) {
                    std::cout << "Invalid k. Must be between 1 and " << sb.size() << ".\n";
                    break;
                }
                auto ans = sb.kthLargest(static_cast<std::size_t>(k));
                std::cout << k << "-th largest score = " << ans.value_or(-1) << "\n";
                break;
            }
            case 9: {
                if (sb.empty()) {
                    std::cout << "Scoreboard is empty.\n";
                    break;
                }
                int k = 0;
                if (!readInt("Enter k (1.." + std::to_string(sb.size()) + "): ", k) ||
                    k <= 0 || static_cast<std::size_t>(k) > sb.size()) {
                    std::cout << "Invalid k. Must be between 1 and " << sb.size() << ".\n";
                    break;
                }
                displayLeaderboard(sb.topKStudents(static_cast<std::size_t>(k)));
                break;
            }
            case 10: {
                if (sb.empty()) {
                    std::cout << "Scoreboard is empty.\n";
                    break;
                }
                int score = -1;
                if (!readInt("Enter score (0..100): ", score) ||
                    score < MIN_SCORE || score > MAX_SCORE) {
                    std::cout << "Invalid score. Must be between 0 and 100.\n";
                    break;
                }
                std::cout << "Competition Rank of score " << score << " = "
                          << sb.rankOfScore(score).value_or(-1) << "\n";
                break;
            }
            case 11:
                compareApproaches(sb);
                break;
            case 12: {
                std::string path = readLine("CSV path (e.g. data/sample_students.csv): ");
                sb.importCSV(path, msg);
                std::cout << msg << "\n";
                break;
            }
            case 13: {
                std::string path = readLine("Export CSV path (e.g. results/students.csv): ");
                std::cout << (sb.exportCSV(path) ? "Exported successfully.\n"
                                                 : "Failed to export CSV.\n");
                break;
            }
            case 14:
                runTestsConsole();
                break;
            case 15:
                runBenchmarksConsole();
                break;
            default:
                std::cout << "Invalid choice. Select 0-15.\n";
                break;
        }
    }
    return 0;
}
