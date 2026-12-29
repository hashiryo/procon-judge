#pragma once
// ライブラリを読む提出が共有する下ごしらえ。
// 単語の先頭 3 文字と末尾 3 文字を頂点、単語を辺 u -> v とする有向グラフを作る。比べたいのは後退解析だけなので、
// ここは計測区間の外で呼ばれる。3 文字は英小文字と英大文字の 52^3 = 140608 通りしかないので、表で頂点の番号を引く。
#include "pj.hpp"

struct ShiritoriGraph {
  int n = 0;                     // 頂点 (3 文字の列) の数
  vector<array<int, 2>> edges;   // 辺 u -> v (単語 1 つが 1 本。同じ両端の辺が重複することがある)
  vector<int> suffix;            // 単語 i が末尾 3 文字の頂点。単語 i を言ったあとの局面で、次は相手の手番
};

inline int shiritori_code(char c) { return c >= 'a' ? c - 'a' : c - 'A' + 26; }

inline ShiritoriGraph build_shiritori_graph(const vector<string> &s) {
  constexpr int ALPHA = 52;
  vector<int> id(ALPHA * ALPHA * ALPHA, -1);
  ShiritoriGraph g;
  g.edges.reserve(s.size());
  g.suffix.resize(s.size());
  auto node = [&](const string &w, int pos) {
    const int c = (shiritori_code(w[pos]) * ALPHA + shiritori_code(w[pos + 1])) * ALPHA + shiritori_code(w[pos + 2]);
    if (id[c] < 0) id[c] = g.n++;
    return id[c];
  };
  for (size_t i = 0; i < s.size(); ++i) {
    const int u = node(s[i], 0), v = node(s[i], int(s[i].size()) - 3);
    g.edges.push_back({u, v});
    g.suffix[i] = v;
  }
  return g;
}
