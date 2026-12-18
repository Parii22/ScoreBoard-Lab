# ScoreBoard Lab — Case Study 65

**Title:** Order Statistics in a Live Scoreboard  
**Language:** C++17 (`g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic`)  
**Interface:** Interactive Terminal Application

---

## Overview

**ScoreBoard Lab** investigates three beginner-friendly C++17 data structures for maintaining a dynamic student scoreboard (scores `0..100`) and answering order-statistic queries under **Competition Ranking** (`95, 90, 90, 85 -> 1, 2, 2, 4`):

1. **Repeated Sorting** ([SortingApproach.h](file:///Users/parii/dsa%20major%20p/ScoreBoardLab/SortingApproach.h)) — Uses `std::sort()` and `std::upper_bound()` ($O(n \log n)$ per query). Correctness baseline.
2. **Bounded Heap / Priority Queue** ([HeapApproach.h](file:///Users/parii/dsa%20major%20p/ScoreBoardLab/HeapApproach.h)) — Uses `std::priority_queue` of size $k$ ($O(n \log k)$ time, $O(k)$ auxiliary space) for $k$-th smallest, $k$-th largest, and top-$k$.
3. **Frequency Array** ([FrequencyArray.h](file:///Users/parii/dsa%20major%20p/ScoreBoardLab/FrequencyArray.h)) — Uses a fixed-size array `frequency[0..100]` ($M = 101$ buckets) for $O(1)$ frequency updates and $O(M)$ queries and Competition rank.

---

## Project Structure

```text
ScoreBoardLab/
├── main.cpp                  # 16-option interactive menu + --test / --benchmark CLI
├── Student.h                 # Student & RankedStudent structs, score bounds [0..100]
├── Scoreboard.h              # Dynamic CRUD, validation, leaderboard, CSV import/export
├── SortingApproach.h         # Approach 1: Repeated std::sort baseline
├── HeapApproach.h            # Approach 2: Bounded Min/Max Heap (priority_queue)
├── FrequencyArray.h          # Approach 3: Bounded [0..100] frequency array
├── Benchmark.h               # steady_clock benchmarks (N=100..100,000) + CSV export
├── TestCases.h               # 16 automated correctness tests
├── Makefile                  # Build, test, and benchmark rules
├── README.md                 # Project overview and usage
├── VIVA_PREPARATION.md       # Viva concepts, code walkthrough, and Q&A
├── data/
│   └── sample_students.csv   # Sample CSV dataset
├── results/
│   ├── benchmark_results.csv # Measured benchmark results
│   └── graphs/               # Labelled PNG performance charts
└── docs/
    ├── algorithm_design.md   # Design spec, pseudocode, correctness & complexity
    ├── analytical_report.pdf # 6-page analytical report with embedded graphs
    └── presentation.pptx     # 4-slide PowerPoint presentation with hyperlinks
```

---

## Build & Run

```bash
cd ScoreBoardLab
make
./scoreboard_lab
```

Quick CLI commands:
- `./scoreboard_lab --test` — Run all 16 automated correctness tests
- `./scoreboard_lab --benchmark` — Run benchmarks and write `results/benchmark_results.csv`
