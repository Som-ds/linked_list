// Merge two sorted doubly linked lists, reusing the existing nodes.
// The doubly linked counterpart of merge_two_linked_lists_claude.cpp
// (based on Solution 8.1, Elements of Programming Interviews, page 233).
// Time: O(n_L + n_F), extra space: O(1).
//
// Ownership: `next` is a shared_ptr (owning), `prev` is a weak_ptr
// (non-owning). If both were shared_ptr, every pair of neighbours would keep
// each other alive in a reference cycle and no node would ever be freed.
//
// Improvements over the book version:
//   - Stable merge: when values are equal, the node from F comes first.
//   - Iterative destructor: destroying a very long list no longer overflows
//     the stack (the default destructor recurses once per node).
//   - Read-only forward traversals use raw observer pointers instead of
//     copying shared_ptrs, which avoids an atomic increment/decrement per node.
//
// C++26 features used:
//   - Contracts: pre(...), post(...) and contract_assert(...)
//   - Placeholder variable name `_` for values that are intentionally unused
//   - "= delete(reason)" to give a deleted function a custom error message
//   - Structured binding declaration used as an if-condition
//
// Build: g++ -std=c++26 -fcontracts merge_two_dubly_linked_lists_claude.cpp -o merge_dll

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <format>
#include <memory>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Doubly linked list node: works for any type whose values can be compared with <.
template <std::totally_ordered T>
struct DListNode {
  T data{};
  std::shared_ptr<DListNode> next{};  // owns the next node
  std::weak_ptr<DListNode> prev{};    // only observes the previous node

  // The implicit destructor destroys `next`, which destroys its `next`, and so
  // on: one nested call per node, which overflows the stack for long lists.
  // Instead, unlink the chain one node at a time in a loop. Stop at a node
  // that someone else still owns (use_count() > 1); it is not ours to free.
  // `prev` needs no special handling: a weak_ptr never frees anything.
  // (A user-declared destructor still leaves DListNode an aggregate.)
  ~DListNode() {
    auto node = std::move(next);
    while (node && node.use_count() == 1) {
      node = std::move(node->next);  // frees the old node, whose next is now empty
    }
  }
};

template <std::totally_ordered T>
using NodePtr = std::shared_ptr<DListNode<T>>;

// Returns true if the list starting at `head` is in non-decreasing order.
template <std::totally_ordered T>
[[nodiscard]] bool IsSorted(const NodePtr<T>& head) {
  // Raw pointers only observe; no reference counts change while walking.
  for (const DListNode<T>* node = head.get(); node && node->next;
       node = node->next.get()) {
    if (node->next->data < node->data) {
      return false;
    }
  }
  return true;
}

// Returns true if the prev links mirror the next links:
// the head has no prev, and for every node, node->next->prev is node.
template <std::totally_ordered T>
[[nodiscard]] bool LinksAreConsistent(const NodePtr<T>& head) {
  if (head && head->prev.lock()) {
    return false;
  }
  for (const DListNode<T>* node = head.get(); node && node->next;
       node = node->next.get()) {
    if (node->next->prev.lock().get() != node) {
      return false;
    }
  }
  return true;
}

// Appends `node` (and everything already linked after it) to the result list,
// fixing both directions of the link.
template <std::totally_ordered T>
void AppendNode(const NodePtr<T>& node, NodePtr<T>& head, NodePtr<T>& tail)
pre(node != nullptr)
pre((head == nullptr) == (tail == nullptr))  // both empty or both set
post(head != nullptr && tail == node)
{
  if (head) {
    tail->next = node;
  } else {
    head = node;
  }
  node->prev = tail;  // empty weak_ptr when node becomes the head
  tail = node;
}

// Appends the front node of a source list, then advances that source list.
template <std::totally_ordered T>
void AppendNodeAndAdvance(NodePtr<T>& head, NodePtr<T>& tail, NodePtr<T>& node)
pre(node != nullptr)
{
  // std::exchange moves `node` forward and returns its old value in one step.
  AppendNode(std::exchange(node, node->next), head, tail);
}

