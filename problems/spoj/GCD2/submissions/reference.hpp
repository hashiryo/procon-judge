#pragma once
#include <string>
#include <vector>

// 期待出力を作る参照実装。B の十進を頭から 1 桁ずつ読み、余りを r = (r * 10 + d) % A で
// 更新する。gcd(A, B) = gcd(A, B mod A) なので、A > 0 ならこの余りと A の gcd を返す。
// A = 0 のときは gcd(0, B) = B をそのまま (先頭の 0 を落として) 返す。
namespace spoj_gcd2_internal {
using u64 = unsigned long long;

inline u64 gcd_u64(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}

inline std::string trim_leading_zeros(const std::string &s) {
  std::size_t p = 0;
  while (p + 1 < s.size() && s[p] == '0') ++p;
  return s.substr(p);
}
}  // namespace spoj_gcd2_internal

inline std::vector<std::string> run(const std::vector<unsigned long long> &as,
                                    const std::vector<std::string> &bs) {
  using namespace spoj_gcd2_internal;
  std::vector<std::string> res;
  res.reserve(as.size());
  for (std::size_t i = 0; i < as.size(); ++i) {
    const std::string b = trim_leading_zeros(bs[i]);
    const u64 a = as[i];
    if (a == 0) {
      res.push_back(b);
      continue;
    }
    u64 r = 0;
    for (char ch : b) r = (r * 10 + (u64)(ch - '0')) % a;
    res.push_back(std::to_string(gcd_u64(a, r)));
  }
  return res;
}
