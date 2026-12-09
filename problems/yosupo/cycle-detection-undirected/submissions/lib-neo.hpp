#pragma once
#include <utility>
#include "pj.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/graph/adjacency.hpp"
// 無向グラフの閉路を 1 つ見つける。隣接は NeoLibrary の adjacency_arc (both) で組み、辺の番号も一緒に持つ。
// 深さ優先の走査は提出の中に書く。多重辺があるので、親は頂点ではなく「入ってきた辺の番号」で除く。
// いま道の上にある頂点へ戻る辺を見つけたら、その頂点から今の頂点までの木の辺を逆向きに並べ、
// 最後にその辺を足す。
struct Solver {
  int n;
  CSR<Arc> adj;
  std::vector<int> vs, es;

  Solver(int n_, const std::vector<int> &u, const std::vector<int> &v) : n(n_) {
    EdgeList g(n_);
    g.es.reserve(u.size());
    for (std::size_t i = 0; i < u.size(); ++i) g.add_edge(u[i], v[i]);
    adj = adjacency_arc(n, g.es, Dir::both);
  }

  void run() {
    vs.clear(), es.clear();
    std::vector<signed char> col(n, 0);
    std::vector<int> par(n, -1), pe(n, -1), it(n, 0), st;
    st.reserve(n);
    for (int s = 0; s < n; ++s) {
      if (col[s]) continue;
      col[s] = 1;
      st.push_back(s);
      it[s] = 0;
      while (!st.empty()) {
        const int x = st.back();
        const auto ar = adj[x];
        int &e = it[x];
        if (e == (int)ar.size()) {
          col[x] = 2;
          st.pop_back();
          continue;
        }
        const Arc a = ar[e++];
        if (a.id == pe[x]) continue;  // 入ってきた辺は除く (多重辺は残す)
        const int y = a.to;
        if (col[y] == 0) {
          col[y] = 1;
          par[y] = x;
          pe[y] = a.id;
          it[y] = 0;
          st.push_back(y);
        } else if (col[y] == 1) {
          // y から x までの木の辺を逆向きに並べ、最後に a.id を足す。
          std::vector<int> vv, ee;
          for (int t = x; t != y; t = par[t]) vv.push_back(t), ee.push_back(pe[t]);
          vv.push_back(y);
          ee.push_back(a.id);  // ee[i] が vv[i] と vv[i+1] を結ぶ。最後が vv.back() と vv[0]。
          vs = std::move(vv), es = std::move(ee);
          return;
        }
      }
    }
  }

  const std::vector<int> &vertex() const { return vs; }
  const std::vector<int> &edge() const { return es; }
};
