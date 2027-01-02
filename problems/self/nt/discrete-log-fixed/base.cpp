// 法を固定した離散対数 (自作)。表を作って引く DiscreteLogTable と、問いごとに解く discrete_log を比べる。
//
// 提出は次を実装する。
//   vector<long long> run(unsigned p, unsigned g, const vector<unsigned> &qs);
// p は素数、g はその原始根。qs[i] について g^x ≡ qs[i] (mod p) となる x (0 <= x < p - 1) を返す。
// 入力は「p g T seed」の 1 行で、問いはハーネスが計測の外で seed から作る。
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP
inline u64 sm_next(u64 &s) {
  u64 z = (s += 0x9e3779b97f4a7c15ull);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
  return z ^ (z >> 31);
}
inline u32 mod_pow(u32 b, u64 e, u32 m) {
  u64 r = 1, x = b;
  while (e) {
    if (e & 1) r = r * x % m;
    x = x * x % m;
    e >>= 1;
  }
  return (u32)r;
}
signed main() {
  u32 p, g;
  int t;
  u64 seed;
  must_scan(scanf("%u %u %d %llu", &p, &g, &t, &seed), 4);
  u64 s = seed;
  vector<u32> qs(t);
  for (int i = 0; i < t; ++i) {
    const u64 k = sm_next(s) % u64(p - 1);
    qs[i] = mod_pow(g, k, p);
  }
  auto t0 = chrono::steady_clock::now();
  const vector<long long> ans = run(p, g, qs);
  auto t1 = chrono::steady_clock::now();
  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
  return 0;
}
