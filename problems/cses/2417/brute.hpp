#pragma once
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。i < j のすべての組の gcd を取り、1 と比べる O(n^2 log A)。
// seed 1000 以上が出す n <= 120 の入力だけで使う。
inline unsigned long long run(const std::vector<unsigned int> &a) {
  unsigned long long ans = 0;
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = i + 1; j < a.size(); ++j) {
      unsigned x = a[i], y = a[j];
      while (y) {
        const unsigned t = x % y;
        x = y, y = t;
      }
      if (x == 1) ++ans;
    }
  return ans;
}
