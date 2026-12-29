#pragma once
// 参照実装。NeoLibrary も共通ヘッダも読まないので、ライブラリを直しても期待出力は変わらない。
// 単語の先頭 3 文字と末尾 3 文字を頂点、単語を辺とする有向グラフで、出る辺が無い局面を負けとして、
// 逆向きの辺をたどる幅優先で勝敗を決める。決まらない局面は引き分け。
#include <array>
#include <cstddef>
#include <string>
#include <vector>

struct Solver {
  int n = 0;
  std::vector<std::array<int, 2>> edges;
  std::vector<int> suffix;
  std::vector<int> ans;

  static int code(char c) { return c >= 'a' ? c - 'a' : c - 'A' + 26; }

  Solver(const std::vector<std::string> &s) {
    std::vector<int> id(52 * 52 * 52, -1);
    suffix.resize(s.size());
    edges.reserve(s.size());
    auto node = [&](const std::string &w, int pos) {
      const int c = (code(w[pos]) * 52 + code(w[pos + 1])) * 52 + code(w[pos + 2]);
      if (id[c] < 0) id[c] = n++;
      return id[c];
    };
    for (std::size_t i = 0; i < s.size(); ++i) {
      const int u = node(s[i], 0), v = node(s[i], int(s[i].size()) - 3);
      edges.push_back({u, v});
      suffix[i] = v;
    }
  }

  void run() {
    std::vector<int> out(n, 0), start(n + 1, 0);
    for (const auto &e : edges) ++out[e[0]], ++start[e[1]];
    for (int x = 0; x < n; ++x) start[x + 1] += start[x];
    std::vector<int> pred(edges.size());
    for (std::size_t i = edges.size(); i--;) pred[--start[edges[i][1]]] = edges[i][0];
    std::vector<int> rem = out, res(n, 0), que(n);
    int qh = 0, qt = 0;
    for (int v = 0; v < n; ++v)
      if (rem[v] == 0) res[v] = -1, que[qt++] = v;
    while (qh < qt) {
      const int v = que[qh++];
      for (int i = start[v], e = start[v + 1]; i < e; ++i) {
        const int u = pred[i];
        if (res[u] != 0) continue;
        if (res[v] < 0) res[u] = 1, que[qt++] = u;
        else if (--rem[u] == 0) res[u] = -1, que[qt++] = u;
      }
    }
    ans.resize(suffix.size());
    for (std::size_t i = 0; i < suffix.size(); ++i) ans[i] = -res[suffix[i]];
  }

  const std::vector<int> &answer() const { return ans; }
};
