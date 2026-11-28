# Interview Cheat Sheet (EPI · C/C++ · Systems)

## 0. Every problem, every time
1. Restate + ask: input size, duplicates, negatives, empty/null, in-place allowed?
2. Brute force out loud → state its O() → optimize.
3. Code. Then **dry-run on a 3-element example** + edge cases (0, 1, 2 elems).
4. State final time/space. Mention what you'd test.

## 1. Pattern → trigger
| Trigger in problem                     | Reach for                          |
|----------------------------------------|------------------------------------|
| Sorted array / "find in O(log n)"      | Binary search (on index or answer) |
| Pair/triplet sum, palindrome, dedupe   | Two pointers                       |
| Contiguous subarray/substring, "k"     | Sliding window                     |
| Cycle, middle, k-th from end           | Fast/slow pointers                 |
| "Next greater", histogram, brackets    | Monotonic stack                    |
| Top-k, k-way merge, running median     | Heap (k-size / two heaps)          |
| Seen before? count? group?             | Hash map / set                     |
| All combos/perms/subsets               | Backtracking                       |
| Optimal + overlapping subproblems      | DP                                 |
| Local choice provably safe             | Greedy (prove by exchange arg.)    |
| Grid / dependencies / shortest path    | BFS / DFS / topo / Dijkstra        |
| Connectivity, merging groups           | Union-Find                         |

## 2. Linked lists
- **Dummy head** kills head-special-cases. `ListNode dummy{0, head}; ... return dummy.next;`
- **Pointer-to-pointer** (kernel style) — no dummy needed:
  ```c
  for (Node **pp = &head; *pp; ) { if (bad(*pp)) *pp = (*pp)->next; else pp = &(*pp)->next; }
  ```
- Reverse: `prev=NULL; while(cur){ nxt=cur->next; cur->next=prev; prev=cur; cur=nxt; }`
- Reverse sublist [s,f]: walk to node before s, then repeatedly move `cur->next` to front of sublist.
- Cycle: Floyd. Meet → reset one to head → step both by 1 → cycle start.
- Middle: slow/fast. K-th from end: advance lead k, then move both.
- Merge sorted: dummy + tail pointer. Intersection: len diff, or swap heads at end.
- **Kernel angle**: `list_head` intrusive lists, `container_of`, `list_for_each_entry_safe` for deletion while iterating, RCU lists.

## 3. Stacks & Queues
- Monotonic stack: pop while top violates order → O(n) amortized.
- Max-stack: store `(val, curMax)` pairs.
- Queue via 2 stacks: push to `in`; pop from `out`, refill only when empty → O(1) amortized.
- Circular buffer: `head`, `tail`, `count`; index `% cap`, or power-of-2 cap with `& (cap-1)`.
- **Kernel angle**: `kfifo`, lock-free SPSC ring buffer (memory barriers / `smp_load_acquire`).

## 4. Binary trees / BST
- Traversals: recursive in 3 lines; iterative inorder = stack + "go left till null".
- Height-balanced check: return height or -1 in one pass.
- LCA (binary tree): recurse, return node if found in both sides. BST: walk by value.
- BST validate: pass `(lo, hi)` bounds down, **not** compare with children only.
- k-th smallest in BST: inorder with counter. Successor: right-subtree min, else lowest ancestor where you went left.
- Level order: BFS with queue, process `q.size()` per level.
- Build from preorder+inorder: hashmap value→inorder index.
- **Kernel angle**: rbtree (`rb_node`, CFS scheduler, VMAs), maple tree, radix/xarray.

## 5. Heaps
- `std::priority_queue` = **max**-heap. Min: `std::greater<>`.
- Top-k largest: min-heap of size k → O(n log k).
- Merge k sorted: heap of (val, list idx) → O(n log k).
- Running median: max-heap (low half) + min-heap (high half), keep sizes within 1.
- Heapify is O(n), not O(n log n).

## 6. Searching
```c
int lo = 0, hi = n - 1;
while (lo <= hi) { int mid = lo + (hi - lo) / 2;   /* no overflow */
  if (a[mid] < t) lo = mid + 1; else if (a[mid] > t) hi = mid - 1; else return mid; }
```
- First occurrence: on match, record & `hi = mid - 1`.
- Rotated sorted: one half is always sorted — check which.
- **Binary search on answer**: "min capacity / max min-distance" → search value space with a feasibility check.
- C++: `std::lower_bound` (≥), `std::upper_bound` (>), `std::ranges::` versions.

