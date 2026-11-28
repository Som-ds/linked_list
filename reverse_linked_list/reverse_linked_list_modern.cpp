// Problem 8.2: Reverse a singly linked list.
// Linear time, non-recursive, O(1) extra storage beyond the list itself.
//
// Build: g++ -std=c++26 -O2 -Wall -Wextra -o reverse_linked_list_modern reverse_linked_list_modern.cpp

#include <cassert>
#include <initializer_list>
#include <memory>
#include <print>
#include <utility>
#include <vector>

template <typename T>
struct ListNode {
    T data{};
    std::unique_ptr<ListNode> next;
};

template <typename T>
using List = std::unique_ptr<ListNode<T>>;

// Iterative reversal: walk the list once, flipping each node's `next`
// to point at the node that came before it.
//   Time:  O(n)
//   Space: O(1) — only `prev` and `curr` are used, no recursion.
template <typename T>
[[nodiscard]] List<T> ReverseLinkedList(List<T> head) noexcept {
    List<T> prev;
    List<T> curr = std::move(head);
    while (curr) {
        // Detach the rest of the list, point curr back at prev, then advance.
        List<T> rest = std::exchange(curr->next, std::move(prev));
        prev = std::exchange(curr, std::move(rest));
    }
    return prev;
}

// ---------- helpers ----------

template <typename T>
[[nodiscard]] List<T> MakeList(std::initializer_list<T> values) {
    List<T> head;
    ListNode<T>* tail = nullptr;
    for (const T& v : values) {
        auto node = std::make_unique<ListNode<T>>(v, nullptr);
        auto* raw = node.get();
        (tail ? tail->next : head) = std::move(node);
        tail = raw;
    }
    return head;
}

template <typename T>
[[nodiscard]] std::vector<T> ToVector(const List<T>& head) {
    std::vector<T> out;
    for (auto* p = head.get(); p; p = p->next.get()) out.push_back(p->data);
    return out;
}

// Destroy iteratively so very long lists don't overflow the stack through
// the recursive unique_ptr destructor chain.
template <typename T>
void FreeList(List<T>& head) noexcept {
    while (head) head = std::move(head->next);
}

template <typename T>
void PrintList(const List<T>& head) {
    for (auto* p = head.get(); p; p = p->next.get())
        std::print("{}{}", p->data, p->next ? " -> " : "");
    std::println("{}", head ? "" : "(empty)");
}

int main() {
    // Example from the problem (Figure 8.4 style)
    auto list = MakeList({2, 5, 7, 3, 11});
    std::print("Original: ");
    PrintList(list);
    list = ReverseLinkedList(std::move(list));
    std::print("Reversed: ");
    PrintList(list);

    // Tests
    assert(ToVector(list) == (std::vector{11, 3, 7, 5, 2}));
    assert(ReverseLinkedList(List<int>{}) == nullptr);
    assert(ToVector(ReverseLinkedList(MakeList({42}))) == std::vector{42});
    assert(ToVector(ReverseLinkedList(MakeList({1, 2}))) == (std::vector{2, 1}));

    // Large list — confirms no recursion / stack growth.
    constexpr int kN = 1'000'000;
    List<int> big;
    for (int i = kN - 1; i >= 0; --i)
        big = std::make_unique<ListNode<int>>(i, std::move(big));
    big = ReverseLinkedList(std::move(big));
    assert(big->data == kN - 1);
    FreeList(big);

    std::println("All tests passed.");
}
