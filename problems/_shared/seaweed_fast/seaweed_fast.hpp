#pragma once
// 順列の seaweed を行列の積の doubling (ant の掃き取り) で作る試作の核。
// 分割統治の unit-Monge の積 (seaweed.hpp) より速く、N = 10^5 で 1.7 倍ほどだった (手元の M2)。
// 作り方は procon-judge の yosupo_382253.hpp (Library Checker の提出 382253) と同じで、
// ここでは順列 (0..N-1) 専用にして、行だけを返す形にした。
//
// 返す行 row の値は 1 以上 N 以下 (行の位置 + 1) か 0 (糸が無い) で、
//   LIS(P[l, r)) = #{i in [0, r) : row[i] <= l} - l
// が成り立つ。0 の個数は接頭辞の LIS に等しいので、数え上げでは 0 も 1 つの値として数える。
#include <algorithm>
#include <numeric>
#include <vector>

namespace seaweed_fast_impl {

using vi = std::vector<int>;

// 順列 p の seaweed の行。値は 1 以上 n 以下 (位置 + 1) か 0 (糸が無い)。
inline vi build(const vi &p) {
  const int n = (int)p.size();
  vi a(n);
  std::iota(a.begin(), a.end(), 0);
  std::sort(a.begin(), a.end(), [&](int l, int r) { return p[l] == p[r] ? l < r : p[l] < p[r]; });

  vi reca(n), recb(n), res(n, -1), buff(n), ida(n), idb(n);
  std::vector<bool> s(n);

  // 2 つの braid を 1 つに統合する (ant の掃き取り)。
  auto subsolve = [&](int l, int m, int r) -> void {
    for (int i = l, j = m, k = l; i < m || j < r; ++k) {
      if (j == r || (i < m && reca[ida[i]] > reca[ida[j]])) buff[k] = ida[i++];
      else buff[k] = ida[j++];
    }
    std::copy(buff.begin() + l, buff.begin() + r, ida.begin() + l);
    std::fill(s.begin() + l, s.begin() + m, true);
    std::fill(s.begin() + m, s.begin() + r, false);
    int x = l;
    for (int i = l, j = m, k = l; i < m || j < r; ++k) {
      if (j == r || (i < m && recb[idb[i]] < recb[idb[j]])) {
        if (s[idb[i]]) {
          res[idb[i]] = recb[idb[i]];
          s[idb[i]] = false;
          buff[k] = idb[i++];
        } else {
          while (!s[ida[x]]) ++x;
          res[ida[x]] = recb[idb[i]];
          s[ida[x]] = false;
          buff[k] = ida[x];
          ++i;
        }
      } else {
        if (reca[idb[j]] >= reca[ida[x]]) {
          res[idb[j]] = recb[idb[j]];
          buff[k] = idb[j++];
        } else {
          s[idb[j]] = true;
          while (!s[ida[x]]) ++x;
          res[ida[x]] = recb[idb[j]];
          s[ida[x]] = false;
          buff[k] = ida[x];
          ++j;
        }
      }
    }
    std::copy(buff.begin() + l, buff.begin() + r, idb.begin() + l);
    std::copy(res.begin() + l, res.begin() + r, recb.begin() + l);
  };

  auto seaweed_prod = [&](int l, int r) -> void {
    std::iota(ida.begin() + l, ida.begin() + r, l);
    std::iota(idb.begin() + l, idb.begin() + r, l);
    for (int b = 1; b < r - l; b <<= 1)
      for (int i = l + b; i < r; i += 2 * b) subsolve(i - b, i, std::min(i + b, r));
    std::fill(res.begin() + l, res.begin() + r, -1);
    for (int i = l; i < r; ++i)
      if (recb[i] < r) res[recb[i]] = reca[i];
  };

  auto solve = [&](int l, int m, int r) -> void {
    for (int i = l, j = m, k = l; i < m || j < r; ++k) {
      if (j == r || (i < m && a[i] < a[j])) {
        ida[i] = k;
        buff[k] = a[i++];
      } else {
        ida[j] = k;
        buff[k] = a[j++];
      }
    }
    std::copy(buff.begin() + l, buff.begin() + r, a.begin() + l);
    std::fill(recb.begin() + l, recb.begin() + r, r);
    for (int i = l; i < m; ++i) {
      reca[ida[i]] = ~res[i] ? ida[res[i]] : -1;
      recb[ida[i]] = ida[i];
    }
    for (int i = m; i < r; ++i) {
      reca[ida[i]] = ida[i];
      if (~res[i]) recb[ida[res[i]]] = ida[i];
    }
    seaweed_prod(l, r);
  };

  for (int b = 1; b < n; b <<= 1)
    for (int i = b; i < n; i += 2 * b) solve(i - b, i, std::min(i + b, n));
  for (int i = 0; i < n; ++i) ++res[i];
  return res;
}

}  // namespace seaweed_fast_impl
