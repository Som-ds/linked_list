// Problem 8.5 (Elements of Programming Interviews), rewritten in C++26.
//
// Given the head of a singly linked list, return an empty optional if the list
// ends in null, or a reference to the first node of the cycle otherwise.
//
// Build (GCC 16+):
//   g++ -std=c++26 -fcontracts -Wall -Wextra detect_cycle_cpp26.cpp
//
// C++26 features used:
//   * Contracts (P2900): pre / contract_assert
//     (GCC 16 cannot yet constant-evaluate a contract that follows a pointer
//     into the list, so there is no post(r : r->next != nullptr) here.)
//   * std::optional<T&> (P2988): return a reference to the cycle start
//   * Placeholder variable `_` (P2169): unnamed loop counter
//   * = delete("reason") (P2573): explain why the list is non-copyable
// Plus C++23 std::println and constexpr evaluation, so the algorithms are
// also checked at compile time with static_assert.

#include <array>
#include <concepts>
#include <contracts>
#include <cstddef>
#include <optional>
#include <print>
#include <ranges>

template <typename T>
struct ListNode {
  T data{};
  ListNode* next = nullptr;  // Non-owning: the list owns every node.
};

template <typename T>
using NodeRef = std::optional<const ListNode<T>&>;

// Solution 8.5: slow/fast pointers, then measure the cycle length to find
// its start. O(n) time, O(1) space.
template <typename T>
constexpr auto HasCycle(const ListNode<T>* const head) -> NodeRef<T> {
  const ListNode<T>* fast = head;
  const ListNode<T>* slow = head;

  while (slow && slow->next && fast && fast->next && fast->next->next) {
    slow = slow->next, fast = fast->next->next;
    if (slow == fast) {  // There is a cycle.
      // Calculates the cycle length.
      std::size_t cycle_len = 0;
      do {
        ++cycle_len;
        fast = fast->next;
      } while (slow != fast);
      contract_assert(cycle_len > 0);

      // Tries to find the start of the cycle.
      slow = head, fast = head;
      // Fast pointer advances cycle_len first.
      for (auto _ : std::views::iota(std::size_t{0}, cycle_len)) {
        fast = fast->next;
      }
      // Both pointers advance at the same time.
      while (slow != fast) {
        slow = slow->next, fast = fast->next;
      }
      return *slow;  // The start of cycle.
    }
  }
  return std::nullopt;  // No cycle.
}

// Variant 8.5.1: finds the start without computing the cycle length
// (Floyd's algorithm). It is correct: if the tail has length F and the
// pointers meet k steps into a cycle of length C, then F + k is a multiple
// of C, so walking F more steps from the meeting point lands on the start.
template <typename T>
constexpr auto HasCycleVariant(const ListNode<T>* const head) -> NodeRef<T> {
  const ListNode<T>* fast = head;
  const ListNode<T>* slow = head;

  while (slow && slow->next && fast && fast->next && fast->next->next) {
    slow = slow->next, fast = fast->next->next;
    if (slow == fast) {  // There is a cycle.
      // Tries to find the start of the cycle.
      slow = head;
      // Both pointers advance at the same time.
      while (slow != fast) {
        slow = slow->next, fast = fast->next;
      }
      return *slow;  // slow is the start of cycle.
    }
  }
  return std::nullopt;  // No cycle.
}

// Owns up to N nodes in place (no heap allocation), so it works in constant
// expressions and cycles cannot leak memory the way shared_ptr cycles do.
//
// Storage is std::array plus a count rather than C++26 std::inplace_vector:
// GCC 16 cannot constant-evaluate a contract that reads an inplace_vector
// whose elements point into it ("contract condition is not constant").
template <typename T, std::size_t N>
class LinkedList {
 public:
  constexpr LinkedList() = default;
  LinkedList(const LinkedList&) = delete("nodes hold pointers into this list");
  LinkedList& operator=(const LinkedList&) =
      delete("nodes hold pointers into this list");

  template <std::convertible_to<T>... Vs>
    requires(sizeof...(Vs) > 0 && sizeof...(Vs) <= N)
  constexpr explicit LinkedList(Vs... values) {
    (push_back(values), ...);
  }

  constexpr void push_back(const T& value)
    pre(size_ < N)
  {
    nodes_[size_] = ListNode<T>{value, nullptr};
    if (size_ > 0) nodes_[size_ - 1].next = &nodes_[size_];
    ++size_;
  }

  // Points the tail's next at the node with index `target`, or clears it.
  constexpr void link_tail_to(std::optional<std::size_t> target)
    pre(size_ > 0)
    pre(!target || *target < size_)
  {
    nodes_[size_ - 1].next = target ? &nodes_[*target] : nullptr;
  }

  constexpr const ListNode<T>* head() const {
    return size_ == 0 ? nullptr : &nodes_[0];
  }

 private:
  std::array<ListNode<T>, N> nodes_{};
  std::size_t size_ = 0;
};

// Data of the cycle start, or -1 for no cycle; usable in constant expressions.
template <typename T>
constexpr int StartData(NodeRef<T> r) {
  return r ? r->data : -1;
}

// Compile-time tests: the whole algorithm runs inside the compiler.
static_assert([] {
  LinkedList<int, 6> list{1, 2, 3, 4, 5, 6};
  return StartData(HasCycle(list.head())) == -1 &&
         StartData(HasCycleVariant(list.head())) == -1;
}());

static_assert([] {
  LinkedList<int, 6> list{1, 2, 3, 4, 5, 6};
  list.link_tail_to(2);  // 6 -> 3
  return StartData(HasCycle(list.head())) == 3 &&
         StartData(HasCycleVariant(list.head())) == 3;
}());

static_assert([] {
  LinkedList<int, 1> list{7};
  list.link_tail_to(0);  // Self-loop.
  return StartData(HasCycle(list.head())) == 7 &&
         StartData(HasCycleVariant(list.head())) == 7;
}());

static_assert(!HasCycle<int>(nullptr) && !HasCycleVariant<int>(nullptr));

int main() {
  auto show = [](NodeRef<int> r) {
    return r ? std::format("{}", r->data) : std::string{"nullptr"};
  };

  // Build list: 1 -> 2 -> 3 -> 4 -> 5 -> 6
  LinkedList<int, 6> list{1, 2, 3, 4, 5, 6};

  // No cycle.
  std::println("Without cycle: {}", show(HasCycle(list.head())));

  // Create cycle: 6 -> 3
  list.link_tail_to(2);
  std::println("With cycle (HasCycle): {}", show(HasCycle(list.head())));
  std::println("With cycle (Variant):  {}", show(HasCycleVariant(list.head())));
}
