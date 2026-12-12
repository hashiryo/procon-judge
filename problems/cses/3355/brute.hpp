#pragma once
#include <array>
#include <cmath>
#include <vector>

// pj testdata crosscheck の愚直解。a <= b <= c を昇順に全探索し、残りが平方数かを
// 整数の平方根で確かめる。seed 1000 以上が出す n <= 3000 の入力だけで使う。
namespace cses3355_brute {
inline unsigned isqrt(unsigned x) {
  unsigned r = (unsigned)std::sqrt((double)x);
  while ((unsigned long long)(r + 1) * (r + 1) <= x) ++r;
  while ((unsigned long long)r * r > x) --r;
  return r;
}
}  // namespace cses3355_brute

inline std::vector<std::array<unsigned, 4>> run(const std::vector<unsigned>& ns) {
  using namespace cses3355_brute;
  std::vector<std::array<unsigned, 4>> out;
  out.reserve(ns.size());
  for (unsigned n : ns) {
    std::array<unsigned, 4> ans{0, 0, 0, 0};
    bool found = false;
    for (unsigned a = 0; a * a <= n && !found; ++a)
      for (unsigned b = a; a * a + b * b <= n && !found; ++b)
        for (unsigned c = b; a * a + b * b + c * c <= n && !found; ++c) {
          const unsigned rem = n - a * a - b * b - c * c;
          const unsigned d = isqrt(rem);
          if (d * d == rem) {
            ans = {a, b, c, d};
            found = true;
          }
        }
    out.push_back(ans);
  }
  return out;
}
