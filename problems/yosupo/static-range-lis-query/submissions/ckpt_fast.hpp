#pragma once
// PrefixSubstringLCS の控えの数え方 (problems/_shared/seaweed_ckpt/ckpt.hpp) を、
// doubling の seaweed (problems/_shared/seaweed_fast/seaweed_fast.hpp) の行に当てた版。
// ckpt.hpp と同じ数え方で、行の作り方だけを速い形に替えたもの。
//
// 速い形の行 row は、値が 1 以上 N 以下 (位置 + 1) か 0 (糸が無い) で、
//   LIS(P[l, r)) = #{i in [0, r) : row[i] <= l} - l
// が成り立つ。0 は接頭辞の LIS に等しい個数あり、これも数える。0 を N に直した行 w を作ると、
// 右辺は (#{j < r : row[j] = 0}) + #{j < r : w[j] < l} - l になる。
#include <vector>

#include "pj.hpp"
#include "_shared/seaweed_fast/seaweed_fast.hpp"
#include "_shared/seaweed_ckpt/ckpt.hpp"

struct Solver {
  int n;
  seaweed_ckpt_impl::Ckpt ck;  // 0 を N に直した行 w の上の控え

  explicit Solver(const std::vector<int> &p) : n((int)p.size()), ck(to_partial(p)) {}

  static std::vector<int> to_partial(const std::vector<int> &p) {
    std::vector<int> row = seaweed_fast_impl::build(p);
    for (int &v : row) v = v ? v - 1 : (int)p.size();
    return row;
  }

  int query(int l, int r) {
    const int zeros = ck.absent_prefix[r];  // 速い形の行 w では、糸の無い所が N になっている
    return zeros + ck.count_less_prefix(l, r) - l;
  }
};
