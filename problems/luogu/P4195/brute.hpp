#pragma once
#include <array>
#include <vector>
// pj testdata crosscheck の愚直解。a^x mod p を x = 0, 1, 2, ... と順に作り、最初に b に
// 当たる x を返す。a^x mod p の列は、p の素因数の分を吸収したあと周期 p 以下で回るので、
// 2p + 64 まで見れば、解があるなら見つかる。
// seed 1000 以上が出す p <= 5000 の入力だけで使う。
inline long long p4195_brute_one(unsigned long long a, unsigned long long p, unsigned long long b) {
  if (p == 1) return 0;
  a %= p, b %= p;
  unsigned long long v = 1;
  for (unsigned long long x = 0; x <= 2 * p + 64; ++x) {
    if (v == b) return (long long)x;
    v = (unsigned __int128)v * a % p;
  }
  return -1;
}
// 提出と同じ口。各問い a^x ≡ b (mod p) の最小の非負の x、無ければ -1。
inline std::vector<long long> run(const std::vector<std::array<unsigned long long, 3>>& qs) {
  std::vector<long long> r;
  r.reserve(qs.size());
  for (const auto& q : qs) r.push_back(p4195_brute_one(q[0], q[1], q[2]));
  return r;
}
