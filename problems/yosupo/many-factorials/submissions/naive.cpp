#include "pj.hpp"
#include <algorithm>
// 愚直解: それぞれの N を m = min(N, p-1-N) に折り返し (Wilson の定理で N! は m! から作れる)、
// m の小さい順に並べて 1 から順に階乗を掛け、問いの所で答えを控える。折り返した問いは
// 最後に m! の逆元と符号 (-1)^{N+1} で直す。
// Library Checker の naive.cpp は 1 問ずつ 0 から N まで掛けるが、T = 1e5、N < p では
// 1e14 回になって全ケースを確かめられないので、並べ替えて 1 回の走査にした。それでも
// 剰余を取って掛けるだけで、fps の道具は使っていない。
signed main() {
  int T;
  must_scan(scanf("%d", &T), 1);
  vector<u32> n(T);
  for (auto &x : n) must_scan(scanf("%u", &x), 1);

  constexpr unsigned mod = 998244353;
  vector<u32> fold(T);
  vector<char> flip(T);
  for (int i = 0; i < T; ++i) {
    const unsigned r = mod - 1 - n[i];
    flip[i] = n[i] > r;
    fold[i] = flip[i] ? r : n[i];
  }
  vector<u32> ord(T);
  for (int i = 0; i < T; ++i) ord[i] = (u32)i;
  sort(ord.begin(), ord.end(), [&](u32 x, u32 y) { return fold[x] < fold[y]; });

  vector<u32> ans(T);
  unsigned long long cur = 1;  // cur = i!
  unsigned i = 0;
  for (u32 idx : ord) {
    while (i < fold[idx]) cur = cur * ++i % mod;
    ans[idx] = (u32)cur;
  }
  // 折り返した問いは (-1)^{N+1} / m!。
  for (int t = 0; t < T; ++t) {
    if (!flip[t]) continue;
    unsigned long long b = ans[t], e = mod - 2, v = 1;
    while (e) {
      if (e & 1) v = v * b % mod;
      b = b * b % mod;
      e >>= 1;
    }
    ans[t] = (n[t] & 1) ? (u32)v : (u32)(v ? mod - v : 0);
  }
  print_all(ans);
}
