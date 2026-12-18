# ScoreBoard Lab — Algorithm Design Document

**Case Study No. 65:** Order Statistics in a Live Scoreboard  
**Language:** C++17 (`g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic`)

---

## 1. Problem Definition

Maintain a dynamic scoreboard of student records `(id, name, score)` where each score is an integer in `[0, 100]`. Support runtime additions, removals, score updates, full student listing, sorted leaderboard display, $k$-th smallest score, $k$-th largest score, top-$k$ students, Competition rank lookup, and CSV import/export.

---

## 2. Input & Output Specification

- **Inputs:**
  - `Student ID` (`std::string`): Non-empty unique identifier.
  - `Student Name` (`std::string`): Non-empty student name.
  - `Score` (`int`): Integer constrained to `0 <= score <= 100`.
  - `k` (`std::size_t`): 1-based query parameter with `1 <= k <= n`, where `n` is the number of students.
  - `CSV File`: Header `id,name,score` followed by one student record per line.
- **Outputs:**
  - Order-statistic values (`k`-th smallest, `k`-th largest, top-`k` students, Competition rank).
  - Clear validation errors when `n == 0`, `k < 1`, `k > n`, `score < 0`, `score > 100`, duplicate ID, missing ID, or blank fields.
  - Benchmark summary table and CSV export (`results/benchmark_results.csv`).

---

## 3. Assumptions, Constraints & Tie-Handling Rules

1. Integer scores are bounded in `[0, 100]` ($M = 101$ possible values).
2. Student IDs are unique across the scoreboard.
3. Duplicate scores are allowed; $k$-th smallest and $k$-th largest treat duplicate scores as separate positions in sorted order.
4. **Competition Ranking Only:**
   $$\text{rank}(x) = 1 + |\{\text{students with score} > x\}|$$
   *Worked Example:* For scores `[95, 90, 90, 85, 80]`:
   - `95` -> `1 + 0 = 1`
   - `90` -> `1 + 1 = 2` (both tied students get rank `2`)
   - `85` -> `1 + 3 = 4` (skips rank `3` because two students tied at `2`)
   - `80` -> `1 + 4 = 5`

---

## 4. Algorithms, Pseudocode, Explanations & Worked Examples

### Approach 1: Repeated Sorting (`SortingApproach.h`)
- **Algorithm:** Copies `scores` into a temporary `std::vector<int>` and calls `std::sort()` (Introsort: a hybrid of Quicksort, Heapsort, and Insertion Sort).
- **Pseudocode:**
  ```text
  KTH_SMALLEST(scores, k):  copy <- scores; sort(copy); return copy[k - 1]
  KTH_LARGEST(scores, k):   copy <- scores; sort(copy); return copy[n - k]
  TOP_K(scores, k):         copy <- scores; sort_descending(copy); return copy[0..k-1]
  RANK(scores, target):     copy <- scores; sort(copy); return 1 + (copy.end() - upper_bound(copy, target))
  ```
- **Worked Example (`[90, 70, 90, 85, 80]`, `k = 3`, `target = 85`):**
  1. Sort ascending -> `[70, 80, 85, 90, 90]`.
  2. `kthSmallest(3)` = `copy[2] = 85`; `kthLargest(3)` = `copy[5 - 3] = 85`.
  3. `upper_bound(85)` points to first `90` (index `3`); `5 - 3 = 2` scores strictly greater -> `rank = 1 + 2 = 3`.
- **Why expensive:** Sorting takes $O(n \log n)$ on every query, even if only one score changed. Used as the correctness baseline.

### Approach 2: Bounded Heap / Priority Queue (`HeapApproach.h`)
- **Algorithm:** Uses `std::priority_queue` (binary heap).
  - For **`kthSmallest(k)`**: maintains a **Max-Heap of size $k$** holding the $k$ smallest scores seen so far; its root is the largest of those $k$ (the $k$-th smallest overall).
  - For **`kthLargest(k)` and `topK(k)`**: maintains a **Min-Heap of size $k$** holding the $k$ largest scores seen so far; its root is the smallest of those $k$ (the $k$-th largest overall). Whenever a new score exceeds `minHeap.top()`, we pop the root and push the new score.
- **Pseudocode (`topK` / `kthLargest`):**
  ```text
  TOP_K(scores, k):
      minHeap <- empty min-priority_queue
      for s in scores:
          if |minHeap| < k: minHeap.push(s)
          else if s > minHeap.top(): minHeap.pop(); minHeap.push(s)
      // kthLargest returns minHeap.top(); topK pops k items and reverses
  ```
- **Worked Example (`[70, 95, 80, 90, 85]`, `k = 2`):**
  - Push `70`, `95` -> Min-Heap `{70, 95}` (root `70`).
  - `80 > 70` -> pop `70`, push `80` -> `{80, 95}` (root `80`).
  - `90 > 80` -> pop `80`, push `90` -> `{90, 95}` (root `90`).
  - `85 <= 90` -> ignored. Result: `kthLargest(2) = 90`, `topK(2) = [95, 90]`.
- **Rank Limitation:** A binary heap enforces only parent-child partial order, never full sorted order across sibling branches. Finding the rank of an arbitrary score $x$ requires $O(n)$ scanning or $O(n \log n)$ draining.

