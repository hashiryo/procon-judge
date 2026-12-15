#pragma once
// NeoLibrary の QueueUndo と UndoablePotentializedUnionFind<bool> で尺取りする。
// 辺を 1 本ずつ足すのは後ろ、除く区間の右端を進めるときは一番古い辺を消すので、足すことと一番古い要素を
// 消すことだけができるキューで足りる。奇閉路の有無は、同じ色どうしを結ぶ辺が出たら端点を目印の頂点 n に
// つないで覚え、目印が孤立していれば二部とする。
// f(l) を「辺 l から除いて二部になる最小の r (無ければ m + 1)」とすると、f は l について単調なので、
// 尺取りで全 l の f を求めてから、問いに答える。
#include <utility>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/set/UndoablePotentializedUnionFind.hpp"
#include "neo/base/engine/query/QueueUndo.hpp"

struct Solver {
  int n;
  explicit Solver(int n_) : n(n_) {}
  std::vector<char> run(const std::vector<std::pair<int, int>>& edges, const std::vector<std::pair<int, int>>& queries) {
    const int m = (int)edges.size();
    UndoablePotentializedUnionFind<bool> uf(n + 1);  // 頂点 n を目印にする
    auto add = [this](UndoablePotentializedUnionFind<bool>& s, const std::pair<int, int>& e) {
      if (s.unite(e.first, e.second, true) == 2) s.unite(e.first, n, false);
    };
    QueueUndo qu(uf, add);
    for (const auto& e : edges) qu.push(e);  // 最初は全部の辺を載せる
    std::vector<int> f(m + 1, m + 1);
    int r = 0;
    for (int l = 0; l < m; ++l) {
      if (l > 0) qu.push(edges[l - 1]);  // 除く区間の左端を 1 つ進める
      while (r < m && uf.size(n) != 1) qu.pop(), ++r;  // 二部になるまで右端を進める
      f[l] = (uf.size(n) == 1) ? r : m + 1;
    }
    std::vector<char> ans;
    ans.reserve(queries.size());
    for (const auto& q : queries) {
      // 辺 l から r までを除いた残りが二部でない (奇閉路がある) か。
      ans.push_back(f[q.first] > q.second + 1 ? 1 : 0);
    }
    return ans;
  }
};
