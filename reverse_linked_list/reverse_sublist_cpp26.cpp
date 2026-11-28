// Problem 8.3: Reverse the sublist from the s-th node to the f-th node,
// inclusive (1-indexed), in a single pass without allocating new nodes.
//
// Same dummy-node algorithm as reverse_sublist_dummy.cpp, rewritten with
// unique_ptr ownership and C++26 features:
//
//   - Contracts:             pre / post / contract_assert, plus a custom
//                            handle_contract_violation()
//   - <debugging>:           std::breakpoint_if_debugging() in that handler
//   - Reflection:            ^^T, [: m :], std::meta::* to print test cases
//   - Expansion statements:  template for (over members and over test cases)
//   - Pack indexing:         Ts...[0]
//   - Structured binding packs: auto [...xs] = array;
//   - = delete("reason")
//   - static_assert with a computed (non-literal) message
//   - Placeholder variable:  _
//   - std::views::indices, std::views::concat, std::inplace_vector
//
// Needs GCC 16. -freflection turns on reflection, and -lstdc++exp provides
// std::breakpoint_if_debugging.
// Build: g++ -std=c++26 -freflection -O2 -Wall -Wextra -o reverse_sublist_cpp26 reverse_sublist_cpp26.cpp -lstdc++exp
// Run:   ./reverse_sublist_cpp26            (demo + tests)
//        ./reverse_sublist_cpp26 --violate  (triggers a contract violation)

#include <algorithm>
#include <array>
#include <concepts>
#include <contracts>
#include <cstddef>
#include <cstdio>
#include <debugging>
#include <inplace_vector>
#include <memory>
#include <meta>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>

template <typename T>
struct ListNode {
  T data{};
  std::unique_ptr<ListNode> next;
};

template <typename T>
using List = std::unique_ptr<ListNode<T>>;

template <typename T>
constexpr int Length(const List<T>& head) {
  int n = 0;
  for (auto* p = head.get(); p; p = p->next.get()) ++n;
  return n;
}

// ---------- the algorithm ----------

// The core algorithm: constexpr and without contracts, so it can run at
// compile time. (GCC 16's experimental contracts wrongly reject some
// contract checks during constant evaluation. That's why the contracts are
// on the wrapper below and contract_assert is inside `if !consteval`.)
template <typename T>
[[nodiscard]] constexpr List<T> ReverseSublistUnchecked(List<T>&& head,
                                                        const int s,
                                                        const int f) {
  // Stack-allocated dummy head: the node before position s always exists,
  // even when s == 1, so there are no null checks and only one return.
  ListNode<T> dummy{T{}, std::move(head)};

  // Advance to the (s - 1)-th node.
  ListNode<T>* before = &dummy;
  for (auto _ : std::views::indices(s - 1)) {
    before = before->next.get();
  }

  // s_ptr stays put and becomes the tail of the reversed sublist. Each step
  // unlinks the node after s_ptr and moves it to just after `before`.
  ListNode<T>* const s_ptr = before->next.get();
  for (auto _ : std::views::indices(f - s)) {
    if !consteval {
      contract_assert(s_ptr->next != nullptr);
    }
    List<T> moved = std::move(s_ptr->next);
    s_ptr->next = std::move(moved->next);
    moved->next = std::move(before->next);
    before->next = std::move(moved);
  }

  return std::move(dummy.next);
}

// Public entry point: takes ownership of the list and returns the new head.
//
// The contracts are checked under GCC's default "enforce" semantic. Checking
// f <= Length(head) walks the list once more. Build with
// -fcontract-evaluation-semantic=ignore to turn the checks off and keep
// strictly one pass.
template <typename T>
[[nodiscard]] List<T> ReverseSublist(List<T>&& head, const int s, const int f)
  pre(1 <= s)
  pre(s <= f)
  pre(f <= Length(head))
  post(r: r != nullptr)
{
  return ReverseSublistUnchecked(std::move(head), s, f);
}

// Passing an lvalue would need a copy of a unique_ptr. This overload turns
// that mistake into a clear compile error.
template <typename T>
List<T> ReverseSublist(const List<T>&, int, int) =
    delete("ReverseSublist takes ownership of the list: pass std::move(list)");

// ---------- building and reading lists ----------

// The name of a type as a string, using reflection.
template <typename T>
consteval std::string_view TypeName() {
  return std::meta::display_string_of(^^T);
}

// MakeList(2, 5, 7): the element type is the type of the first argument.
template <typename... Ts>
  requires(sizeof...(Ts) > 0)
constexpr auto MakeList(Ts... values) {
  using T = Ts...[0];  // (in the body: GCC 16 can't mangle it in a signature)
  static_assert((std::same_as<Ts, T> && ...),
                std::string("MakeList: every value must have type ") +
                    std::string(TypeName<T>()));

  List<T> head;
  ListNode<T>* tail = nullptr;
  for (T v : {values...}) {
    auto node = std::make_unique<ListNode<T>>(v, nullptr);
    auto* raw = node.get();
    (tail ? tail->next : head) = std::move(node);
    tail = raw;
  }
  return head;
}

