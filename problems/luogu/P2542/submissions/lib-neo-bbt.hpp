#pragma once
#include <algorithm>
#include <array>
#include <map>
#include <utility>
#include <vector>
#include "neo/base/ds/graph/IncrementalBridgeBlockTree.hpp"

// 削除される辺の本数を数え、最後のグラフ (削除されない辺だけ) で構造を作る。操作を逆順に
// たどり、削除を add_edge に読み替え、クエリは bridges_on_path で答える。
struct Solver {
  int n;
  explicit Solver(int n) : n(n) {}
  static std::pair<int, int> key(int u, int v) { return u < v ? std::pair{u, v} : std::pair{v, u}; }
  std::vector<int> solve(const std::vector<std::array<int, 2>> &edges,
                         const std::vector<std::array<int, 3>> &ops) {
    std::map<std::pair<int, int>, int> del;
    for (const auto &o : ops)
      if (o[0] == 0) ++del[key(o[1], o[2])];
    IncrementalBridgeBlockTree<> st(n);
    for (const auto &e : edges) {
      auto it = del.find(key(e[0], e[1]));
      if (it != del.end() && it->second > 0) --it->second;
      else st.add_edge(e[0], e[1]);
    }
    std::vector<int> ans;
    for (int i = (int)ops.size() - 1; i >= 0; --i) {
      if (ops[i][0] == 0) st.add_edge(ops[i][1], ops[i][2]);
      else ans.push_back(st.bridges_on_path(ops[i][1], ops[i][2]));
    }
    std::reverse(ans.begin(), ans.end());
    return ans;
  }
};
