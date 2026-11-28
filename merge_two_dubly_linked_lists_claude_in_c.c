// Merge two sorted doubly linked lists, reusing the existing nodes.
// C rewrite of merge_two_dubly_linked_lists_claude.cpp using the BSD/glibc
// <sys/queue.h> macros (based on Solution 8.1, Elements of Programming
// Interviews, page 233).
// Time: O(n_L + n_F), extra space: O(1).
//
// Which list type from <sys/queue.h>?
//   LIST  - doubly linked, but the head stores only the first node:
//           no O(1) insert-at-tail and no backward walk from the end.
//   TAILQ - doubly linked tail queue: the head stores the first node AND the
//           last one, so insert-at-tail is O(1), the whole list can be walked
//           backward (TAILQ_FOREACH_REVERSE), and TAILQ_CONCAT appends a whole
//           list in O(1). This is the doubly linked counterpart of the STAILQ
//           used in merge_two_linked_lists_book_version_in_c.c.
//
// How the C++ features map to C:
//   - shared_ptr next / weak_ptr prev -> plain pointers inside TAILQ_ENTRY.
//     There is no ownership in C: whoever holds the list frees its nodes
//     (FreeList), so there are no reference cycles to worry about.
//   - Iterative destructor -> FreeList is a loop, so freeing a long list
//     cannot overflow the stack.
//   - Contracts pre/post/contract_assert -> assert() (disabled by -DNDEBUG).
//   - Templates (DListNode<T>) -> C has no templates. The value type is the
//     typedef `Value`; change it (and ValueLess) to use another type. Because
//     of that, the C++ std::string test is not repeated here.
//   - Stable merge: on equal values the node from F comes first (kept).
//
// Portable: compiles with C99, C11, C17 and C23.
// Build: gcc -std=c23 -Wall -Wextra -o merge_dll_c merge_two_dubly_linked_lists_claude_in_c.c

#include <assert.h>
#include <stdbool.h>  // bool/true/false before C23 (harmless in C23)
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/queue.h>

typedef int Value;

static bool ValueLess(Value a, Value b) { return a < b; }

// Doubly linked list node. TAILQ_ENTRY(DListNode) expands to
//   struct { struct DListNode *tqe_next; struct DListNode **tqe_prev; }
// tqe_next is the C++ `next`. tqe_prev is not a pointer to the previous
// node: it points to the previous node's tqe_next field (or to the head's
// tqh_first for the first node). That lets a node be removed without
// special-casing the head. To get the previous NODE, use TAILQ_PREV.
struct DListNode {
  Value data;
  TAILQ_ENTRY(DListNode) links;
};

// The list head type. TAILQ_HEAD(DList, DListNode) expands to
//   struct DList { struct DListNode *tqh_first; struct DListNode **tqh_last; };
// tqh_first is the C++ `sorted_head`; tqh_last points to the last node's
// tqe_next field and plays the role of `tail`.
TAILQ_HEAD(DList, DListNode);

// The two checkers below are used only inside assert(), which -DNDEBUG
// removes; compiling them only when asserts are on avoids "unused function"
// warnings in every C standard (C23's [[maybe_unused]] is not portable).
#ifndef NDEBUG
// Returns true if the list is in non-decreasing order.
static bool IsSorted(const struct DList* list) {
  const struct DListNode* node;
  TAILQ_FOREACH(node, list, links) {
    const struct DListNode* next = TAILQ_NEXT(node, links);
    if (next && ValueLess(next->data, node->data)) {
      return false;
    }
  }
  return true;
}

// Returns true if the back links mirror the forward links: every node's
// tqe_prev points at the field that points to it, and the head's tqh_last
// points at the last node's tqe_next (or at tqh_first if the list is empty).
// This is the C version of "node->next->prev is node".
//
// Note: there is no macro for reading tqe_prev or tqh_last, so this reads the
// fields directly. Their names are the same in glibc, macOS and the BSDs, but
// they are implementation details, not part of the documented macro API. That
// is acceptable for a debug check; the merge itself uses only the macros.
static bool LinksAreConsistent(const struct DList* list) {
  struct DListNode* const* expected_prev = &TAILQ_FIRST(list);
  const struct DListNode* node;
  TAILQ_FOREACH(node, list, links) {
    if (node->links.tqe_prev != expected_prev) {
      return false;
    }
    expected_prev = &node->links.tqe_next;
  }
  return list->tqh_last == expected_prev;
}
#endif  // NDEBUG

