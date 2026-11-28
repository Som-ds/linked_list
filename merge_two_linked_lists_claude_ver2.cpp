// Solution 8.1 (Elements of Programming Interviews, page 233):
// Merge two sorted singly linked lists, reusing the existing nodes.
// Time: O(n_L + n_F), extra space: O(1).
//
// Minimal C++26 variant of merge_two_linked_lists_book_version_reference.cpp.
// The algorithm and structure are unchanged; only these C++26 features are added:
//   - Contracts: pre(...), post(...) and contract_assert(...) state the
//     assumptions the book's code silently relies on.
//   - "= delete(reason)": passing a temporary as the node to advance is
//     rejected with a custom error message.
// One non-C++26 fix is also included: ListNode has an iterative destructor, so
// destroying a very long list no longer overflows the stack.
//
// Build: g++ -std=c++26 -fcontracts merge_two_linked_lists_claude_ver2.cpp

#include <iostream>
#include <memory>
#include <utility>
#include <vector>

using std::shared_ptr;

// Linked list node, as defined in the book, plus an iterative destructor.
template <typename T>
struct ListNode {
  T data;
  shared_ptr<ListNode<T>> next;

  // The implicit destructor would destroy `next`, which destroys its `next`,
  // and so on: one nested call per node, overflowing the stack for long lists.
  // This loop frees the chain one node at a time instead, stopping at a node
  // someone else still owns (use_count() > 1). ListNode is still an aggregate.
  ~ListNode() {
    auto node = std::move(next);
    while (node && node.use_count() == 1) {
      node = std::move(node->next);  // frees the old node, whose next is now empty
    }
  }
};

// Returns true if the list is in non-decreasing order. Used only by contracts.
bool IsSorted(const shared_ptr<ListNode<int>>& head) {
  for (auto node = head; node && node->next; node = node->next) {
    if (node->next->data < node->data) {
      return false;
    }
  }
  return true;
}

// Forward declarations: MergeSortedLists calls these before they are defined.
// Contracts go on the first declaration; the definitions below inherit them.
void AppendNodeAndAdvance(shared_ptr<ListNode<int>>& head,
                          shared_ptr<ListNode<int>>& tail,
                          shared_ptr<ListNode<int>>& node)
  pre(node != nullptr);
void AppendNode(const shared_ptr<ListNode<int>>& node,
                shared_ptr<ListNode<int>>& head,
                shared_ptr<ListNode<int>>& tail)
  pre(node != nullptr)
  pre((head == nullptr) == (tail == nullptr))  // both empty or both set
  post(head != nullptr && tail == node);

// A temporary would be advanced instead of the caller's F or L, so this
// overload is deleted with an explanation (C++26 "= delete(reason)").
void AppendNodeAndAdvance(shared_ptr<ListNode<int>>& head,
                          shared_ptr<ListNode<int>>& tail,
                          shared_ptr<ListNode<int>>&& node) =
  delete("node must be an lvalue: the caller's list pointer has to advance");

// ---------------- Code from the book (pointers replaced by references) ----------------

shared_ptr<ListNode<int>> MergeSortedLists(shared_ptr<ListNode<int>> F,
                                           shared_ptr<ListNode<int>> L)
  pre(IsSorted(F))
  pre(IsSorted(L))
  post(result: IsSorted(result))
{
  shared_ptr<ListNode<int>> sorted_head = nullptr, tail = nullptr;

  while (F && L) {
    // Both branches are lvalues of the same type, so the ternary yields a
    // reference to F or L itself (not a copy).
    AppendNodeAndAdvance(sorted_head, tail, F->data < L->data ? F : L);
  }
  contract_assert(F == nullptr || L == nullptr);  // at least one list is used up

  // Appends the remaining nodes of F.
  if (F) {
    AppendNode(F, sorted_head, tail);
  }
  // Appends the remaining nodes of L.
  if (L) {
    AppendNode(L, sorted_head, tail);
  }
  return sorted_head;
}

