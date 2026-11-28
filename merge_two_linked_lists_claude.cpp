// Solution 8.1 (Elements of Programming Interviews, page 233):
// Merge two sorted singly linked lists, reusing the existing nodes.
// Time: O(n_L + n_F), extra space: O(1).
//
// C++20/23/26 variant of merge_two_linked_lists_claude_ver2.cpp. It keeps ver2's
// layout line by line, so a diff of the two files shows exactly what each
// feature needed. Each change is tagged with the standard it comes from:
//   C++20: concepts (std::totally_ordered), std::span, parenthesized
//          aggregate initialization, std::format
//   C++23: std::print / std::println, std::views::enumerate,
//          std::views::join_with, std::views::iota + std::ranges::to
//   C++26: contracts and "= delete(reason)" (already in ver2), plus the
//          placeholder name `_`, a structured binding as an if-condition, and
//          static_assert with a non-literal message
// One non-C++26 fix is also included: ListNode has an iterative destructor, so
// destroying a very long list no longer overflows the stack.
//
// Build: g++ -std=c++26 -fcontracts merge_two_linked_lists_claude.cpp

#include <concepts>
#include <format>
#include <memory>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using std::shared_ptr;

// Linked list node, as defined in the book, plus an iterative destructor.
// C++20 concept: T must support <, >, ==, ... (checked where ListNode<T> is used).
template <std::totally_ordered T>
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
template <std::totally_ordered T>
bool IsSorted(const shared_ptr<ListNode<T>>& head) {
  for (auto node = head; node && node->next; node = node->next) {
    if (node->next->data < node->data) {
      return false;
    }
  }
  return true;
}

// Forward declarations: MergeSortedLists calls these before they are defined.
// Contracts go on the first declaration; the definitions below inherit them.
template <std::totally_ordered T>
void AppendNodeAndAdvance(shared_ptr<ListNode<T>>& head,
                          shared_ptr<ListNode<T>>& tail,
                          shared_ptr<ListNode<T>>& node)
  pre(node != nullptr);
template <std::totally_ordered T>
void AppendNode(const shared_ptr<ListNode<T>>& node,
                shared_ptr<ListNode<T>>& head,
                shared_ptr<ListNode<T>>& tail)
  pre(node != nullptr)
  pre((head == nullptr) == (tail == nullptr))  // both empty or both set
  post(head != nullptr && tail == node);

// A temporary would be advanced instead of the caller's F or L, so this
// overload is deleted with an explanation (C++26 "= delete(reason)").
template <std::totally_ordered T>
void AppendNodeAndAdvance(shared_ptr<ListNode<T>>& head,
                          shared_ptr<ListNode<T>>& tail,
                          shared_ptr<ListNode<T>>&& node) =
  delete("node must be an lvalue: the caller's list pointer has to advance");

// ---------------- Code from the book (pointers replaced by references) ----------------

