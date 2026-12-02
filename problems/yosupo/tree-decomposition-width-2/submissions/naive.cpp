// Library Checker の graph/tree_decomposition_width_2 の愚直解。sol には correct.cpp しか
// 無いので書いた。消去順の全順列を試し、どの頂点を消すときも残っている隣が 2 個以下に
// なる順があるかを見る (木幅 2 以下と同値)。見つかったら、消した頂点 v とそのときの
// 残りの隣 a, b を 1 つのバッグにして、a, b のうち先に消える方のバッグの子にする。
// 最後まで消えた頂点 (成分の根) は、消える順に鎖状につないで 1 本の木にする。
// O(N! (N + M)) なので大きい N は TLE する。
#include "pj.hpp"

#include <algorithm>
#include <numeric>
#include <set>
#include <vector>

int main() {
  read_token();  // p
  read_token();  // tw
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<set<int>> g(n);
  for (int i = 0; i < m; ++i) {
    int a, b;
    must_scan(scanf("%d %d", &a, &b), 2);
    --a, --b;
    g[a].insert(b);
    g[b].insert(a);
  }
  vector<int> perm(n), pos(n);
  iota(perm.begin(), perm.end(), 0);
  vector<int> na(n, -1), nb(n, -1);
  bool found = false;
  do {
    auto h = g;
    bool ok = true;
    for (int i = 0; i < n; ++i) {
      int v = perm[i];
      if (h[v].size() > 2) {
        ok = false;
        break;
      }
      int a = -1, b = -1;
      for (int u : h[v]) {
        if (a < 0) a = u;
        else b = u;
      }
      na[v] = a, nb[v] = b;
      for (int u : h[v]) h[u].erase(v);
      if (b >= 0) {
        h[a].insert(b);
        h[b].insert(a);
      }
      h[v].clear();
    }
    if (ok) {
      found = true;
      break;
    }
  } while (next_permutation(perm.begin(), perm.end()));

  if (!found) {
    fputs("-1\n", stdout);
    return 0;
  }
  for (int i = 0; i < n; ++i) pos[perm[i]] = i;
  string out;
  out += "s td " + to_string(n) + " 2 " + to_string(n) + "\n";
  for (int i = 0; i < n; ++i) {
    int v = perm[i];
    out += "b " + to_string(i + 1) + " " + to_string(v + 1);
    if (na[v] >= 0) out += " " + to_string(na[v] + 1);
    if (nb[v] >= 0) out += " " + to_string(nb[v] + 1);
    out += "\n";
  }
  // 残りの隣が無い頂点 (各成分の根) を、消える順に鎖状につなぐ。
  vector<int> roots;
  for (int i = 0; i < n; ++i) {
    int v = perm[i];
    if (na[v] < 0) roots.push_back(i);
  }
  vector<int> par(n, -1);
  for (int i = 0; i < n; ++i) {
    int v = perm[i];
    if (na[v] < 0) continue;
    par[i] = (nb[v] < 0 || pos[na[v]] < pos[nb[v]]) ? pos[na[v]] : pos[nb[v]];
  }
  for (int j = 0; j + 1 < (int)roots.size(); ++j) par[roots[j]] = roots[j + 1];
  for (int i = 0; i < n; ++i) {
    if (par[i] < 0) continue;
    out += to_string(par[i] + 1) + " " + to_string(i + 1) + "\n";
  }
  fwrite(out.data(), 1, out.size(), stdout);
  return 0;
}
