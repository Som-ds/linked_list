// Problem 8.5 (Elements of Programming Interviews):
// Given a reference to the head of a singly linked list L, determine whether
// L ends in a null or reaches a cycle of nodes. Return nullptr if there is no
// cycle, and the reference to the start of the cycle if a cycle is present.

#include <iostream>
#include <memory>

using std::cout;
using std::endl;
using std::make_shared;
using std::shared_ptr;

template <typename T>
struct ListNode {
  T data;
  shared_ptr<ListNode<T>> next;
};

// Solution 8.5: slow/fast pointers, then compute cycle length to find start.
// Time complexity O(F) + O(C) = O(n), O(1) space.
shared_ptr<ListNode<int>> HasCycle(const shared_ptr<ListNode<int>>& head) {
  shared_ptr<ListNode<int>> fast = head, slow = head;

  while (slow && slow->next && fast && fast->next && fast->next->next) {
    slow = slow->next, fast = fast->next->next;
    if (slow == fast) {  // There is a cycle.
      // Calculates the cycle length.
      int cycle_len = 0;
      do {
        ++cycle_len;
        fast = fast->next;
      } while (slow != fast);

      // Tries to find the start of the cycle.
      slow = head, fast = head;
      // Fast pointer advances cycle_len first.
      while (cycle_len--) {
        fast = fast->next;
      }
      // Both pointers advance at the same time.
      while (slow != fast) {
        slow = slow->next, fast = fast->next;
      }
      return slow;  // The start of cycle.
    }
  }
  return nullptr;  // No cycle.
}

// Variant 8.5.1: computes the beginning of the cycle without determining
// the length of the cycle.
shared_ptr<ListNode<int>> HasCycleVariant(
    const shared_ptr<ListNode<int>>& head) {
  shared_ptr<ListNode<int>> fast = head, slow = head;

  while (slow && slow->next && fast && fast->next && fast->next->next) {
    slow = slow->next, fast = fast->next->next;
    if (slow == fast) {  // There is a cycle.
      // Tries to find the start of the cycle.
      slow = head;
      // Both pointers advance at the same time.
      while (slow != fast) {
        slow = slow->next, fast = fast->next;
      }
      return slow;  // slow is the start of cycle.
    }
  }
  return nullptr;  // No cycle.
}

int main() {
  // Build list: 1 -> 2 -> 3 -> 4 -> 5 -> 6
  shared_ptr<ListNode<int>> nodes[6];
  for (int i = 0; i < 6; ++i) {
    nodes[i] = make_shared<ListNode<int>>(ListNode<int>{i + 1, nullptr});
  }
  for (int i = 0; i < 5; ++i) {
    nodes[i]->next = nodes[i + 1];
  }
  shared_ptr<ListNode<int>> head = nodes[0];

  // No cycle.
  auto r1 = HasCycle(head);
  cout << "Without cycle: " << (r1 ? std::to_string(r1->data) : "nullptr")
       << endl;

  // Create cycle: 6 -> 3
  nodes[5]->next = nodes[2];
  auto r2 = HasCycle(head);
  auto r3 = HasCycleVariant(head);
  cout << "With cycle (HasCycle): " << (r2 ? std::to_string(r2->data) : "nullptr")
       << endl;
  cout << "With cycle (Variant):  " << (r3 ? std::to_string(r3->data) : "nullptr")
       << endl;

  // Break the cycle so shared_ptr reference counts can drop to zero.
  nodes[5]->next = nullptr;
  return 0;
}
