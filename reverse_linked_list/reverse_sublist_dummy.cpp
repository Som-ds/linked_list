// Problem 8.3: Reverse the sublist from the s-th node to the f-th node,
// inclusive (1-indexed), in a single pass without allocating new nodes.
// Uses a dummy head so the s == 1 case needs no special handling.
//
// Build: g++ -std=c++26 -O2 -Wall -Wextra -o reverse_sublist_dummy reverse_sublist_dummy.cpp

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
  // Dummy head lives on the stack, so no list node is heap-allocated. The
  // (s - 1)-th node always exists now: for s == 1 it is the dummy itself.
  ListNode<int> dummy{0, L};

  // Walk to the node just before the sublist (position s - 1).
  // It never moves; its `next` always points to the sublist's current front.
  ListNode<int>* before_sublist = &dummy;
  for (int k = 1; k < s; ++k) {
    before_sublist = before_sublist->next.get();
  }

  // The s-th node never moves either. Nodes are pulled out from behind it, so
  // it ends up as the last node of the reversed sublist.
  shared_ptr<ListNode<int>> sublist = before_sublist->next;

  // The sublist has f - s + 1 nodes. Every node except sublist is moved
  // to the front once, so there are f - s moves (none when s == f).
  for (int moves = 0; moves < f - s; ++moves) {
    // 1. Pick the first node not reversed yet: the one right after the tail.
    shared_ptr<ListNode<int>> node_to_move = sublist->next;
    // 2. Unlink it: the tail skips over it to the node after.
    sublist->next = node_to_move->next;
    // 3. Point it at the current front of the sublist.
    node_to_move->next = before_sublist->next;
    // 4. Make it the new front.
    before_sublist->next = node_to_move;
  }

  return dummy.next;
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
