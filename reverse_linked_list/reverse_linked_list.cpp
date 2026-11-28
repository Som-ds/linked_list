// Problem 8.2: Reverse a singly linked list (book's non-recursive solution).
//
// Build: g++ -std=c++26 -O2 -Wall -Wextra -o reverse_linked_list reverse_linked_list.cpp

#include <iostream>
#include <memory>

using std::shared_ptr;

template <typename T>
struct ListNode {
  T data;
  shared_ptr<ListNode<T>> next;
};

shared_ptr<ListNode<int>> ReverseLinkedList(const shared_ptr<ListNode<int>>& head) {
  shared_ptr<ListNode<int>> prev = nullptr, curr = head;
  while (curr) {
    shared_ptr<ListNode<int>> temp = curr->next;
    curr->next = prev;
    prev = curr;
    curr = temp;
  }
  return prev;
}

void PrintList(const shared_ptr<ListNode<int>>& head) {
  for (auto p = head; p; p = p->next) {
    std::cout << p->data << (p->next ? " -> " : "");
  }
  std::cout << '\n';
}

int main() {
  // Build 2 -> 5 -> 7 -> 3 -> 11
  shared_ptr<ListNode<int>> head = nullptr;
  for (int v : {11, 3, 7, 5, 2}) {
    head = std::make_shared<ListNode<int>>(ListNode<int>{v, head});
  }

  std::cout << "Original: ";
  PrintList(head);

  head = ReverseLinkedList(head);

  std::cout << "Reversed: ";
  PrintList(head);
}
