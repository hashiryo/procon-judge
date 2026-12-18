#pragma once
#include <utility>
#include <vector>
// 愚直解 (pj testdata crosscheck 用)。値を全部引き、O(n) で極小点と極大点を探す。
// ハーネスの予算 (4 log2 n + 10 回) に収まるよう、crosscheck は n <= 12 の小さな入力だけを使う。
template <class F> auto periodic_local_min(const F &f, long long n) {
  using T = std::decay_t<decltype(f(0LL))>;
  std::vector<T> v(n);
  for (long long i = 0; i < n; ++i) v[i] = f(i);
  for (long long i = 0; i < n; ++i) {
    if (v[(i + n - 1) % n] >= v[i] && v[i] <= v[(i + 1) % n]) return std::pair<long long, T>{i, v[i]};
  }
  return std::pair<long long, T>{0, v[0]};
}

template <class F> auto periodic_local_max(const F &f, long long n) {
  using T = std::decay_t<decltype(f(0LL))>;
  std::vector<T> v(n);
  for (long long i = 0; i < n; ++i) v[i] = f(i);
  for (long long i = 0; i < n; ++i) {
    if (v[(i + n - 1) % n] <= v[i] && v[i] >= v[(i + 1) % n]) return std::pair<long long, T>{i, v[i]};
  }
  return std::pair<long long, T>{0, v[0]};
}

template <class Less> long long periodic_local_min_by(const Less &less, long long n) {
  // f(n-1) >= f(0) から始め、f(i) <= f(i+1) を 1 回ずつ引く。呼ぶ回数は 2n 以下。
  bool prev_ge = !less(n - 1, 0);
  for (long long i = 0; i < n; ++i) {
    const bool cur_le = !less((i + 1) % n, i);
    if (prev_ge && cur_le) return i;
    if (i + 1 < n) prev_ge = !less(i, i + 1);
  }
  return 0;
}

template <class Less> long long periodic_local_max_by(const Less &less, long long n) {
  // f(n-1) <= f(0) から始め、f(i) >= f(i+1) を 1 回ずつ引く。呼ぶ回数は 2n 以下。
  bool prev_le = !less(0, n - 1);
  for (long long i = 0; i < n; ++i) {
    const bool cur_ge = !less(i, (i + 1) % n);
    if (prev_le && cur_ge) return i;
    if (i + 1 < n) prev_le = !less((i + 1) % n, i);
  }
  return 0;
}