// Moves the first node of *node_list to the end of *sorted, fixing both
// directions of the link. C++ equivalent:
//   AppendNode(std::exchange(node, node->next), head, tail);
static void AppendNodeAndAdvance(struct DList* sorted, struct DList* node_list) {
  assert(!TAILQ_EMPTY(node_list));  // pre(node != nullptr)
  struct DListNode* node = TAILQ_FIRST(node_list);
  TAILQ_REMOVE(node_list, node, links);     // advances node_list
  TAILQ_INSERT_TAIL(sorted, node, links);   // sets next and prev links
}

// Merges *F and *L into *sorted without allocating new nodes.
// F and L are left empty; all their nodes now belong to *sorted.
static void MergeSortedLists(struct DList* sorted, struct DList* F,
                             struct DList* L) {
  assert(IsSorted(F) && LinksAreConsistent(F));  // pre
  assert(IsSorted(L) && LinksAreConsistent(L));  // pre

  TAILQ_INIT(sorted);

  while (!TAILQ_EMPTY(F) && !TAILQ_EMPTY(L)) {
    // Take from L only when it is strictly smaller, so on ties F's node
    // comes first (a stable merge).
    AppendNodeAndAdvance(
        sorted,
        ValueLess(TAILQ_FIRST(L)->data, TAILQ_FIRST(F)->data) ? L : F);
  }
  assert(TAILQ_EMPTY(F) || TAILQ_EMPTY(L));  // contract_assert

  // At most one list still has nodes. They are already linked to each other
  // in both directions; TAILQ_CONCAT links the whole remainder in O(1),
  // fixing the first node's back link and sorted's tail.
  if (!TAILQ_EMPTY(F)) {
    TAILQ_CONCAT(sorted, F, links);
  }
  if (!TAILQ_EMPTY(L)) {
    TAILQ_CONCAT(sorted, L, links);
  }

  assert(IsSorted(sorted) && LinksAreConsistent(sorted));  // post
}

// ---------------- Test helpers ----------------

// Builds a doubly linked list from an array of values.
static void BuildList(struct DList* list, const Value* values, size_t n) {
  TAILQ_INIT(list);
  for (size_t i = 0; i < n; ++i) {
    struct DListNode* node = malloc(sizeof *node);
    if (!node) {
      perror("malloc");
      exit(EXIT_FAILURE);
    }
    node->data = values[i];
    TAILQ_INSERT_TAIL(list, node, links);
  }
}

// Frees every node with a loop (the C version of the iterative destructor).
static void FreeList(struct DList* list) {
  struct DListNode* node;
  while ((node = TAILQ_FIRST(list)) != NULL) {
    TAILQ_REMOVE(list, node, links);
    free(node);
  }
}

// Walks forward via tqe_next. Stores up to `cap` values in `out` (which may
// be NULL to only count) and returns the number of nodes.
static size_t ToArrayForward(const struct DList* list, Value* out, size_t cap) {
  size_t n = 0;
  const struct DListNode* node;
  TAILQ_FOREACH(node, list, links) {
    if (out && n < cap) {
      out[n] = node->data;
    }
    ++n;
  }
  return n;
}

// Starts at the last node and walks backward via TAILQ_PREV.
static size_t ToArrayBackward(const struct DList* list, Value* out, size_t cap) {
  size_t n = 0;
  const struct DListNode* node;
  TAILQ_FOREACH_REVERSE(node, list, DList, links) {
    if (out && n < cap) {
      out[n] = node->data;
    }
    ++n;
  }
  return n;
}

static void PrintArray(const Value* values, size_t n) {
  printf("[");
  for (size_t i = 0; i < n; ++i) {
    printf("%s%d", i ? " " : "", values[i]);
  }
  printf("]");
}

#define MAX_LEN 8

struct TestCase {
  const char* name;
  Value F[MAX_LEN];
  size_t nF;
  Value L[MAX_LEN];
  size_t nL;
  Value expected[MAX_LEN];
  size_t nExpected;
};

// Runs one test: the merged list must match `expected` when read forward,
// and match `expected` reversed when read backward.
static bool RunTest(const struct TestCase* t, Value* forward, size_t* n_forward,
                    Value* backward, size_t* n_backward) {
  struct DList F, L, merged;
  BuildList(&F, t->F, t->nF);
  BuildList(&L, t->L, t->nL);
  MergeSortedLists(&merged, &F, &L);

  *n_forward = ToArrayForward(&merged, forward, MAX_LEN);
  *n_backward = ToArrayBackward(&merged, backward, MAX_LEN);
  FreeList(&merged);

  if (*n_forward != t->nExpected || *n_backward != t->nExpected) {
    return false;
  }
  for (size_t i = 0; i < t->nExpected; ++i) {
    if (forward[i] != t->expected[i] ||
        backward[i] != t->expected[t->nExpected - 1 - i]) {
      return false;
    }
  }
  return true;
}

