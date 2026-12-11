#pragma once
#include <utility>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/set/DoubleEndedPriorityQueue.hpp"
// 両端から取り出せる優先度付きキューをそのまま使う。値の座標圧縮も、値ごとの個数の配列も要らない。
// 初期の s を入れるのは構築 (計測区間の外) で、クエリは届いた順に処理する。
struct Solver {
  DoubleEndedPriorityQueue<long long> q;
  std::vector<int> type;
  std::vector<long long> x;
  std::vector<long long> ans;

  Solver(int, std::vector<long long> s, std::vector<int> type_,
         std::vector<long long> x_)
      : type(std::move(type_)), x(std::move(x_)) {
    for (long long v : s) q.push(v);
  }

  void run() {
    ans.reserve(type.size());
    for (std::size_t i = 0; i < type.size(); ++i) {
      if (type[i] == 0)
        q.push(x[i]);
      else if (type[i] == 1)
        ans.push_back(q.pop_min());
      else
        ans.push_back(q.pop_max());
    }
  }

  const std::vector<long long> &answer() const { return ans; }
};
