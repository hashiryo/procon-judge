#include "pj.hpp"
// 愚直解: a_i = c_1 a_{i-1} + ... + c_d a_{i-d} を 1 項ずつ回す。k が大きいケースは
// 1 項ずつ進むので終わらない (Library Checker の naive.cpp も、大きい入力では
// exit(1) で止めている)。d, k, M が 1000 以下のケース (example、small、zero、
// trailing_zeros) は正しく答える。
signed main() {
  int d;
  long long k;
  int m;
  must_scan(scanf("%d %lld %d", &d, &k, &m), 3);
  vector<u32> a(d), c(d);
  for (auto &x : a) must_scan(scanf("%u", &x), 1);
  for (auto &x : c) must_scan(scanf("%u", &x), 1);

  constexpr unsigned mod = 998244353;
  vector<u32> buf(d);  // 直近の d 項を i % d の位置に持つ
  for (int i = 0; i < d; ++i) buf[i] = a[i];

  vector<u32> res;
  res.reserve(m);
  const long long end = k + m;
  for (long long i = 0; i < end; ++i) {
    if (i >= d) {
      unsigned long long s = 0;
      for (int j = 1; j <= d; ++j) s += (unsigned long long)c[j - 1] * buf[(i - j) % d] % mod;
      buf[i % d] = (u32)(s % mod);
    }
    if (i >= k) res.push_back(i < d ? a[i] : buf[i % d]);
  }
  print_all(res, ' ');
}