// Unpacks a std::array into separate values and forwards them to MakeList.
template <typename T, std::size_t N>
constexpr List<T> FromArray(const std::array<T, N>& arr) {
  auto [... xs] = arr;
  return MakeList(xs...);
}

template <typename T, std::size_t N>
constexpr List<T> FromRange(const std::inplace_vector<T, N>& values) {
  List<T> head;
  for (const T& v : values | std::views::reverse) {
    head = std::make_unique<ListNode<T>>(v, std::move(head));
  }
  return head;
}

// inplace_vector has no heap allocation, so its result can be stored in a
// constexpr variable, which a std::vector can't.
template <std::size_t N, typename T>
constexpr std::inplace_vector<T, N> ToValues(const List<T>& head) {
  std::inplace_vector<T, N> out;
  for (auto* p = head.get(); p; p = p->next.get()) out.push_back(p->data);
  return out;
}

template <typename T>
void PrintList(const List<T>& head) {
  for (auto* p = head.get(); p; p = p->next.get())
    std::print("{}{}", p->data, p->next ? " -> " : "");
  std::println("{}", head ? "" : "(empty)");
}

// ---------- tests ----------

inline constexpr std::size_t kMaxLen = 8;

struct Case {
  std::inplace_vector<int, kMaxLen> values;
  int s;
  int f;
};

// Reference model built from views:
// prefix + reversed(middle) + suffix.
constexpr auto Expected(const Case& c) {
  std::span v(c.values);
  return std::views::concat(v.first(c.s - 1),
                            v.subspan(c.s - 1, c.f - c.s + 1) | std::views::reverse,
                            v.subspan(c.f));
}

// Compile-time tests use the unchecked core. Runtime tests use the checked
// ReverseSublist.
template <bool kChecked>
constexpr bool Passes(const Case& c) {
  List<int> list = kChecked
                       ? ReverseSublist(FromRange(c.values), c.s, c.f)
                       : ReverseSublistUnchecked(FromRange(c.values), c.s, c.f);
  return std::ranges::equal(ToValues<kMaxLen>(list), Expected(c));
}

inline constexpr std::array kCases{
    Case{{11, 3, 5, 7, 2}, 2, 4},  // middle
    Case{{1, 2, 3, 4, 5}, 1, 5},   // whole list
    Case{{1, 2, 3, 4, 5}, 1, 3},   // starts at head
    Case{{1, 2, 3, 4, 5}, 3, 5},   // ends at tail
    Case{{1, 2, 3, 4, 5}, 3, 3},   // s == f
    Case{{1, 2}, 1, 2},            // two nodes
    Case{{42}, 1, 1},              // single node
};

// Every case runs at compile time. With a separate static_assert per case,
// a compiler error points to the exact case that failed.
consteval bool AllCasesPassAtCompileTime() {
  template for (constexpr Case c : kCases) {
    static_assert(Passes<false>(c));
  }
  return true;
}
static_assert(AllCasesPassAtCompileTime());

// Prints any aggregate as "{ field=value ... }" by reflecting over its
// members. No per-type printing code is needed.
template <typename S>
void PrintFields(const S& obj) {
  constexpr auto ctx = std::meta::access_context::current();
  std::print("{{");
  template for (constexpr auto m : std::define_static_array(
                    std::meta::nonstatic_data_members_of(^^S, ctx))) {
    std::print(" {}={}", std::meta::identifier_of(m), obj.[:m:]);
  }
  std::print(" }}");
}

// ---------- contract violations ----------

// Replaces the default handler. Under the "enforce" semantic, the program
// still terminates after this returns.
void handle_contract_violation(const std::contracts::contract_violation& v) {
  std::println(stderr, "contract violated: {}  ({}:{})", v.comment(),
               v.location().file_name(), v.location().line());
  std::breakpoint_if_debugging();  // stops here only when a debugger is attached
}

int main(int argc, char* argv[]) {
  constexpr std::array kDemo{11, 3, 5, 7, 2};
  List<int> list = FromArray(kDemo);
  std::print("Original:             ");
  PrintList(list);

  list = ReverseSublist(std::move(list), 2, 4);
  std::print("Reversed nodes 2..4:  ");
  PrintList(list);

  // Uncommenting this gives the custom message from = delete("..."):
  // list = ReverseSublist(list, 2, 4);

  // The same cases run again at runtime, printed through reflection.
  for (const Case& c : kCases) {
    if (!Passes<true>(c)) {
      std::print("FAILED: ");
      PrintFields(c);
      std::println();
      return 1;
    }
    std::print("ok  ");
    PrintFields(c);
    std::println();
  }
  std::println("All tests passed (at compile time and at runtime).");

  if (argc > 1 && std::string_view(argv[1]) == "--violate") {
    std::println("\nCalling ReverseSublist(list, 4, 2), which breaks pre(s <= f)...");
    std::fflush(stdout);  // the program aborts next, so print this first
    list = ReverseSublist(std::move(list), 4, 2);
  }
}
