// LeetCode 3020. Find the Maximum Number of Elements in Subset (Medium)
//
// Select a subset of nums that can be arranged as
//   [x, x^2, x^4, ..., x^(k/2), x^k, x^(k/2), ..., x^4, x^2, x]
// (k is any non-negative power of 2) and return its maximum size.
//
// Idea: every value except the peak is used twice (once going up, once
// coming down). For each starting value x, climb x -> x^2 -> x^4 ... while a
// pair is available, then pick a peak. The value 1 is special because
// 1^2 == 1: any odd number of 1s works.
//
// Time: O(n log log M) (each chain is at most ~5 squarings before 1e9).
// Space: O(n) for the counts.
//
// Build & run the tests:
//   g++ -std=c++17 -Wall -Wextra 3020_maximum_elements_in_subset.cpp && ./a.out

#include <algorithm>
#include <cstdio>
#include <unordered_map>
#include <vector>

using namespace std;

class Solution {
public:
    int maximumLength(vector<int>& nums) {
        // value -> how many times it appears. long long because values
        // get squared later and can exceed the int range.
        unordered_map<long long, int> cnt;
        for (int v : nums) cnt[v]++;

        // Special case: all 1s, need an odd count (pairs + one peak).
        int ones = cnt.count(1) ? cnt[1] : 0;
        int best = (ones % 2 == 1) ? ones : max(ones - 1, 0);

        // x0 is the starting value (a const key of the map); x walks the chain.
        for (auto& [x0, _] : cnt) {
            if (x0 == 1) continue;  // 1*1 == 1 would loop forever.
            long long x = x0;
            int len = 0;
            // Climb while there is a pair of x.
            while (cnt.count(x) && cnt[x] >= 2) {
                len += 2;
                x = x * x;               // up to 1e18, fits in long long
                if (x > 1'000'000'000LL) break;  // larger than any nums[i]
            }
            // Peak: x itself if present, otherwise reuse one from the last pair.
            if (x <= 1'000'000'000LL && cnt.count(x)) len += 1;
            else                                      len -= 1;
            best = max(best, len);
        }
        return best;
    }
};

int main() {
    struct Test {
        vector<int> nums;
        int expected;
        const char* why;
    };
    const vector<Test> tests = {
        {{5, 4, 1, 2, 2}, 3, "LeetCode example 1: [2, 4, 2]"},
        {{1, 3, 2, 4}, 1, "LeetCode example 2: any single element"},
        {{1, 1, 2, 2, 4, 16, 3}, 3, "only one 4, so 16 can't be used: [2, 4, 2]"},
        {{2, 2, 4, 4, 16}, 5, "full chain: [2, 4, 16, 4, 2]"},
        {{2, 2, 4, 4}, 3, "16 missing, one 4 becomes the peak: [2, 4, 2]"},
        {{1, 1, 1, 1}, 3, "even count of 1s, drop one: [1, 1, 1]"},
        {{1, 1, 1, 1, 1}, 5, "odd count of 1s, use all"},
        {{1, 1, 1, 1, 2}, 3, "1s beat the single 2"},
        {{100000, 100000}, 1, "square exceeds 1e9, keep one as peak"},
        {{3, 5}, 1, "no pairs at all"},
    };

    int failed = 0;
    for (const auto& t : tests) {
        vector<int> nums = t.nums;  // maximumLength takes a non-const reference
        const int got = Solution().maximumLength(nums);
        const bool ok = (got == t.expected);
        if (!ok) ++failed;
        printf("%s expected %d, got %d  (%s)\n", ok ? "PASS" : "FAIL",
               t.expected, got, t.why);
    }
    printf("\n%zu tests, %d failed\n", tests.size(), failed);
    return failed == 0 ? 0 : 1;
}
