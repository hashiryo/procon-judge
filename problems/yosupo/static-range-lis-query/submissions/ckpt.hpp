#pragma once
// PrefixSubstringLCS (NeoLibrary の neo/algo/count/string/PrefixSubstringLCS.hpp) の控えの数え方を、
// seaweed の 1 本の行 (順列) に当てた版。核は problems/_shared/seaweed_ckpt/ckpt.hpp に置いた。
//
// 答えは LIS(P[l, r)) = (r - l) - #{i in [l, N) : row[i] < r} で、row は _shared/seaweed で作る。
// #{i in [l, N) : row[i] < r} は、全体の #{i : row[i] < r} から #{i < l : row[i] < r} を引いて
// 求める。行の値 N (糸の無い所) はどの r <= N よりも小さくない。
#include <vector>

#include "pj.hpp"
#include "_shared/seaweed/seaweed.hpp"
#include "_shared/seaweed_ckpt/ckpt.hpp"

struct Solver {
  int n;
  seaweed_ckpt_impl::Ckpt ck;
  std::vector<int> less_total;  // less_total[r] = #{j : row[j] < r}

  explicit Solver(const std::vector<int> &p)
      : n((int)p.size()), ck(seaweed_impl::build(p)), less_total(n + 1, 0) {
    // 行の値は N 未満ならたかだか 1 回ずつ出るので、値 x が行に出るか (pos[x] < n) を数べばよい。
    for (int x = 0; x < n; ++x) less_total[x + 1] = less_total[x] + (ck.pos[x] < n);
  }

  int query(int l, int r) { return (r - l) - (less_total[r] - ck.count_less_prefix(r, l)); }
};
