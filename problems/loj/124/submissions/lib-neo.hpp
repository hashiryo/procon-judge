#pragma once
#include <cstddef>
#include <vector>

#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/multiplicative_table.hpp"

// NeoLibrary の multiplicative_table (奇数だけの線形篩) で σ_k の表を作る提出。
// multiplicative_table は f(p, e) を素数べきごとに 1 回だけ呼ぶので、σ_k(p^e) = 1 + p^k + ... + p^{ek}
// をその場で作る。p^k を素数ごとに持つ表は要らない。表は ZMod<10^9+7> で持ち、最後に 1 から n まで足す。
namespace loj124_neo {
using u64 = unsigned long long;
using u32 = unsigned int;
using Mint = ZMod<1000000007>;
}  // namespace loj124_neo

inline unsigned long long run(unsigned long long n, unsigned long long k) {
  using namespace loj124_neo;
  const u32 N = (u32)n;
  if (N == 0) return 0;
  const std::vector<Mint> sig = multiplicative_table<Mint>(int(N), [k](int p, int e) {
    const Mint g = Mint(p).pow(k);
    Mint s = 1, pw = 1;
    for (int i = 0; i < e; ++i) pw *= g, s += pw;
    return s;
  });
  Mint ans = 0;
  for (u32 i = 1; i <= N; ++i) ans += sig[i];
  return ans.val();
}
