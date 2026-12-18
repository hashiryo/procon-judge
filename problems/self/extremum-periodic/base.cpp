// 周期数列の極小点と極大点を求める (自作、評価回数の予算つき)。
//
// 提出は次の 4 本を実装する。
//   template <class F> auto periodic_local_min(const F& f, long long n);   // (添字, f(添字))
//   template <class F> auto periodic_local_max(const F& f, long long n);   // (添字, f(添字))
//   template <class Less> long long periodic_local_min_by(const Less& less, long long n);
//   template <class Less> long long periodic_local_max_by(const Less& less, long long n);
//
// f(j) は周期 n の数列の値 (j は 0 以上 n 未満)、less(i, j) は f(i) < f(j) を返す。
// ハーネスは返した添字が極小点 a[i-1] >= a[i] <= a[i+1] (極大点は不等号を逆にしたもの、
// 添字は n を法とする) を満たすことと、値が a[i] と一致することを確かめる。探索 1 回あたりの
// f か less の呼び出し回数が 4 log2 n + 10 を超えたら落とす。答えは一意でないので、
// 4 本とも正しければ "ok" とだけ出す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  long long n;
  must_scan(scanf("%lld", &n), 1);
  vector<long long> a(n);
  for (auto &x : a) must_scan(scanf("%lld", &x), 1);

  // ceil(log2 n)。n = 1 なら 0。
  long long lg = 0;
  for (long long x = n; x > 1; x = (x + 1) / 2) ++lg;
  const long long budget = 4 * lg + 10;

  long long calls = 0;
  bool in_range = true;
  auto f = [&](long long i) -> long long {
    if (i < 0 || n <= i) {
      in_range = false;
      return 0;
    }
    ++calls;
    return a[i];
  };
  auto less = [&](long long i, long long j) -> bool {
    if (i < 0 || n <= i || j < 0 || n <= j) {
      in_range = false;
      return false;
    }
    ++calls;
    return a[i] < a[j];
  };
  // 周期 n の添字で読む。i は -1 から n までしか渡さない。
  auto at = [&](long long i) { return a[(i % n + n) % n]; };
  auto is_min = [&](long long i) { return at(i - 1) >= at(i) && at(i) <= at(i + 1); };
  auto is_max = [&](long long i) { return at(i - 1) <= at(i) && at(i) >= at(i + 1); };

  const char *status = "ok";
  auto fail = [&](const char *s) {
    if (strcmp(status, "ok") == 0) status = s;
  };

  const auto t0 = chrono::steady_clock::now();
  {
    calls = 0, in_range = true;
    auto [i, v] = periodic_local_min(f, n);
    if (!in_range) fail("min_range");
    else if (calls > budget) fail("min_eval");
    else if (i < 0 || n <= i) fail("min_index");
    else if (v != a[i]) fail("min_value");
    else if (!is_min(i)) fail("min_local");
  }
  {
    calls = 0, in_range = true;
    auto [i, v] = periodic_local_max(f, n);
    if (!in_range) fail("max_range");
    else if (calls > budget) fail("max_eval");
    else if (i < 0 || n <= i) fail("max_index");
    else if (v != a[i]) fail("max_value");
    else if (!is_max(i)) fail("max_local");
  }
  {
    calls = 0, in_range = true;
    const long long i = periodic_local_min_by(less, n);
    if (!in_range) fail("min_by_range");
    else if (calls > budget) fail("min_by_eval");
    else if (i < 0 || n <= i) fail("min_by_index");
    else if (!is_min(i)) fail("min_by_local");
  }
  {
    calls = 0, in_range = true;
    const long long i = periodic_local_max_by(less, n);
    if (!in_range) fail("max_by_range");
    else if (calls > budget) fail("max_by_eval");
    else if (i < 0 || n <= i) fail("max_by_index");
    else if (!is_max(i)) fail("max_by_local");
  }
  const auto t1 = chrono::steady_clock::now();

  puts(status);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
