# Benchmark Analysis

**CCOM 4005 - Project 3: Music Chart History Tracker**  
Adrian G. Irizarry Delgado and Janiel A. Guzman Garcia

---

## 1. Raw results

### Setup

| | |
|---|---|
| Machine | Intel Core 5 210H, Windows |
| Compiler | g++ 16.2.0 (MinGW-W64 x86_64-ucrt-posix-seh) |
| Flags | `-std=c++11 -Wall -Wextra` (no `-O` flag, so g++ uses its default `-O0`: no optimization) |
| Runs | 3, back to back, on December 7, 2026 |

The tables below are copied from the program's output. The complete output of each run is in the appendix.

### Measurement 1 - exact lookup

100,000 lookups in each container, over 395 distinct keys.

| Run | std::map (s) | std::map (ns/lookup) | unordered_map (s) | unordered_map (ns/lookup) | Faster by | Checksums |
|---|---|---|---|---|---|---|`  
| 1 | 0.045949 | 459.5 | 0.011374 | 113.7 | 4.0x | match (19689275) |
| 2 | 0.049263 | 492.6 | 0.017399 | 174.0 | 2.8x | match (19689275) |
| 3 | 0.047293 | 472.9 | 0.010833 | 108.3 | 4.4x | match (19689275) |

### Measurement 2 - prefix query

10,000 repetitions per row. Times in seconds; the ratio is hash time / tree time.

| Prefix | Found | Run | Tree (s) | Hash (s) | Ratio | Agree? |
|---|---|---|---|---|---|---|
| A | 22 | 1 | 0.034186 | 0.328041 | 9.6x | yes |
|  |  | 2 | 0.069388 | 0.381032 | 5.5x | yes |
|  |  | 3 | 0.031469 | 0.324262 | 10.3x | yes |
| Des | 6 | 1 | 0.012347 | 0.183204 | 14.8x | yes |
|  |  | 2 | 0.012189 | 0.248349 | 20.4x | yes |
|  |  | 3 | 0.012563 | 0.194112 | 15.5x | yes |
| Mi | 8 | 1 | 0.013774 | 0.191851 | 13.9x | yes |
|  |  | 2 | 0.020697 | 0.346750 | 16.8x | yes |
|  |  | 3 | 0.012713 | 0.183829 | 14.5x | yes |
| Q | 10 | 1 | 0.019394 | 0.215680 | 11.1x | yes |
|  |  | 2 | 0.027922 | 0.258973 | 9.3x | yes |
|  |  | 3 | 0.018446 | 0.217195 | 11.8x | yes |
| Zz | 0 | 1 | 0.005691 | 0.166922 | 29.3x | yes |
|  |  | 2 | 0.005869 | 0.156335 | 26.6x | yes |
|  |  | 3 | 0.010906 | 0.206628 | 18.9x | yes |

### Measurement 3 - range query

10,000 repetitions per row, except the entire span (1,000). Times in seconds; the ratio is scan time / lower_bound time.

| Range | Weeks | Run | lower_bound (s) | Full scan (s) | Ratio | Agree? |
|---|---|---|---|---|---|---|
| one week | 1 | 1 | 0.002689 | 0.207459 | 77.2x | yes |
|  |  | 2 | 0.002802 | 0.145509 | 51.9x | yes |
|  |  | 3 | 0.002756 | 0.126972 | 46.1x | yes |
| one month | 5 | 1 | 0.011473 | 0.190084 | 16.6x | yes |
|  |  | 2 | 0.008743 | 0.142944 | 16.3x | yes |
|  |  | 3 | 0.004909 | 0.127992 | 26.1x | yes |
| one year | 52 | 1 | 0.014516 | 0.221300 | 15.2x | yes |
|  |  | 2 | 0.013839 | 0.131397 | 9.5x | yes |
|  |  | 3 | 0.014827 | 0.131506 | 8.9x | yes |
| five years | 261 | 1 | 0.092217 | 0.199791 | 2.2x | yes |
|  |  | 2 | 0.061403 | 0.180361 | 2.9x | yes |
|  |  | 3 | 0.057395 | 0.139792 | 2.4x | yes |
| entire span | 1357 | 1 | 0.028995 | 0.045081 | 1.6x | yes |
|  |  | 2 | 0.023257 | 0.020829 | 0.9x | yes |
|  |  | 3 | 0.024132 | 0.021352 | 0.9x | yes |

### How much the runs varied

The exact lookup results stayed consistent across all three runs, with unordered_map winning by 2.8x–4.4x, although run 2 was noisier, taking 174 ns compared with approximately 110 ns in runs 1 and 3. Prefix queries consistently favored std::map, while range queries favored lower_bound for smaller ranges. However, the entire-span result flipped: lower_bound won by 1.6x in run 1, but the full scan was slightly faster (0.9x ratio) in runs 2 and 3; this test also used 1,000 repetitions instead of 10,000.

---

## 2. The eight questions

### From the output

**1. Which container won measurement 1, and by how much? Explain the mechanism.**

std::unordered_map won measurement 1, being 2.8x to 4.4x faster than std::map. Its lookup takes average O(1) time because a hash function helps locate values directly. In comparison, std::map requires O(log n) comparisons, approximately 9 levels for 395 keys (log₂ 395 ≈ 8.6), with string comparisons at each level. The difference is only 3–4x because hashing also has a cost, since it must read both strings to calculate their hash values. The measured times were approximately 460–493 ns per lookup for the tree and 108–174 ns for the hash table.

**2. Which container won measurement 2? Explain why the loser had no better algorithm *available* to it.**

std::map won measurement 2 by 5.5x–20.4x because its keys are automatically sorted. It can use lower_bound to find the beginning of a matching prefix and then iterate through the results, giving approximately O(log n + k) complexity. The unordered_map has no better algorithm available because hashing scatters similar keys into unrelated buckets, meaning titles such as "Des" and "Despacito" cannot be located together. Therefore, it must examine all 395 keys, giving O(n) complexity, and sort the matching results afterward.

**3. In measurement 2, the prefix that matched zero songs ("Zz"): what happened to each container's time, and why is it the sharpest row?**

For std::map, the time dropped to approximately 0.006 seconds because lower_bound quickly determined that no matching keys existed, requiring only a search and one check. For unordered_map, the time remained relatively high at approximately 0.16–0.21 seconds because it still had to examine all 395 keys. Since there were zero matches, there was nothing to sort, meaning the hash table's time was essentially the cost of scanning every key. This is the sharpest row because there is no number of matches (k) to hide the difference between O(log n) and O(n).

**4. In measurement 3, the advantage shrinks as the range widens and nearly vanishes at the entire span. Why is that correct behavior and not a bug? What does it imply about *when* an ordered container is worth choosing?**

This is correct behavior because lower_bound is especially efficient when searching for a small range of values. In our results, it was approximately 46–77x faster for one week, but its advantage decreased as the range widened until it was approximately 1x for the entire span. The full scan always examines all 1,357 weeks, giving it O(n) complexity, while lower_bound takes O(log n + k), where k represents the number of matching weeks. When the range covers almost the entire collection, k approaches n, making both approaches effectively O(n). In the entire-span test, the results were practically a tie: lower_bound won by 1.6x in run 1, but lost slightly in runs 2 and 3. One possible reason is that traversing a map requires jumping between nodes in memory, while scanning a vector accesses contiguous memory. This shows that an ordered container is worth choosing when an application frequently needs small range queries, sorted data, or ordered traversal, rather than assuming it will always be faster.

**5. Measurements 1 and 2 use the same two containers, holding the same keys, in the same run, and reach opposite conclusions. Why is that not a contradiction? What does it say about how to choose a container?**

This is not a contradiction because the two measurements perform different operations. unordered_map wins exact lookups by approximately 3–4x because its average lookup complexity is O(1), while std::map has O(log n) lookup complexity. However, std::map wins prefix queries by approximately 5–29x because it maintains keys in sorted order and can efficiently find matching elements using lower_bound. This demonstrates that choosing a container should depend on the type of questions the application needs to answer rather than assuming one container is always faster.

### From the code

**6. `bench_range_query` calls `timeline.all_weeks()` once, before the timer starts. Why? What would change if it moved inside the loop, and which algorithm would that flatter? What does it mean that the measured gap is a *lower bound* on the true advantage?**

It calls all_weeks() before the timer to avoid including the cost of rebuilding the vector in the benchmark. Since allWeeks is only used by the full-scan algorithm, keeping it outside the timer gives the scan its list of weeks for free, which flatters the scan. If moved inside the loop, only the full scan would repeatedly rebuild the vector, making it slower and flattering lower_bound instead. Therefore, the measured gap is a lower bound on the true advantage of lower_bound, since the benchmark excludes an additional cost that the full scan would have in a real application.

**7. `bench_exact_lookup` adds every value it finds into `treeSum` and `hashSum` and prints them. Why? What could go wrong without it? What is the checksum's second job, and why must the two values match?**

The checksums ensure that the lookup results are actually used and that the compiler does not eliminate the lookup operations as unnecessary work. Although our program was compiled without optimization (-O0), a compiler using optimization flags such as -O2 could potentially eliminate unnecessary operations. The checksums also verify correctness by confirming that both containers return the same values. In all three runs, both checksums were 19,689,275, confirming that the results matched.

**8. In measurement 2, the hash-table version calls `sort` and the tree version does not. Why is that fair rather than a handicap on the hash table?**

It is fair because both containers must produce the same final result: the matching songs in sorted order. The std::map already maintains its elements in sorted order, while unordered_map does not. Therefore, the hash-table version must sort its results to provide equivalent functionality. This measures the actual cost of performing the same task with each container. The "Zz" results also show that sorting is not the main cost: even with zero matches and nothing to sort, the hash table still took 0.16–0.21 seconds because it had to examine every key.

---

## Appendix: complete output of the three runs

### Run 1

```
  ================================================================
   BENCHMARK  --  std::map versus std::unordered_map
  ================================================================

  Built two containers, 395 identical keys in each.
  SongKey provides operator< for the tree AND std::hash for
  the table, so the same key type works in both.

  MEASUREMENT 1 -- EXACT LOOKUP
  Two containers, one algorithm.
  Varies: the container.   Fixed: the keys, the operation.
  ------------------------------------------------------------
    container                  total (s)   per lookup (ns)
    std::map  (balanced BST)    0.045949            459.5
    std::unordered_map (hash)   0.011374            113.7
  ------------------------------------------------------------
    100000 lookups each, over 395 distinct keys.
    Faster container wins by    4.0x
    Checksums: tree 19689275, hash 19689275   (match, as they must)

  MEASUREMENT 2 -- PREFIX QUERY ("autocomplete")
  Two containers, one algorithm.
  Varies: the container.   Fixed: the keys, the question.
  ----------------------------------------------------------------
    prefix   found     tree (s)     hash (s)     ratio   agree?
    A           22     0.034186     0.328041      9.6x   yes
    Des          6     0.012347     0.183204     14.8x   yes
    Mi           8     0.013774     0.191851     13.9x   yes
    Q           10     0.019394     0.215680     11.1x   yes
    Zz           0     0.005691     0.166922     29.3x   yes
  ----------------------------------------------------------------
    10000 repetitions per row.
    The tree's cost tracks the number of matches.
    The hash table's cost does not -- it is the same every time.

  ================================================================
  Both containers hold the same 395 keys.
  Ask each for every song whose title starts with "G".

    std::map            ->  1 lower_bound, then 9 steps
    std::unordered_map  ->  395 comparisons, then a sort

  The tree answers the question.
  The hash table simulates an answer by examining everything.
  ================================================================

  For the record, it found:
    Gasolina                          Daddy Yankee
    Gata Sin Luna                     Ednita Nazario
    Gatúbela                          Karol G
    Ginza                             J Balvin
    Girl                              Myke Towers
    Gladiador                         Eladio Carrión
    Gloria al que vive                Alex Zurdo
    Guasa Guasa                       Tego Calderón
    Guerra Fría                       Arcángel

  MEASUREMENT 3 -- RANGE QUERY
  One container, two algorithms.
  Varies: the algorithm.   Fixed: the container, the data.
  --------------------------------------------------------------------
    range          weeks   lower_bound (s)   full scan (s)     ratio   agree?
    one week           1          0.002689        0.207459     77.2x   yes
    one month          5          0.011473        0.190084     16.6x   yes
    one year          52          0.014516        0.221300     15.2x   yes
    five years       261          0.092217        0.199791      2.2x   yes
    entire span     1357          0.028995        0.045081      1.6x   yes
  --------------------------------------------------------------------
    10000 repetitions per row (1000 for the entire span).
    Note what happens to the ratio as the range widens.

  Record these numbers. BENCHMARK_ANALYSIS asks you to explain
  them, and several of its questions are about the CODE rather
  than the output.
