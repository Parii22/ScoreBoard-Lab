# Viva Preparation Guide — ScoreBoard Lab (Case Study 65)

## 1. DSA Concepts Used in This Project

1. **Arrays & Vectors (`std::vector<Student>`, `std::array<int, 101>`):**
   - `std::vector<Student>` stores dynamic student records in contiguous memory.
   - `std::array<int, 101>` acts as a direct-address frequency table for scores `0..100`.
2. **Sorting & Searching (`std::sort`, custom comparators, `std::upper_bound`):**
   - `std::sort` uses **Introsort** (starts with Quicksort, switches to Heapsort if recursion depth exceeds $2 \log_2 n$, and uses Insertion Sort for tiny partitions) guaranteeing $O(n \log n)$ worst-case time.
   - `std::upper_bound` performs binary search on the sorted scores to count how many students scored strictly higher than a target score.
3. **Heaps & Priority Queues (`std::priority_queue`):**
   - Binary Max-Heap keeps the largest element at `top()`; Binary Min-Heap (`std::greater<int>`) keeps the smallest element at `top()`.
   - Bounded heap trick: keeping a Min-Heap of capacity $k$ gives the $k$ largest scores in $O(n \log k)$ time and $O(k)$ memory.
4. **Frequency Counting & Prefix Accumulation:**
   - Traversing `frequency[0..100]` with a running cumulative sum finds $k$-th smallest/largest in $O(M)$ ($M = 101$) and Competition rank in $O(M)$.

---

## 2. Important Functions in the Source Code

- `Scoreboard::addStudent / removeStudent / updateScore` ([Scoreboard.h](file:///Users/parii/dsa%20major%20p/ScoreBoardLab/Scoreboard.h)) — Validates unique IDs, non-empty names, and `[0..100]` scores; keeps `students_` and `FrequencyArray` synchronized.
- `Scoreboard::importCSV / exportCSV` ([Scoreboard.h](file:///Users/parii/dsa%20major%20p/ScoreBoardLab/Scoreboard.h)) — Loads external student datasets at runtime without hardcoding data.
- `SortingApproach::kthSmallest / kthLargest / topK / rankOfScore / buildLeaderboard` ([SortingApproach.h](file:///Users/parii/dsa%20major%20p/ScoreBoardLab/SortingApproach.h)) — Correctness baseline and leaderboard tie handler.
- `HeapApproach::kthSmallest / kthLargest / topK` ([HeapApproach.h](file:///Users/parii/dsa%20major%20p/ScoreBoardLab/HeapApproach.h)) — Bounded Max-Heap and Min-Heap implementations.
- `FrequencyArray::addScore / removeScore / updateScore / kthSmallest / kthLargest / rankOfScore` ([FrequencyArray.h](file:///Users/parii/dsa%20major%20p/ScoreBoardLab/FrequencyArray.h)) — $O(1)$ frequency updates and $O(101)$ queries.
- `TestSuite::runAll` ([TestCases.h](file:///Users/parii/dsa%20major%20p/ScoreBoardLab/TestCases.h)) — Runs all 16 automated tests comparing all three engines.
- `BenchmarkRunner::runSuite` ([Benchmark.h](file:///Users/parii/dsa%20major%20p/ScoreBoardLab/Benchmark.h)) — Uses `std::chrono::steady_clock` over 5 repetitions to measure median query, update, and total runtimes.

---

## 3. Why Each Algorithm Was Chosen (and Why Alternatives Were Not)

- **Why Repeated Sorting?** Simplest baseline and guarantees exact reference outputs for differential testing.
- **Why Bounded Heap (`std::priority_queue`)?** Directly from Module III (Heaps & Priority Queues). Uses only $O(k)$ extra space for Top-$k$ instead of $O(n)$, avoiding a full sort.
- **Why Frequency Array?** Because scores are bounded integers `[0, 100]`, a 101-element array gives $O(1)$ score updates and $O(101)$ queries—much simpler to understand, debug, and defend than Fenwick Trees, Segment Trees, or AVL/Red-Black Trees.
- **Why NOT Fenwick Tree / AVL / Red-Black Tree / Linked Lists / Graphs?**
  - Fenwick Trees and Segment Trees only pay off when the score universe $M$ is huge ($10^5$–$10^9$); for $M = 101$, scanning 101 ints takes nanoseconds and avoids bitwise trees.
  - AVL/Red-Black Trees add complex pointer rotations that are unnecessary when scores are bounded `0..100`.
  - Linked lists and graphs do not fit 1D score order statistics.

---

## 4. Common External Viva Questions & Answers

1. **Q: How does Competition Ranking work on ties?**  
   **A:** Equal scores receive the same rank, and subsequent ranks skip the tied positions: $\text{rank}(x) = 1 + \text{count}(\text{scores} > x)$. For `[95, 90, 90, 85, 80]`, the ranks are `1, 2, 2, 4, 5`.
2. **Q: Why use a Min-Heap of size $k$ to find the Top-$k$ *largest* scores (instead of a Max-Heap)?**  
   **A:** The root of a size-$k$ Min-Heap holds the *smallest* of our current $k$ best scores (the cutoff threshold). Any incoming score smaller than the cutoff is ignored in $O(1)$, and any larger score replaces the root in $O(\log k)$, keeping space at $O(k)$ instead of $O(n)$.
3. **Q: Why can't a Heap find the rank of an arbitrary score efficiently?**  
   **A:** A heap only guarantees parent $\le$ child (or $\ge$ child), not ordering between siblings or across subtrees. Counting how many items are greater than $x$ forces either an $O(n)$ array scan or $O(n \log n)$ pops.
4. **Q: If `FrequencyArray::updateScore` is $O(1)$, why is `Scoreboard::updateScore` $O(n)$?**  
   **A:** Because `Scoreboard` stores students in a `std::vector<Student>`. Finding a student by `id` scans the vector linearly ($O(n)$) before updating `FrequencyArray` in $O(1)$.
5. **Q: What happens if a dataset has scores like `95.5` or `1000000`?**  
   **A:** Our current `FrequencyArray` rejects them because it assumes integer scores in `0..100`. To support unbounded scores, we would replace the fixed array with coordinate compression + Fenwick Tree or a balanced order-statistic BST.
6. **Q: How are duplicate scores handled in `kthSmallest`?**  
   **A:** Duplicates occupy separate positions in sorted order (`[70, 70, 80]` has `1st=70`, `2nd=70`, `3rd=80`). In `FrequencyArray`, adding `frequency[score]` adds all copies at that score until `cumulative >= k`.
7. **Q: How did you verify correctness without trusting one algorithm blindly?**  
   **A:** We used `SortingApproach` as our ground-truth oracle and ran 16 automated tests (boundary cases, duplicates, invalid inputs, and 150 randomized operations) verifying that `HeapApproach` and `FrequencyArray` match `SortingApproach` on every supported query.

---

## 5. Limitations

1. Scores are restricted to integers `0..100`.
2. Student ID lookup/removal in `std::vector<Student>` is $O(n)$ (can be upgraded to $O(1)$ with `std::unordered_map`).
3. Heap does not support arbitrary rank queries efficiently.
