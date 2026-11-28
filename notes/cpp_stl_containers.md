# C++ STL Containers — What They Really Are

The STL has about a dozen containers, but underneath they use only a few basic structures. Here they are grouped by what they really are.

## 1. Arrays: one contiguous block of memory

| Container | What it is | Notes |
|---|---|---|
| `std::array<T, N>` | **Fixed-size array** | Size fixed at compile time; lives wherever the object lives (often on the stack). |
| `std::vector<T>` | **Dynamic array** | Heap block that grows (roughly doubles) when full. The default choice. |
| `std::string` | **Dynamic array of chars** | Like a `vector<char>`, plus small-string optimization (short strings stored inside the object). |
| `std::inplace_vector<T, N>` (C++26) | **Fixed-capacity vector** | Grows up to N elements with no heap allocation. |
| `std::bitset<N>` | **Fixed array of bits** | N bits packed into machine words. |
| `std::vector<bool>` | **Dynamic array of bits** | Special case: packs 8 bools per byte (a known oddity). |

Indexing is O(1) and very fast, because elements sit next to each other in memory.

## 2. Chunked array

| Container | What it is | Notes |
|---|---|---|
| `std::deque<T>` | **Array of fixed-size blocks** plus an index of those blocks | O(1) push/pop at **both** ends; indexing is still O(1). |
| `std::hive<T>` (C++26) | **Blocks with skip markers** | Fast insert and erase anywhere; elements never move (pointers stay valid). |

## 3. Linked lists: nodes connected by pointers

| Container | What it is |
|---|---|
| `std::list<T>` | **Doubly linked list** (prev + next pointers) |
| `std::forward_list<T>` | **Singly linked list** (next pointer only), like the `ListNode` in the cycle problem |

Insert or erase is O(1) once you have the position, but there is no indexing and they're slow to walk through (nodes are scattered in memory).

## 4. Balanced binary search trees: sorted, O(log n)

| Container | What it stores |
|---|---|
| `std::set<K>` | unique keys, sorted |
| `std::multiset<K>` | keys, duplicates allowed |
| `std::map<K, V>` | unique key → value, sorted by key |
| `std::multimap<K, V>` | key → value, duplicate keys allowed |

In practice these are **red-black trees**. Keys are always sorted, so you get `lower_bound`, range queries, and in-order iteration.

## 5. Hash tables: unsorted, O(1) average

| Container | What it stores |
|---|---|
| `std::unordered_set<K>` | unique keys |
| `std::unordered_multiset<K>` | keys, duplicates allowed |
| `std::unordered_map<K, V>` | unique key → value (used in LeetCode 3020) |
| `std::unordered_multimap<K, V>` | key → value, duplicate keys allowed |

These are **buckets + linked nodes** (chaining): the key is hashed, `hash % bucket_count` picks a bucket, and the bucket holds a short list of nodes.

## 6. Sorted arrays used as maps/sets (C++23)

| Container | What it is |
|---|---|
| `std::flat_set` / `std::flat_multiset` | **Sorted vector** of keys |
| `std::flat_map` / `std::flat_multimap` | **Two sorted vectors** (keys, values) |

Lookup is O(log n) by binary search. They are very fast to read and iterate (contiguous memory), but inserting is O(n) because elements must shift.

## 7. Adaptors: a restricted interface on top of another container

| Adaptor | Behaviour | Default underlying container |
|---|---|---|
| `std::stack<T>` | **LIFO** (last in, first out) | `deque` |
| `std::queue<T>` | **FIFO** (first in, first out) | `deque` |
| `std::priority_queue<T>` | **Binary heap**: always gives the largest (or smallest) element | `vector` |

`priority_queue` is a heap stored inside a vector. The functions `std::make_heap`, `push_heap` and `pop_heap` do the same thing on any vector.

## 8. Views: they don't own memory, they look at someone else's

| Type | What it is |
|---|---|
| `std::span<T>` | Pointer + length over any contiguous array |
| `std::string_view` | Pointer + length over characters |
| `std::mdspan` (C++23) | Multi-dimensional view (like a matrix) over a flat array |

## Quick comparison

| Structure | Containers | Find | Insert | Sorted? | Contiguous? |
|---|---|---|---|---|---|
| Dynamic array | `vector`, `string` | O(n) (O(log n) if sorted) | O(1) at end | No | Yes |
| Chunked array | `deque` | O(n) | O(1) at both ends | No | Per block |
| Linked list | `list`, `forward_list` | O(n) | O(1) at a known position | No | No |
| Red-black tree | `set`, `map`, `multi*` | O(log n) | O(log n) | Yes | No |
| Hash table | `unordered_*` | **O(1) avg** | O(1) avg | No | No |
| Sorted vector | `flat_*` | O(log n) | O(n) | Yes | Yes |
| Binary heap | `priority_queue` | top only, O(1) | O(log n) | Partly | Yes |

## Which one to use

- **Default:** `vector`.
- **"How many times does X appear?" / "Have I seen X?":** `unordered_map` / `unordered_set` (as in LeetCode 3020, or the hash-table approach to cycle detection).
- **Need sorted order, nearest value, or range queries:** `map` / `set`.
- **Always need the current largest or smallest:** `priority_queue`.
- **Add/remove at both ends:** `deque`.
- **Undo history, DFS:** `stack`. **BFS:** `queue`.
- **Lots of reads, few changes:** `flat_map` / `flat_set`.