```

### Run 2

```
  ================================================================
   BENCHMARK  --  std::map versus std::unordered_map
  ================================================================

  Built two containers, 395 identical keys in each.
  SongKey provides operator< for the tree AND std::hash for
  the table, so the same key type works in both.

  MEASUREMENT 1 -- EXACT LOOKUP
  Two containers, one algorithm.
  Varies: the container.   Fixed: the keys, the operation.
  ------------------------------------------------------------
    container                  total (s)   per lookup (ns)
    std::map  (balanced BST)    0.049263            492.6
    std::unordered_map (hash)   0.017399            174.0
  ------------------------------------------------------------
    100000 lookups each, over 395 distinct keys.
    Faster container wins by    2.8x
    Checksums: tree 19689275, hash 19689275   (match, as they must)

  MEASUREMENT 2 -- PREFIX QUERY ("autocomplete")
  Two containers, one algorithm.
  Varies: the container.   Fixed: the keys, the question.
  ----------------------------------------------------------------
    prefix   found     tree (s)     hash (s)     ratio   agree?
    A           22     0.069388     0.381032      5.5x   yes
    Des          6     0.012189     0.248349     20.4x   yes
    Mi           8     0.020697     0.346750     16.8x   yes
    Q           10     0.027922     0.258973      9.3x   yes
    Zz           0     0.005869     0.156335     26.6x   yes
  ----------------------------------------------------------------
    10000 repetitions per row.
    The tree's cost tracks the number of matches.
    The hash table's cost does not -- it is the same every time.

  ================================================================
  Both containers hold the same 395 keys.
  Ask each for every song whose title starts with "G".

    std::map            ->  1 lower_bound, then 9 steps
    std::unordered_map  ->  395 comparisons, then a sort

  The tree answers the question.
  The hash table simulates an answer by examining everything.
  ================================================================

  For the record, it found:
    Gasolina                          Daddy Yankee
    Gata Sin Luna                     Ednita Nazario
    Gatúbela                          Karol G
    Ginza                             J Balvin
    Girl                              Myke Towers
    Gladiador                         Eladio Carrión
    Gloria al que vive                Alex Zurdo
    Guasa Guasa                       Tego Calderón
    Guerra Fría                       Arcángel

  MEASUREMENT 3 -- RANGE QUERY
  One container, two algorithms.
  Varies: the algorithm.   Fixed: the container, the data.
  --------------------------------------------------------------------
    range          weeks   lower_bound (s)   full scan (s)     ratio   agree?
    one week           1          0.002802        0.145509     51.9x   yes
    one month          5          0.008743        0.142944     16.3x   yes
    one year          52          0.013839        0.131397      9.5x   yes
    five years       261          0.061403        0.180361      2.9x   yes
    entire span     1357          0.023257        0.020829      0.9x   yes
  --------------------------------------------------------------------
    10000 repetitions per row (1000 for the entire span).
    Note what happens to the ratio as the range widens.

  Record these numbers. BENCHMARK_ANALYSIS asks you to explain
  them, and several of its questions are about the CODE rather
  than the output.