## 7. Hash tables
- Two-sum, anagram groups (sorted key or count key), LRU = hashmap + doubly linked list.
- C++: `unordered_map` avg O(1), worst O(n); `reserve()` up front. Custom key → provide hash.
- Know: chaining vs open addressing, load factor, rehash cost, hash flooding.
- **Kernel angle**: `hlist_head` (one-pointer head), `hash_32()`, rhashtable.

## 8. Sorting
| Algo        | Avg       | Worst     | Space   | Stable |
|-------------|-----------|-----------|---------|--------|
| Quicksort   | n log n   | n²        | log n   | No     |
| Mergesort   | n log n   | n log n   | n       | Yes    |
| Heapsort    | n log n   | n log n   | 1       | No     |
| Insertion   | n²        | n²        | 1       | Yes (fast for small/nearly sorted) |
| Counting/Radix | n + k  | n + k     | n + k   | Yes    |
- `std::sort` = introsort (not stable). `std::stable_sort` = merge.
- Intervals: sort by start, then merge/sweep. Dutch flag: 3 pointers (lo, mid, hi).
- Kernel `sort()` is heapsort — no recursion, no extra memory, bounded stack.

## 9. Recursion & backtracking
```
void bt(state) { if (done) { record; return; }
  for (choice : choices) { make(choice); bt(next); undo(choice); } }
```
- Subsets 2ⁿ, permutations n!, combinations C(n,k). Skip dups: sort + `if (i>start && a[i]==a[i-1]) continue;`
- N-Queens: track cols, diag `r-c`, anti-diag `r+c`.
- **Systems angle**: kernel stack is 8–16 KB — avoid deep recursion; convert to iteration.

## 10. Dynamic programming
- Steps: define state → recurrence → base case → order → optimize space.
- Top-down (memo) to get it right; bottom-up to impress.
- Classics: fib/stairs, coin change (min & ways), knapsack 0/1 (iterate capacity **backwards** for 1D), LIS (O(n log n) with `lower_bound`), LCS / edit distance (2D grid), max subarray (Kadane), grid paths.
- 2D → 1D when row i only depends on row i-1.

## 11. Greedy
- Must justify: exchange argument or "stays ahead".
- Interval scheduling: sort by **end**. Min platforms/meeting rooms: sort starts & ends, sweep.
- Jump game: track furthest reach. Gas station: reset start when tank < 0.
- Huffman: min-heap merge two smallest.

## 12. Graphs
- Represent: adjacency list `vector<vector<int>>`.
- BFS → unweighted shortest path. DFS → components, cycle detection (3 colors for directed).
- Topo sort: Kahn (indegree + queue) — also detects cycles (output < V).
- Dijkstra: min-heap, non-negative weights, O((V+E) log V). Negative → Bellman-Ford.
- Union-Find: path compression + union by rank → ~O(1).
- Grid: dirs array `{{0,1},{1,0},{0,-1},{-1,0}}`, mark visited on **push**, not pop.
- **Kernel angle**: lock ordering = DAG; lockdep detects cycles in lock graph.

## 13. Complexity quick ref
| n ≤        | Target       |
|------------|--------------|
| 10–12      | n!, 2ⁿ·n     |
| 20–25      | 2ⁿ           |
| 500        | n³           |
| 10⁴        | n²           |
| 10⁶        | n log n      |
| 10⁸+       | n, log n     |

## 14. C/C++ gotchas they probe
- `mid = lo + (hi-lo)/2`. `size_t` underflow in `for (size_t i = n-1; i >= 0; --i)` → infinite loop.
- Signed overflow = UB; unsigned wraps.
- `vector` iterator invalidation on push_back; `erase` returns next iterator.
- Rule of 0/3/5; prefer `unique_ptr`; `std::move` doesn't move, it casts.
- `const` correctness, references vs pointers, `nullptr` not `NULL`.
- `volatile` ≠ atomic. Use `std::atomic` / `READ_ONCE`/`WRITE_ONCE` + barriers.
- C: `sizeof` on array param = pointer size. Free + null the pointer. Check `malloc`.

## 15. Systems/kernel rapid-fire (likely follow-ups)
- Process vs thread; context switch cost; `fork` + COW.
- Virtual memory, page tables, TLB, page fault types.
- Spinlock vs mutex (can't sleep in spinlock / interrupt context).
- Memory ordering: acquire/release; false sharing (cache line = 64B).
- Interrupt top half / bottom half (softirq, tasklet, workqueue).
- `container_of`, `likely/unlikely`, `GFP_KERNEL` vs `GFP_ATOMIC`.
- Debug: `gdb`, `valgrind`, ASan/UBSan, `perf`, `ftrace`, `strace`, kdump/crash.