### Approach 3: Frequency Array (`FrequencyArray.h`)
- **Algorithm:** Uses a fixed array `frequency[0..100]` ($M = 101$ integer buckets). Each index stores the count of students with that score.
- **Pseudocode:**
  ```text
  ADD_SCORE(s):          frequency[s] <- frequency[s] + 1; totalCount <- totalCount + 1
  REMOVE_SCORE(s):       frequency[s] <- frequency[s] - 1; totalCount <- totalCount - 1
  KTH_SMALLEST(k):
      cum <- 0
      for s = 0 to 100:
          cum <- cum + frequency[s]
          if cum >= k: return s
  KTH_LARGEST(k):
      cum <- 0
      for s = 100 down to 0:
          cum <- cum + frequency[s]
          if cum >= k: return s
  RANK(target):
      higher <- 0
      for s = target + 1 to 100: higher <- higher + frequency[s]
      return 1 + higher
  ```
- **Worked Example (`[95, 90, 90, 85]`):** `frequency[85]=1`, `frequency[90]=2`, `frequency[95]=1`.
  - `kthSmallest(3)`: `s=85` (`cum=1`), `s=90` (`cum=3 >= 3`) -> returns `90`.
  - `rankOfScore(85)`: `frequency[90] + frequency[95] = 2 + 1 = 3` -> `rank = 1 + 3 = 4`.

---

## 5. Correctness Reasoning

1. **Sorting Baseline:** `std::sort` establishes total non-decreasing order $s_0 \le s_1 \le \dots \le s_{n-1}$, so index `k-1` is the $k$-th smallest, `n-k` is the $k$-th largest, and `std::upper_bound` locates the exact boundary strictly above `target`.
2. **Bounded Min-Heap Invariant:** After processing $i \ge k$ elements, `minHeap` contains the $k$ largest elements among the first $i$ items. Any new item $\le \text{minHeap.top()}$ cannot be in the global top-$k$, and any item $> \text{minHeap.top()}$ evicts the smallest of the current top-$k$, preserving the invariant by induction.
3. **Frequency Array Invariant:** Every `add`, `remove`, and `update` adjusts `frequency[score]` and `totalCount` atomically, so `sum(frequency[0..s])` is always the exact count of scores $\le s$, and `sum(frequency[target+1..100])` is the exact count strictly $> \text{target}$.

---

## 6. Time & Auxiliary-Space Complexity Analysis

Let $n$ = number of students, $M = 101$ possible scores (`0..100`), and $k$ = query size.

### A. Data-Structure Operations (Excluding Original Student Vector Storage)

| Operation | Repeated Sorting | Bounded Heap (PQ) | Frequency Array ($M = 101$) |
| :--- | :--- | :--- | :--- |
| `kthSmallest(k)` | $O(n \log n)$ | $O(n \log k)$ | $O(M)$ |
| `kthLargest(k)` | $O(n \log n)$ | $O(n \log k)$ | $O(M)$ |
| `topK(k)` | $O(n \log n)$ | $O(n \log k)$ | $O(M + k)$ |
| `rankOfScore(x)` | $O(n \log n)$ | Not supported ($O(n)$ scan) | $O(M)$ |
| Score frequency update | $O(1)$ (indexed) | $O(1)$ (indexed) | $O(1)$ |
| **Auxiliary Memory** | **$O(n)$** (sorted copy) | **$O(k)$** (bounded heap) | **$O(M)$** (101 integers) |

### B. Complete `Scoreboard` Operations (`Scoreboard.h`)

`Scoreboard` stores student records in `std::vector<Student>` (requiring $O(n)$ storage for the records themselves) alongside `FrequencyArray`:
- **`addStudent(id, name, score)`:** $O(n)$ linear scan to check duplicate ID + $O(1)$ amortized vector append + $O(1)$ frequency increment = **$O(n)$**.
- **`removeStudent(id)`:** $O(n)$ linear ID search + $O(n)$ `vector::erase` shift + $O(1)$ frequency decrement = **$O(n)$**.
- **`updateScore(id, newScore)`:** $O(n)$ linear ID search + $O(1)$ vector score write + $O(1)$ frequency update = **$O(n)$**. *(The frequency-array update alone is $O(1)$, while locating the student by ID in a vector is $O(n)$.)*
- **`leaderboard()`:** Copies and sorts `std::vector<Student>` descending by score = **$O(n \log n)$** time, **$O(n)$** auxiliary space.

---

## 7. Justification & Limitations

- **Why Frequency Array was chosen:** Because scores are strictly bounded integers `0..100` ($M = 101$), a simple array gives $O(1)$ updates and constant-time $O(101)$ queries without needing Fenwick Trees, Segment Trees, or Balanced BSTs.
- **Limitations:**
  1. Frequency Array only works cleanly for small bounded integer ranges; unbounded scores (e.g., floats or `0..10^9`) would require sorting, heaps, or balanced BSTs.
  2. Searching/removing/updating by student ID in `std::vector<Student>` is $O(n)$; pairing with `std::unordered_map` would make ID lookup $O(1)$ at the cost of extra hash-table complexity.
  3. Bounded Heap cannot answer arbitrary rank queries efficiently.