// Passing temporaries would make AppendNodeAndAdvance advance a copy instead of
// the caller's list, so that overload is deleted with an explanation.
template <std::totally_ordered T>
void AppendNodeAndAdvance(NodePtr<T>&, NodePtr<T>&, NodePtr<T>&&) =
delete("node must be an lvalue: the caller's list pointer has to advance");

// Merges two sorted doubly linked lists into one without allocating new nodes.
template <std::totally_ordered T>
[[nodiscard]] NodePtr<T> MergeSortedLists(NodePtr<T> F, NodePtr<T> L)
pre(IsSorted(F) && LinksAreConsistent(F))
pre(IsSorted(L) && LinksAreConsistent(L))
post(result: IsSorted(result) && LinksAreConsistent(result))
{
  NodePtr<T> sorted_head{};
  NodePtr<T> tail{};

  while (F && L) {
    // Take from L only when it is strictly smaller, so on ties F's node comes
    // first (a stable merge). Both branches are lvalues of the same type, so
    // the ternary yields F or L itself, not a copy.
    AppendNodeAndAdvance(sorted_head, tail, L->data < F->data ? L : F);
  }
  contract_assert(F == nullptr || L == nullptr);

  // At most one list still has nodes. Its nodes are already linked to each
  // other in both directions, so only the first one's prev needs fixing,
  // which AppendNode does.
  if (F) {
    AppendNode(F, sorted_head, tail);
  }
  if (L) {
    AppendNode(L, sorted_head, tail);
  }
  return sorted_head;
}

// ---------------- Test helpers ----------------

// Builds a doubly linked list from a span of values.
template <std::totally_ordered T>
[[nodiscard]] NodePtr<T> BuildList(std::span<const T> values) {
  NodePtr<T> head{};
  NodePtr<T> tail{};
  for (const T& value : values) {
    AppendNode(std::make_shared<DListNode<T>>(value), head, tail);
  }
  return head;
}

// Walks forward via `next`, collecting values.
template <std::totally_ordered T>
[[nodiscard]] std::vector<T> ToVectorForward(const NodePtr<T>& head) {
  std::vector<T> result;
  for (const DListNode<T>* node = head.get(); node; node = node->next.get()) {
    result.push_back(node->data);
  }
  return result;
}

// Finds the last node, then walks backward via `prev`, collecting values.
// The caller's `head` keeps every node alive, so raw observer pointers are
// safe here; lock() is needed only to read a weak_ptr.
template <std::totally_ordered T>
[[nodiscard]] std::vector<T> ToVectorBackward(const NodePtr<T>& head) {
  std::vector<T> result;
  const DListNode<T>* last = head.get();
  while (last && last->next) {
    last = last->next.get();
  }
  for (const DListNode<T>* node = last; node; node = node->prev.lock().get()) {
    result.push_back(node->data);
  }
  return result;
}

// Prints values as [a b c].
template <typename T>
void PrintVector(std::span<const T> values) {
  std::print("[{}]", values | std::views::transform([](const T& v) {
    return std::format("{}", v);
  }) | std::views::join_with(' ')
             | std::ranges::to<std::string>());
}

struct TestCase {
  std::string_view name;
  std::vector<int> F, L, expected;
};

struct TestResult {
  bool ok;
  std::vector<int> forward, backward;
};

// Runs one test: the merged list must match `expected` when read forward,
// and match `expected` reversed when read backward.
[[nodiscard]] TestResult RunTest(const TestCase& t) {
  auto merged = MergeSortedLists(BuildList<int>(t.F), BuildList<int>(t.L));
  auto forward = ToVectorForward(merged);
  auto backward = ToVectorBackward(merged);
  bool ok = forward == t.expected &&
            std::ranges::equal(backward, t.expected | std::views::reverse);
  return {ok, std::move(forward), std::move(backward)};
}