void AppendNodeAndAdvance(shared_ptr<ListNode<int>>& head,
                          shared_ptr<ListNode<int>>& tail,
                          shared_ptr<ListNode<int>>& node) {
  AppendNode(node, head, tail);
  node = node->next;  // Advances node.
}

void AppendNode(const shared_ptr<ListNode<int>>& node,
                shared_ptr<ListNode<int>>& head,
                shared_ptr<ListNode<int>>& tail) {
  head ? tail->next = node : head = node;
  tail = node;  // Resets tail to the last node.
}

// ---------------- Test helpers ----------------

// Builds a linked list from a vector of values.
shared_ptr<ListNode<int>> BuildList(const std::vector<int>& values) {
  shared_ptr<ListNode<int>> head = nullptr, tail = nullptr;
  for (int v : values) {
    auto node = std::make_shared<ListNode<int>>(ListNode<int>{v, nullptr});
    if (!head) {
      head = node;
    } else {
      tail->next = node;
    }
    tail = node;
  }
  return head;
}

// Converts a linked list back into a vector of values.
std::vector<int> ToVector(shared_ptr<ListNode<int>> head) {
  std::vector<int> result;
  for (; head; head = head->next) {
    result.push_back(head->data);
  }
  return result;
}

void PrintVector(const std::vector<int>& values) {
  std::cout << "[";
  for (size_t i = 0; i < values.size(); ++i) {
    std::cout << (i ? " " : "") << values[i];
  }
  std::cout << "]";
}

int main() {
  struct TestCase {
    std::vector<int> F, L, expected;
  };

  std::vector<TestCase> tests = {
    {{2, 5, 7}, {3, 11}, {2, 3, 5, 7, 11}},      // Mixed values
    {{1, 3, 5}, {2, 4, 6}, {1, 2, 3, 4, 5, 6}},  // Alternating values
    {{}, {1, 2, 3}, {1, 2, 3}},                  // F is empty
    {{1, 2, 3}, {}, {1, 2, 3}},                  // L is empty
    {{}, {}, {}},                                // Both empty
    {{1, 2}, {10, 20, 30}, {1, 2, 10, 20, 30}},  // All of F comes first
    {{1, 3, 3}, {3, 4}, {1, 3, 3, 3, 4}},        // Duplicate values
  };

  int passed = 0;
  for (size_t i = 0; i < tests.size(); ++i) {
    const auto& t = tests[i];
    auto merged = ToVector(MergeSortedLists(BuildList(t.F), BuildList(t.L)));
    bool ok = merged == t.expected;
    passed += ok;

    std::cout << "Test " << i + 1 << ": F = ";
    PrintVector(t.F);
    std::cout << ", L = ";
    PrintVector(t.L);
    std::cout << " -> ";
    PrintVector(merged);
    std::cout << (ok ? "  PASS" : "  FAIL") << "\n";
  }

  // Long lists: merging and then destroying 2 x 500,000 nodes must not
  // overflow the stack (this needs ListNode's iterative destructor).
  {
    std::vector<int> evens, odds;
    for (int i = 0; i < 500000; ++i) {
      evens.push_back(2 * i);
      odds.push_back(2 * i + 1);
    }
    size_t count = 0;
    {
      auto merged = MergeSortedLists(BuildList(evens), BuildList(odds));
      count = ToVector(merged).size();
    }  // merged list destroyed here
    bool ok = count == 1000000;
    passed += ok;
    std::cout << "Test " << tests.size() + 1 << ": long lists (" << count
              << " nodes merged and destroyed)"
              << (ok ? "  PASS" : "  FAIL") << "\n";
  }

  const size_t total = tests.size() + 1;
  std::cout << passed << "/" << total << " tests passed\n";
  return passed == static_cast<int>(total) ? 0 : 1;
}
