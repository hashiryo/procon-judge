#pragma once
// 出どころ: Library Checker の提出 382253 (作者 t98slider、https://judge.yosupo.jp/submission/382253、0.209 s、C++20)。
// 区間 LIS の Library Checker の C++ の提出のうち、先のクエリを読まずに 1 問ずつ答える形 (オンライン) の最速。
// もっと速い 331206 (0.164 s) と 393940 (0.201 s) は、右端の順に並べて掃くオフラインの算法で、
// クエリを 1 つずつ渡すこのハーネスの形では書けない (report.md を見ること)。
//
// 中身: Tiskin の seaweed を doubling (ant の掃き取りつき) で作り、17 bit の wavelet matrix で
// [0, r) の l + 1 未満の数を数える。B = 17 は値域が 2^17 未満 (N <= 10^5) を前提にする。
// 写したときに変えた所: 入出力 (fio と main) を外し、ハーネスの Solver の口 (構築と query) に合わせた。
// 算法とデータ構造はそのまま。a[i] は 0..n-1 の順列なので、元のコードの並べ替えは値の順をそのまま使う。
#include <algorithm>
#include <numeric>
#include <vector>

#include "pj.hpp"

namespace yosupo_382253_impl {

template <class T, class Compare = std::less<T>>
struct static_range_lis {
 private:
  static constexpr int B = 17;
  struct Wavelet {
    struct BitVector {
      using u64 = unsigned long long;
      std::vector<u64> b;
      std::vector<int> s;
      void build(int n) { b.assign((n >> 6) + 2, 0); s.assign((n >> 6) + 2, 0); }
      void set(int i) { b[i >> 6] |= 1ULL << (i & 63); }
      void init() {
        for (int i = 0; i + 1 < (int)b.size(); i++) s[i + 1] = s[i] + __builtin_popcountll(b[i]);
      }
      int rank1(int i) { return s[i >> 6] + __builtin_popcountll(b[i >> 6] & ~(~0ULL << (i & 63))); }
      int rank0(int i) { return i - rank1(i); }
    };
    int n;
    int z[B];
    BitVector data[B];
    Wavelet(std::vector<int> v) : n((int)v.size()) {
      std::vector<int> vl, vr;
      vl.reserve(n);
      vr.reserve(n);
      for (int k = B - 1; k >= 0; k--) {
        data[k].build(n);
        vl.clear();
        vr.clear();
        for (int i = 0; i < n; i++) {
          if ((v[i] >> k) & 1) {
            data[k].set(i);
            vr.push_back(v[i]);
          } else {
            vl.push_back(v[i]);
          }
        }
        data[k].init();
        z[k] = (int)vl.size();
        v.swap(vl);
        v.insert(v.end(), vr.begin(), vr.end());
      }
    }
    // [l, r) 内で値 < x の個数
    int count_lt(int l, int r, int x) {
      int res = 0;
      for (int k = B - 1; k >= 0; k--) {
        int l0 = data[k].rank0(l), r0 = data[k].rank0(r);
        if ((x >> k) & 1) {
          res += r0 - l0;
          l += z[k] - l0;
          r += z[k] - r0;
        } else {
          l = l0;
          r = r0;
        }
      }
      return res;
    }
  };

  Wavelet wv;

  // seaweed 置換を構築（doubling による unit-Monge 積）
  static std::vector<int> seaweed_doubling(const std::vector<T> &v) {
    int n = (int)v.size();
    std::vector<int> a(n);
    std::iota(a.begin(), a.end(), 0);
    std::sort(a.begin(), a.end(), [&](int l, int r) { return v[l] == v[r] ? l < r : Compare()(v[l], v[r]); });

    std::vector<int> reca(n), recb(n), res(n, -1), buff(n), ida(n), idb(n);
    std::vector<bool> s(n);

    // 2 つの braid を 1 つに統合（ant の掃き取り）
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

 public:
  static_range_lis(const std::vector<T> &v) : wv(seaweed_doubling(v)) {}
  int query(int l, int r) { return wv.count_lt(0, r, l + 1) - l; }
};

}  // namespace yosupo_382253_impl

struct Solver {
  yosupo_382253_impl::static_range_lis<int> lis;

  explicit Solver(const std::vector<int> &p) : lis(p) {}

  int query(int l, int r) { return lis.query(l, r); }
};
