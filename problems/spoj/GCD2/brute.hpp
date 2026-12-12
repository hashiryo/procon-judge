#pragma once
#include <string>
#include <vector>

// pj testdata crosscheck の愚直解。B を 10^9 進の塊に頭から分け、余りを
// r = (r * 10^q + block) % A で更新する (筆算の長除算)。参照実装は 1 桁ずつ、
// こちらは 9 桁ずつ進む。A = 0 のときは B をそのまま返す。
namespace spoj_gcd2_brute {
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

// s を A で割った余り。A <= 40000 なので、r * 10^9 + block は 64 bit に収まる。
inline u64 mod_decimal(const std::string &s, u64 a) {
  const std::size_t len = s.size();
  std::size_t p = 0;
  std::size_t first = len % 9;
  if (first == 0) first = 9;
  u64 r = 0;
  while (p < len) {
    const std::size_t q = p ? 9 : first;
    u64 block = 0, mul = 1;
    for (std::size_t j = 0; j < q; ++j) block = block * 10 + (u64)(s[p + j] - '0'), mul *= 10;
    r = (r * mul + block) % a;
    p += q;
  }
  return r;
}
}  // namespace spoj_gcd2_brute

inline std::vector<std::string> run(const std::vector<unsigned long long> &as,
                                    const std::vector<std::string> &bs) {
  using namespace spoj_gcd2_brute;
  std::vector<std::string> res;
  res.reserve(as.size());
  for (std::size_t i = 0; i < as.size(); ++i) {
    const std::string b = trim_leading_zeros(bs[i]);
    const u64 a = as[i];
    if (a == 0) {
      res.push_back(b);
      continue;
    }
    res.push_back(std::to_string(gcd_u64(a, mod_decimal(b, a))));
  }
  return res;
}