```

### Run 3

```
  ================================================================
   BENCHMARK  --  std::map versus std::unordered_map
  ================================================================

  Built two containers, 395 identical keys in each.
  SongKey provides operator< for the tree AND std::hash for
  the table, so the same key type works in both.

  MEASUREMENT 1 -- EXACT LOOKUP
  Two containers, one algorithm.
  Varies: the container.   Fixed: the keys, the operation.
  ------------------------------------------------------------
    container                  total (s)   per lookup (ns)
    std::map  (balanced BST)    0.047293            472.9
    std::unordered_map (hash)   0.010833            108.3
  ------------------------------------------------------------
    100000 lookups each, over 395 distinct keys.
    Faster container wins by    4.4x
    Checksums: tree 19689275, hash 19689275   (match, as they must)

  MEASUREMENT 2 -- PREFIX QUERY ("autocomplete")
  Two containers, one algorithm.
  Varies: the container.   Fixed: the keys, the question.
  ----------------------------------------------------------------
    prefix   found     tree (s)     hash (s)     ratio   agree?
    A           22     0.031469     0.324262     10.3x   yes
    Des          6     0.012563     0.194112     15.5x   yes
    Mi           8     0.012713     0.183829     14.5x   yes
    Q           10     0.018446     0.217195     11.8x   yes
    Zz           0     0.010906     0.206628     18.9x   yes
  ----------------------------------------------------------------
    10000 repetitions per row.
    The tree's cost tracks the number of matches.
    The hash table's cost does not -- it is the same every time.

  ================================================================
  Both containers hold the same 395 keys.
  Ask each for every song whose title starts with "G".

    std::map            ->  1 lower_bound, then 9 steps
    std::unordered_map  ->  395 comparisons, then a sort

  The tree answers the question.
  The hash table simulates an answer by examining everything.
  ================================================================

  For the record, it found:
    Gasolina                          Daddy Yankee
    Gata Sin Luna                     Ednita Nazario
    Gatúbela                          Karol G
    Ginza                             J Balvin
    Girl                              Myke Towers
    Gladiador                         Eladio Carrión
    Gloria al que vive                Alex Zurdo
    Guasa Guasa                       Tego Calderón
    Guerra Fría                       Arcángel

  MEASUREMENT 3 -- RANGE QUERY
  One container, two algorithms.
  Varies: the algorithm.   Fixed: the container, the data.
  --------------------------------------------------------------------
    range          weeks   lower_bound (s)   full scan (s)     ratio   agree?
    one week           1          0.002756        0.126972     46.1x   yes
    one month          5          0.004909        0.127992     26.1x   yes
    one year          52          0.014827        0.131506      8.9x   yes
    five years       261          0.057395        0.139792      2.4x   yes
    entire span     1357          0.024132        0.021352      0.9x   yes
  --------------------------------------------------------------------
    10000 repetitions per row (1000 for the entire span).
    Note what happens to the ratio as the range widens.

  Record these numbers. BENCHMARK_ANALYSIS asks you to explain
  them, and several of its questions are about the CODE rather
  than the output.
```
