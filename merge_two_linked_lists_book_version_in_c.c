// Solution 8.1 (Elements of Programming Interviews, page 233):
// Merge two sorted singly linked lists, reusing the existing nodes.
// Time: O(n_L + n_F), extra space: O(1).
//
// C rewrite of merge_two_linked_lists_book_version_reference.cpp using the
// BSD/glibc <sys/queue.h> macros instead of a hand-written ListNode with
// shared_ptr.
//
// Which list type from <sys/queue.h>?
//   SLIST  - singly linked, head pointer only. Appending at the tail is O(n).
//   STAILQ - singly linked tail queue: head pointer + pointer to the last
//            node's "next" field, so insert-at-tail is O(1). This is exactly
//            the (head, tail) pair the book's AppendNode keeps by hand, so
//            STAILQ is the natural fit.
//
// Differences from the book's code:
//   - Stable merge: on equal values the node from F comes first. The book
//     writes  F->data < L->data ? F : L , which takes L's node on ties; here
//     it is  L < F ? L : F , as in merge_two_dubly_linked_lists_claude_in_c.c.
//   - assert() checks that F and L are sorted on entry and the result is
//     sorted on exit (disabled by -DNDEBUG).
//
// Portable: compiles with C99, C11, C17 and C23.
// Build: gcc -std=c23 -Wall -Wextra -o merge_c merge_two_linked_lists_book_version_in_c.c

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/queue.h>

// Linked list node. STAILQ_ENTRY(ListNode) expands to
//   struct { struct ListNode *stqe_next; }
// i.e. the book's "next" pointer, embedded inside the node.
struct ListNode {
  int data;
  STAILQ_ENTRY(ListNode) next;
};

// The list "head" type. STAILQ_HEAD(List, ListNode) expands to
//   struct List { struct ListNode *stqh_first; struct ListNode **stqh_last; };
// stqh_first plays the role of sorted_head, stqh_last the role of tail.
STAILQ_HEAD(List, ListNode);

// ---------------- Book algorithm, expressed with <sys/queue.h> ----------------

// Used only inside assert(); compiled only when asserts are on, so -DNDEBUG
// builds have no "unused function" warning.
#ifndef NDEBUG
// Returns true if the list is in non-decreasing order.
static bool IsSorted(const struct List* list) {
  const struct ListNode* node;
  STAILQ_FOREACH(node, list, next) {
    const struct ListNode* following = STAILQ_NEXT(node, next);
    if (following && following->data < node->data) {
      return false;
    }
  }
  return true;
}
#endif  // NDEBUG

// Moves the first node of *node_list to the end of *sorted.
// C++ equivalent: AppendNode(node, head, tail); node = node->next;
static void AppendNodeAndAdvance(struct List* sorted, struct List* node_list) {
  struct ListNode* node = STAILQ_FIRST(node_list);
  STAILQ_REMOVE_HEAD(node_list, next);    // node = node->next (advances)
  STAILQ_INSERT_TAIL(sorted, node, next); // tail->next = node; tail = node
}

// Appends ALL remaining nodes of *rest to *sorted in O(1) and leaves *rest
// empty. C++ equivalent: AppendNode(F, sorted_head, tail) for the leftover
// chain (one pointer assignment links the whole remainder).
static void AppendNode(struct List* sorted, struct List* rest) {
  STAILQ_CONCAT(sorted, rest);
}

// Merges *F and *L into *sorted. F and L are left empty; no nodes are
// allocated or freed - the existing nodes are relinked.
static void MergeSortedLists(struct List* sorted, struct List* F,
                             struct List* L) {
  assert(IsSorted(F) && IsSorted(L));  // precondition

  STAILQ_INIT(sorted);  // sorted_head = nullptr, tail = nullptr

  while (!STAILQ_EMPTY(F) && !STAILQ_EMPTY(L)) {
    // Take from L only when it is strictly smaller, so on ties F's node
    // comes first (a stable merge).
    AppendNodeAndAdvance(
        sorted,
        STAILQ_FIRST(L)->data < STAILQ_FIRST(F)->data ? L : F);
  }

  // Appends the remaining nodes of F.
  if (!STAILQ_EMPTY(F)) {
    AppendNode(sorted, F);
  }
  // Appends the remaining nodes of L.
  if (!STAILQ_EMPTY(L)) {
    AppendNode(sorted, L);
  }

  assert(IsSorted(sorted));  // postcondition
}

// ---------------- Test helpers ----------------