int main() {
  const std::vector<TestCase> tests = {
    {"mixed values", {2, 5, 7}, {3, 11}, {2, 3, 5, 7, 11}},
    {"alternating values", {1, 3, 5}, {2, 4, 6}, {1, 2, 3, 4, 5, 6}},
    {"F is empty", {}, {1, 2, 3}, {1, 2, 3}},
    {"L is empty", {1, 2, 3}, {}, {1, 2, 3}},
    {"both empty", {}, {}, {}},
    {"all of F comes first", {1, 2}, {10, 20, 30}, {1, 2, 10, 20, 30}},
    {"all of L comes first", {10, 20, 30}, {1, 2}, {1, 2, 10, 20, 30}},
    {"duplicate values", {1, 3, 3}, {3, 4}, {1, 3, 3, 3, 4}},
    {"single nodes", {5}, {4}, {4, 5}},
  };

  std::size_t passed = 0;
  for (const auto& [index, t] : std::views::enumerate(tests)) {
    const auto [ok, forward, backward] = RunTest(t);
    passed += ok;

    std::print("Test {} ({}): F = ", index + 1, t.name);
    PrintVector<int>(t.F);
    std::print(", L = ");
    PrintVector<int>(t.L);
    std::print(" -> forward ");
    PrintVector<int>(forward);
    std::print(", backward ");
    PrintVector<int>(backward);
    std::println("  {}", ok ? "PASS" : "FAIL");
  }

  // A test with a non-int type, to show the template works for strings too.
  const std::vector<std::string> words_f = {"apple", "melon"};
  const std::vector<std::string> words_l = {"banana", "cherry", "zucchini"};
  auto words = MergeSortedLists(BuildList<std::string>(words_f),
                                BuildList<std::string>(words_l));
  std::print("Strings: forward ");
  PrintVector<std::string>(ToVectorForward(words));
  std::print(", backward ");
  PrintVector<std::string>(ToVectorBackward(words));
  std::println();

  std::size_t passed_extra = 0, total_extra = 0;

  // Stability: F = [1 3], L = [3]. The merged list's second node must be F's
  // 3, not L's. Compare node addresses, since the values are equal.
  {
    const std::vector<int> f = {1, 3}, l = {3};
    auto f_head = BuildList<int>(f);
    const DListNode<int>* f_three = f_head->next.get();
    auto merged = MergeSortedLists(std::move(f_head), BuildList<int>(l));
    const bool stable = merged->next.get() == f_three;
    std::println("Stability (tie takes F's node first): {}",
                 stable ? "PASS" : "FAIL");
    passed_extra += stable;
    ++total_extra;
  }

  // Long lists: merging, walking both ways, and destroying 2 x 500,000 nodes
  // must not overflow the stack.
  {
    constexpr int kHalf = 500'000;
    auto evens = std::views::iota(0, kHalf) | std::views::transform([](int i) {
      return 2 * i;
    }) | std::ranges::to<std::vector>();
    auto odds = std::views::iota(0, kHalf) | std::views::transform([](int i) {
      return 2 * i + 1;
    }) | std::ranges::to<std::vector>();
    std::size_t forward_count = 0, backward_count = 0;
    {
      auto merged = MergeSortedLists(BuildList<int>(evens), BuildList<int>(odds));
      forward_count = ToVectorForward(merged).size();
      backward_count = ToVectorBackward(merged).size();
    }  // merged list destroyed here
    const bool ok = forward_count == 2 * kHalf && backward_count == 2 * kHalf;
    std::println("Long lists ({} nodes forward, {} backward, then destroyed): {}",
                 forward_count, backward_count, ok ? "PASS" : "FAIL");
    passed_extra += ok;
    ++total_extra;
  }
  passed += passed_extra;
  const std::size_t total = tests.size() + total_extra;

  // C++26 structured binding as a condition: the if tests the whole object
  // (contextually converted to bool), while `_` discards a field we don't need.
  struct Summary {
    std::size_t passed, total;
    explicit operator bool() const { return passed == total; }
  };
  if (auto [ok_count, _] = Summary{passed, total}) {
    std::println("All {} tests passed", ok_count);
    return 0;
  }
  std::println("{}/{} tests passed", passed, total);
  return 1;
}