int main(void) {
  const struct TestCase tests[] = {
    {"mixed values", {2, 5, 7}, 3, {3, 11}, 2, {2, 3, 5, 7, 11}, 5},
    {"alternating values", {1, 3, 5}, 3, {2, 4, 6}, 3, {1, 2, 3, 4, 5, 6}, 6},
    {"F is empty", {0}, 0, {1, 2, 3}, 3, {1, 2, 3}, 3},
    {"L is empty", {1, 2, 3}, 3, {0}, 0, {1, 2, 3}, 3},
    {"both empty", {0}, 0, {0}, 0, {0}, 0},
    {"all of F comes first", {1, 2}, 2, {10, 20, 30}, 3, {1, 2, 10, 20, 30}, 5},
    {"all of L comes first", {10, 20, 30}, 3, {1, 2}, 2, {1, 2, 10, 20, 30}, 5},
    {"duplicate values", {1, 3, 3}, 3, {3, 4}, 2, {1, 3, 3, 3, 4}, 5},
    {"single nodes", {5}, 1, {4}, 1, {4, 5}, 2},
  };
  const size_t num_tests = sizeof tests / sizeof tests[0];

  size_t passed = 0;
  for (size_t i = 0; i < num_tests; ++i) {
    const struct TestCase* t = &tests[i];
    Value forward[MAX_LEN], backward[MAX_LEN];
    size_t n_forward, n_backward;
    bool ok = RunTest(t, forward, &n_forward, backward, &n_backward);
    passed += ok;

    printf("Test %zu (%s): F = ", i + 1, t->name);
    PrintArray(t->F, t->nF);
    printf(", L = ");
    PrintArray(t->L, t->nL);
    printf(" -> forward ");
    PrintArray(forward, n_forward);
    printf(", backward ");
    PrintArray(backward, n_backward);
    printf("  %s\n", ok ? "PASS" : "FAIL");
  }

  size_t passed_extra = 0, total_extra = 0;

  // Stability: F = [1 3], L = [3]. The merged list's second node must be F's
  // 3, not L's. Compare node addresses, since the values are equal.
  {
    const Value f[] = {1, 3}, l[] = {3};
    struct DList F, L, merged;
    BuildList(&F, f, 2);
    BuildList(&L, l, 1);
    const struct DListNode* f_three = TAILQ_NEXT(TAILQ_FIRST(&F), links);
    MergeSortedLists(&merged, &F, &L);
    const bool stable = TAILQ_NEXT(TAILQ_FIRST(&merged), links) == f_three;
    printf("Stability (tie takes F's node first): %s\n",
           stable ? "PASS" : "FAIL");
    FreeList(&merged);
    passed_extra += stable;
    ++total_extra;
  }

  // Long lists: merging, walking both ways, and freeing 2 x 500,000 nodes.
  {
    enum { kHalf = 500000 };
    Value* evens = malloc(kHalf * sizeof *evens);
    Value* odds = malloc(kHalf * sizeof *odds);
    if (!evens || !odds) {
      perror("malloc");
      return EXIT_FAILURE;
    }
    for (int i = 0; i < kHalf; ++i) {
      evens[i] = 2 * i;
      odds[i] = 2 * i + 1;
    }
    struct DList F, L, merged;
    BuildList(&F, evens, kHalf);
    BuildList(&L, odds, kHalf);
    free(evens);
    free(odds);

    MergeSortedLists(&merged, &F, &L);
    const size_t forward_count = ToArrayForward(&merged, NULL, 0);
    const size_t backward_count = ToArrayBackward(&merged, NULL, 0);
    FreeList(&merged);

    const bool ok = forward_count == 2 * kHalf && backward_count == 2 * kHalf;
    printf("Long lists (%zu nodes forward, %zu backward, then freed): %s\n",
           forward_count, backward_count, ok ? "PASS" : "FAIL");
    passed_extra += ok;
    ++total_extra;
  }

  passed += passed_extra;
  const size_t total = num_tests + total_extra;
  if (passed == total) {
    printf("All %zu tests passed\n", passed);
    return EXIT_SUCCESS;
  }
  printf("%zu/%zu tests passed\n", passed, total);
  return EXIT_FAILURE;
}
