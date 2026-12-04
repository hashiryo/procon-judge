#pragma once
// Static Range LIS Query。順列 P の区間 P[l, r) の最長増加部分列の長さを答える。
//
// 半局所 LCS の seaweed を使う。順列 P から seaweed と呼ばれる順列 row を作ると
//   LIS(P[l, r)) = (r - l) - #{i in [l, N) : row[i] < r}
// が成り立つ (Tiskin 2008)。row は値の半分での分割統治と unit-Monge 行列の積で
// O(N log N) に作る (_shared/seaweed/seaweed.hpp)。右辺の数え上げは wavelet matrix で O(log N) で答える。
// 構築 (seaweed と wavelet matrix) とクエリの両方を計測区間に入れる。
//
// 参考文献: A. Tiskin, "Semi-local string comparison: algorithmic techniques and
// applications", Mathematics in Computer Science 1(4), 2008.
#include <algorithm>
#include <cstddef>
#include <vector>

#include "pj.hpp"
#include "_shared/seaweed/seaweed.hpp"

namespace static_range_lis_query_impl {

// 長さ n の列を bit_length bit の値として持ち、[l, r) の key 未満の数を数える。
class wavelet_matrix {
  int n_ = 0;
  int bit_length_ = 0;
  std::vector<std::vector<int>> ones_;  // ones_[p][i] = 段 p で先頭 i 個の 1 の数

 public:
  wavelet_matrix() = default;

  wavelet_matrix(const int bit_length, std::vector<int> a)
      : n_((int)a.size()), bit_length_(bit_length), ones_(bit_length) {
    for (int p = bit_length - 1; p >= 0; --p) {
      ones_[p].assign(n_ + 1, 0);
      std::vector<int> zero, one;
      zero.reserve(n_);
      one.reserve(n_);
      for (int i = 0; i < n_; ++i) {
        const int b = (a[i] >> p) & 1;
        ones_[p][i + 1] = ones_[p][i] + b;
        (b ? one : zero).push_back(a[i]);
      }
      std::copy(zero.begin(), zero.end(), a.begin());
      std::copy(one.begin(), one.end(), a.begin() + zero.size());
    }
  }

  // a[l, r) のうち key 未満の値の数。
  int count_less(const int l, const int r, const int key) const {
    int res = 0, lo = l, hi = r;
    for (int p = bit_length_ - 1; p >= 0; --p) {
      const int ones_l = ones_[p][lo], ones_r = ones_[p][hi];
      const int zeros_l = lo - ones_l, zeros_r = hi - ones_r;
      if ((key >> p) & 1) {
        res += zeros_r - zeros_l;  // この桁が 0 の要素は key より小さい
        const int z = n_ - ones_[p][n_];
        lo = z + ones_l;
        hi = z + ones_r;
      } else {
        lo = zeros_l;
        hi = zeros_r;
      }
    }
    return res;
  }
};

// 順列 p から seaweed の行を作り、wavelet matrix にする。
inline wavelet_matrix convert(const std::vector<int> &p) {
  const int n = (int)p.size();
  std::vector<int> row = seaweed_impl::build(p);
  int bit_length = 0;
  for (int t = n; t > 0; t /= 2) ++bit_length;
  return wavelet_matrix(bit_length, std::move(row));
}

}  // namespace static_range_lis_query_impl

struct Solver {
  int n;
  static_range_lis_query_impl::wavelet_matrix wm;

  explicit Solver(const std::vector<int> &p)
      : n((int)p.size()), wm(static_range_lis_query_impl::convert(p)) {}

  int query(int l, int r) { return (r - l) - wm.count_less(l, n, r); }
};
