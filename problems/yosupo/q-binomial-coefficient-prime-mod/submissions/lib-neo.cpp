#include "pj.hpp"
// C(n, k)_q mod m (m は素数、q と m は全ケースで固定、T <= 1000000、n < min(m, 10^7))。
//
// neo の QBinomial を ZMod<0> (法を実行時に set_mod で決める型) で作り、q-Lucas の定理で
// 1 問 O(1) で答える。
#include "neo/algo/compute/nt/q_binomial.hpp"
#include "neo/base/core/algebra/ZMod.hpp"

using Z = ZMod<0>;

signed main() {
  int t;
  u32 m, q;
  must_scan(scanf("%d %u %u", &t, &m, &q), 3);
  vector<int> ns(t), ks(t);
  int max_n = 0;
  for (int i = 0; i < t; ++i) must_scan(scanf("%d %d", &ns[i], &ks[i]), 2), max_n = max(max_n, ns[i]);
  Z::set_mod(m);
  QBinomial<Z> qb(max_n, Z(q));
  vector<u32> ans(t);
  for (int i = 0; i < t; ++i) ans[i] = qb(ns[i], ks[i]).val();
  print_all(ans);
  return 0;
}