// Builds a list from an array of values (C stand-in for BuildList(vector)).
static void BuildList(struct List* list, const int* values, size_t n) {
  STAILQ_INIT(list);
  for (size_t i = 0; i < n; ++i) {
    struct ListNode* node = malloc(sizeof *node);
    if (!node) {
      perror("malloc");
      exit(EXIT_FAILURE);
    }
    node->data = values[i];
    STAILQ_INSERT_TAIL(list, node, next);
  }
}

// No shared_ptr in C: nodes must be freed by hand.
static void FreeList(struct List* list) {
  while (!STAILQ_EMPTY(list)) {
    struct ListNode* node = STAILQ_FIRST(list);
    STAILQ_REMOVE_HEAD(list, next);
    free(node);
  }
}

// Compares a list with an expected array (replaces ToVector + operator==).
static bool ListEquals(const struct List* list, const int* values, size_t n) {
  size_t i = 0;
  struct ListNode* node;
  STAILQ_FOREACH(node, list, next) {
    if (i == n || node->data != values[i]) {
      return false;
    }
    ++i;
  }
  return i == n;
}

static void PrintArray(const int* values, size_t n) {
  printf("[");
  for (size_t i = 0; i < n; ++i) {
    printf("%s%d", i ? " " : "", values[i]);
  }
  printf("]");
}

static void PrintList(const struct List* list) {
  printf("[");
  bool first = true;
  struct ListNode* node;
  STAILQ_FOREACH(node, list, next) {
    printf("%s%d", first ? "" : " ", node->data);
    first = false;
  }
  printf("]");
}

#define MAX_LEN 8

struct TestCase {
  int F[MAX_LEN];
  size_t nF;
  int L[MAX_LEN];
  size_t nL;
  int expected[MAX_LEN];
  size_t nExpected;
};

int main(void) {
  const struct TestCase tests[] = {
    {{2, 5, 7}, 3, {3, 11}, 2, {2, 3, 5, 7, 11}, 5},          // Mixed values
    {{1, 3, 5}, 3, {2, 4, 6}, 3, {1, 2, 3, 4, 5, 6}, 6},      // Alternating values
    {{0}, 0, {1, 2, 3}, 3, {1, 2, 3}, 3},                     // F is empty
    {{1, 2, 3}, 3, {0}, 0, {1, 2, 3}, 3},                     // L is empty
    {{0}, 0, {0}, 0, {0}, 0},                                 // Both empty
    {{1, 2}, 2, {10, 20, 30}, 3, {1, 2, 10, 20, 30}, 5},      // All of F comes first
    {{1, 3, 3}, 3, {3, 4}, 2, {1, 3, 3, 3, 4}, 5},            // Duplicate values
  };
  const size_t num_tests = sizeof tests / sizeof tests[0];

  size_t passed = 0;
  for (size_t i = 0; i < num_tests; ++i) {
    const struct TestCase* t = &tests[i];
    struct List F, L, merged;
    BuildList(&F, t->F, t->nF);
    BuildList(&L, t->L, t->nL);

    MergeSortedLists(&merged, &F, &L);
    bool ok = ListEquals(&merged, t->expected, t->nExpected);
    passed += ok;

    printf("Test %zu: F = ", i + 1);
    PrintArray(t->F, t->nF);
    printf(", L = ");
    PrintArray(t->L, t->nL);
    printf(" -> ");
    PrintList(&merged);
    printf("%s\n", ok ? "  PASS" : "  FAIL");

    FreeList(&merged);  // F and L are empty now; all nodes live in merged.
  }

  // Stability: F = [1 3], L = [3]. The merged list's second node must be F's
  // 3, not L's. Compare node addresses, since the values are equal.
  {
    const int f[] = {1, 3}, l[] = {3};
    struct List F, L, merged;
    BuildList(&F, f, 2);
    BuildList(&L, l, 1);
    const struct ListNode* f_three = STAILQ_NEXT(STAILQ_FIRST(&F), next);
    MergeSortedLists(&merged, &F, &L);
    const bool stable = STAILQ_NEXT(STAILQ_FIRST(&merged), next) == f_three;
    printf("Stability (tie takes F's node first): %s\n",
           stable ? "PASS" : "FAIL");
    FreeList(&merged);
    passed += stable;
  }
  const size_t total = num_tests + 1;

  printf("%zu/%zu tests passed\n", passed, total);
  return passed == total ? EXIT_SUCCESS : EXIT_FAILURE;
}