template <std::totally_ordered T>
shared_ptr<ListNode<T>> MergeSortedLists(shared_ptr<ListNode<T>> F,
                                         shared_ptr<ListNode<T>> L)
  pre(IsSorted(F))
  pre(IsSorted(L))
  post(result: IsSorted(result))
{
  shared_ptr<ListNode<T>> sorted_head = nullptr, tail = nullptr;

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

template <std::totally_ordered T>
void AppendNodeAndAdvance(shared_ptr<ListNode<T>>& head,
                          shared_ptr<ListNode<T>>& tail,
                          shared_ptr<ListNode<T>>& node) {
  AppendNode(node, head, tail);
  node = node->next;  // Advances node.
}

template <std::totally_ordered T>
void AppendNode(const shared_ptr<ListNode<T>>& node,
                shared_ptr<ListNode<T>>& head,
                shared_ptr<ListNode<T>>& tail) {
  head ? tail->next = node : head = node;
  tail = node;  // Resets tail to the last node.
}

// ---------------- Test helpers ----------------

// Builds a linked list from a span of values.
// C++20 std::span: a read-only view of a vector, array, ...
template <std::totally_ordered T>
shared_ptr<ListNode<T>> BuildList(std::span<const T> values) {
  shared_ptr<ListNode<T>> head = nullptr, tail = nullptr;
  for (const T& v : values) {
    // C++20 parenthesized aggregate init: no need to write ListNode<T>{v, nullptr}.
    auto node = std::make_shared<ListNode<T>>(v, nullptr);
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
template <std::totally_ordered T>
std::vector<T> ToVector(shared_ptr<ListNode<T>> head) {
  std::vector<T> result;
  for (; head; head = head->next) {
    result.push_back(head->data);
  }
  return result;
}

// C++20 std::format turns each value into text; C++23 views::join_with puts
// spaces between them, ranges::to collects the result, std::print prints it.
template <typename T>
void PrintVector(std::span<const T> values) {
  std::print("[{}]", values | std::views::transform([](const T& v) {
                       return std::format("{}", v);
                     }) | std::views::join_with(' ')
                         | std::ranges::to<std::string>());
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
  // C++23 views::enumerate: gives the index and the element together.
  for (const auto& [i, t] : std::views::enumerate(tests)) {
    auto merged = ToVector(MergeSortedLists(BuildList<int>(t.F), BuildList<int>(t.L)));
    bool ok = merged == t.expected;
    passed += ok;

    std::print("Test {}: F = ", i + 1);
    PrintVector<int>(t.F);
    std::print(", L = ");
    PrintVector<int>(t.L);
    std::print(" -> ");
    PrintVector<int>(merged);
    std::println("{}", ok ? "  PASS" : "  FAIL");
  }

  // Long lists: merging and then destroying 2 x 500,000 nodes must not
  // overflow the stack (this needs ListNode's iterative destructor).
  {
    // C++23: views::iota + transform + ranges::to replace the push_back loop.
    auto evens = std::views::iota(0, 500000)
               | std::views::transform([](int i) { return 2 * i; })
               | std::ranges::to<std::vector>();
    auto odds = std::views::iota(0, 500000)
              | std::views::transform([](int i) { return 2 * i + 1; })
              | std::ranges::to<std::vector>();
    size_t count = 0;
    {
      auto merged = MergeSortedLists(BuildList<int>(evens), BuildList<int>(odds));
      count = ToVector(merged).size();
    }  // merged list destroyed here
    bool ok = count == 1000000;
    passed += ok;
    std::println("Test {}: long lists ({} nodes merged and destroyed){}",
                 tests.size() + 1, count, ok ? "  PASS" : "  FAIL");
  }

  // Templates + C++20 concept: the same code merges std::string values.
  {
    const std::vector<std::string> f = {"apple", "melon"};
    const std::vector<std::string> l = {"banana", "cherry", "zucchini"};
    const std::vector<std::string> expected = {"apple", "banana", "cherry",
                                               "melon", "zucchini"};
    auto merged = ToVector(MergeSortedLists(BuildList<std::string>(f),
                                            BuildList<std::string>(l)));
    bool ok = merged == expected;
    passed += ok;
    std::print("Test {}: strings -> ", tests.size() + 2);
    PrintVector<std::string>(merged);
    std::println("{}", ok ? "  PASS" : "  FAIL");
  }

  const size_t total = tests.size() + 2;
  // C++26: a structured binding can be the if-condition; the if tests the whole
  // Summary object (through operator bool). `_` names the field we don't use.
  struct Summary {
    int passed;
    size_t total;
    explicit operator bool() const { return passed == static_cast<int>(total); }
  };
  if (auto [ok_count, _] = Summary{passed, total}) {
    std::println("{}/{} tests passed", ok_count, total);
    return 0;
  }
  std::println("{}/{} tests passed", passed, total);
  return 1;
}

// C++26: the static_assert message can be a constant expression such as a
// std::string_view, not only a string literal.
static_assert(sizeof(ListNode<int>) >= sizeof(shared_ptr<int>),
              std::string_view{"ListNode must at least hold its next pointer"});
