#pragma once
// 愚直解 (突き合わせ用)。g の冪を 0 から順にたどる。p <= 1009 ほどの小さい入力向け。
#include <vector>
inline std::vector<long long> run(unsigned p, unsigned g, const std::vector<unsigned> &qs) {
  std::vector<long long> ans;
  ans.reserve(qs.size());
  for (unsigned a : qs) {
    unsigned long long cur = 1;
    long long x = 0;
    while (cur != a % p) {
      cur = cur * g % p;
      ++x;
    }
    ans.push_back(x);
  }
  return ans;
}
