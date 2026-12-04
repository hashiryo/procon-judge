#pragma once
#include "pj.hpp"
#include "neo/base/ds/range/segtree/Sum.hpp"
#include "neo/base/ds/seq/FoldableDeque.hpp"
// 両端に足し、両端から消し、添字で引く列を、NeoLibrary の FoldableDeque (両端キュー) で持つ。
// 積は使わないが、モノイドは和を渡す。値は long long なので、途中で持つ和 (Q * 10^9 まで) も
// int の範囲を超えない。
struct Solver {
  const std::vector<std::array<int, 2>> &queries;
  FoldableDeque<monoid::Sum<long long>> dq;
  std::vector<int> ans;

  explicit Solver(const std::vector<std::array<int, 2>> &qs) : queries(qs) {
    dq.reserve((int)qs.size());  // 列はクエリの数より長くならない
    ans.reserve(qs.size());
  }

  void run() {
    for (const auto &e : queries) {
      switch (e[0]) {
        case 0:  // 先頭に x を足す
          dq.push_front(e[1]);
          break;
        case 1:  // 末尾に x を足す
          dq.push_back(e[1]);
          break;
        case 2:  // 先頭を消す
          dq.pop_front();
          break;
        case 3:  // 末尾を消す
          dq.pop_back();
          break;
        default:  // a_i を出す
          ans.push_back((int)dq[e[1]]);
          break;
      }
    }
  }

  const std::vector<int> &answers() const { return ans; }
};
