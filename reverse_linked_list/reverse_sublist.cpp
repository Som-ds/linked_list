// Problem 8.3: Reverse the sublist from the s-th node to the f-th node,
// inclusive (1-indexed), in a single pass without allocating new nodes.
// Book's solution (ReverseSublistSF).
//
// Build: g++ -std=c++26 -O2 -Wall -Wextra -o reverse_sublist reverse_sublist.cpp

#include <cassert>
#include <iostream>
#include <memory>
#include <vector>

using std::shared_ptr;

template <typename T>
struct ListNode {
  T data;
  shared_ptr<ListNode<T>> next;
};

// Assumes 1 <= s <= f <= length of L.
shared_ptr<ListNode<int>> ReverseSublistSF(shared_ptr<ListNode<int>> L, int s,
                                           int f) {
  if (s == f) {  // No need to reverse since s == f.
    return L;
  }

  // Finds (s - 1)-th and s-th nodes.
  int count = 1;
  shared_ptr<ListNode<int>> prev_s_ptr = nullptr, s_ptr = L;
  while (count < s) {
    ++count;
    prev_s_ptr = s_ptr;
    s_ptr = s_ptr->next;
  }

  // Breaks the links to form a list starting from s_ptr to f_ptr.
  if (prev_s_ptr) {
    prev_s_ptr->next = nullptr;
  }

  // Reverses the sublist from s-th node to f-th node.
  shared_ptr<ListNode<int>> prev = nullptr, curr = s_ptr, f_ptr, next_f_ptr;
  while (count < f) {
    ++count;
    f_ptr = curr->next;
    next_f_ptr = f_ptr->next;
    curr->next = prev;
    prev = curr;
    curr = f_ptr;
  }
  f_ptr->next = prev;
  s_ptr->next = next_f_ptr;

  if (prev_s_ptr) {
    prev_s_ptr->next = f_ptr;
    return L;
  } else {
    return f_ptr;
  }
}

// ---------- helpers ----------

shared_ptr<ListNode<int>> MakeList(const std::vector<int>& values) {
  shared_ptr<ListNode<int>> head = nullptr;
  for (auto it = values.rbegin(); it != values.rend(); ++it) {
    head = std::make_shared<ListNode<int>>(ListNode<int>{*it, head});
  }
  return head;
}

std::vector<int> ToVector(const shared_ptr<ListNode<int>>& head) {
  std::vector<int> out;
  for (auto p = head; p; p = p->next) out.push_back(p->data);
  return out;
}

void PrintList(const shared_ptr<ListNode<int>>& head) {
  for (auto p = head; p; p = p->next) {
    std::cout << p->data << (p->next ? " -> " : "");
  }
  std::cout << '\n';
}

int main() {
  auto head = MakeList({11, 3, 5, 7, 2});
  std::cout << "Original:              ";
  PrintList(head);

  head = ReverseSublistSF(head, 2, 4);
  std::cout << "Reversed nodes 2..4:   ";
  PrintList(head);

  // Tests
  assert(ToVector(head) == (std::vector{11, 7, 5, 3, 2}));
  assert(ToVector(ReverseSublistSF(MakeList({1, 2, 3, 4, 5}), 1, 5)) ==
         (std::vector{5, 4, 3, 2, 1}));  // whole list
  assert(ToVector(ReverseSublistSF(MakeList({1, 2, 3, 4, 5}), 1, 3)) ==
         (std::vector{3, 2, 1, 4, 5}));  // starts at head
  assert(ToVector(ReverseSublistSF(MakeList({1, 2, 3, 4, 5}), 3, 5)) ==
         (std::vector{1, 2, 5, 4, 3}));  // ends at tail
  assert(ToVector(ReverseSublistSF(MakeList({1, 2, 3, 4, 5}), 3, 3)) ==
         (std::vector{1, 2, 3, 4, 5}));  // s == f
  assert(ToVector(ReverseSublistSF(MakeList({1, 2}), 1, 2)) ==
         (std::vector{2, 1}));

  std::cout << "All tests passed.\n";
}
