#pragma once
// NeoLibrary の RandomizedOnlineDynamicBipartiteness で尺取りする。今の lib-neo.hpp は QueueUndo を使う形で、
// 足すことと一番古い辺を消すことだけができるキューに載せている。こちらは辺を番号で消せるので、除く区間の
// 左端と右端の 2 つの指をそのまま動かし、足していた辺を戻すときも同じ構造に link し直す。
// f(l) を「辺 l から除いて二部になる最小の r (無ければ m + 1)」とすると、f は l について単調なので、
// 尺取りで全 l の f を求めてから、問いに答える。
#include <utility>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/graph/RandomizedOnlineDynamicBipartiteness.hpp"

struct Solver {
  int n;
  explicit Solver(int n_) : n(n_) {}
  std::vector<char> run(const std::vector<std::pair<int, int>>& edges, const std::vector<std::pair<int, int>>& queries) {
    const int m = (int)edges.size();
    RandomizedOnlineDynamicBipartiteness f(n);
    std::vector<int> id(std::size_t(m), -1);
    std::vector<char> present(std::size_t(m), 1);
    for (int i = 0; i < m; ++i) id[i] = f.link(edges[i].first, edges[i].second);
    std::vector<int> lim(std::size_t(m), m + 1);
    int r = 0;
    for (int l = 0; l < m; ++l) {
      if (l > 0 && !present[l - 1]) {
        id[l - 1] = f.link(edges[l - 1].first, edges[l - 1].second);
        present[l - 1] = 1;
      }
      while (r < m && !f.bipartite()) {
        f.cut(id[r]);
        present[r] = 0;
        ++r;
      }
      lim[l] = f.bipartite() ? r : m + 1;
    }
    std::vector<char> ans;
    ans.reserve(queries.size());
    for (const auto& q : queries) {
      // 辺 l から r までを除いた残りに奇閉路があるか。
      ans.push_back(lim[q.first] > q.second + 1 ? 1 : 0);
    }
    return ans;
  }
};
