// Solution 8.1 (Elements of Programming Interviews, page 233):
// Merge two sorted singly linked lists, reusing the existing nodes.
// Time: O(n_L + n_F), extra space: O(1).
//
// Variant of merge_two_linked_lists_book_version.cpp: the helper functions
// take references (shared_ptr<ListNode<int>>&) instead of pointers
// (shared_ptr<ListNode<int>>*).

#include <iostream>
#include <memory>
#include <vector>

using std::shared_ptr;

// Linked list node, as defined in the book.
template <typename T>
struct ListNode {
  T data;
  shared_ptr<ListNode<T>> next;
};

// Forward declarations: MergeSortedLists calls these before they are defined.
void AppendNodeAndAdvance(shared_ptr<ListNode<int>>& head,
                          shared_ptr<ListNode<int>>& tail,
                          shared_ptr<ListNode<int>>& node);
void AppendNode(const shared_ptr<ListNode<int>>& node,
                shared_ptr<ListNode<int>>& head,
                shared_ptr<ListNode<int>>& tail);

// ---------------- Code from the book (pointers replaced by references) ----------------

shared_ptr<ListNode<int>> MergeSortedLists(shared_ptr<ListNode<int>> F,
                                           shared_ptr<ListNode<int>> L) {
  shared_ptr<ListNode<int>> sorted_head = nullptr, tail = nullptr;

  while (F && L) {
    // Both branches are lvalues of the same type, so the ternary yields a
    // reference to F or L itself (not a copy).
    AppendNodeAndAdvance(sorted_head, tail, F->data < L->data ? F : L);
  }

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

  std::cout << passed << "/" << tests.size() << " tests passed\n";
  return passed == static_cast<int>(tests.size()) ? 0 : 1;
}
