#pragma once
#include <utility>
#include <vector>
// 素直な二分探索版 (AtCoder Algorithm Lectures「極値探索アルゴリズム」9.3 節)。
// ハーネスの 4 本の口をそのまま実装する。f の値は添字ごとに 1 回だけ引き、覚えておく。
namespace reference_internal {
inline long long mod(long long i, long long n) { return (i % n + n) % n; }

// comp(i, j) = f(i) < f(j)。f(0) > f(1) なら g(i) = f(1 - i) に写して向きをそろえ、
// g の極小点の添字を返す。
template <class Comp> long long search(const Comp &comp, long long n) {
  if (n == 1) return 0;
  const bool rev = comp(1, 0);
  auto gcomp = [&](long long i, long long j) { return rev ? comp(1 - i, 1 - j) : comp(i, j); };
  long long l = 0, r = n, m;
  while (true) {
    m = (l + r) / 2;
    if (!gcomp(m, m + 1)) break;  // g(m) >= g(m + 1)
    if (gcomp(m, l + 1)) r = m;   // g(l + 1) > g(m)
    else l = m;
  }
  l = m;
  while (r - l > 1) {
    m = (l + r) / 2;
    if (!gcomp(m, m + 1)) l = m;
    else r = m;
  }
  const long long i = r % n;
  return rev ? mod(1 - i, n) : i;
}
}  // namespace reference_internal

template <class F> auto periodic_local_min(const F &f, long long n) {
  using T = std::decay_t<decltype(f(0LL))>;
  if (n == 1) return std::pair<long long, T>{0, f(0)};
  std::vector<T> memo(n);
  std::vector<char> seen(n, 0);
  auto get = [&](long long i) -> T {
    const long long j = reference_internal::mod(i, n);
    if (!seen[j]) seen[j] = 1, memo[j] = f(j);
    return memo[j];
  };
  auto comp = [&](long long i, long long j) { return get(i) < get(j); };
  const long long i = reference_internal::search(comp, n);
  return std::pair<long long, T>{i, get(i)};
}

template <class F> auto periodic_local_max(const F &f, long long n) {
  using T = std::decay_t<decltype(f(0LL))>;
  if (n == 1) return std::pair<long long, T>{0, f(0)};
  std::vector<T> memo(n);
  std::vector<char> seen(n, 0);
  auto get = [&](long long i) -> T {
    const long long j = reference_internal::mod(i, n);
    if (!seen[j]) seen[j] = 1, memo[j] = f(j);
    return memo[j];
  };
  auto comp = [&](long long i, long long j) { return get(j) < get(i); };  // f(i) > f(j)
  const long long i = reference_internal::search(comp, n);
  return std::pair<long long, T>{i, get(i)};
}

template <class Less> long long periodic_local_min_by(const Less &less, long long n) {
  auto comp = [&](long long i, long long j) {
    return less(reference_internal::mod(i, n), reference_internal::mod(j, n));
  };
  return reference_internal::search(comp, n);
}

template <class Less> long long periodic_local_max_by(const Less &less, long long n) {
  auto comp = [&](long long i, long long j) {
    return less(reference_internal::mod(j, n), reference_internal::mod(i, n));
  };
  return reference_internal::search(comp, n);
}
