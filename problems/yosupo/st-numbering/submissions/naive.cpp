// Library Checker の graph/st_numbering の愚直解。sol には correct.cpp しか無いので書いた。
// 頂点の順列 p を、s を先頭、t を末尾に固定して残りの頂点の順列を全部試す。
// p_u < p_v の向きに辺を向けたとき、s から全頂点に届き、全頂点から t に届くかを確かめる。
// 位置は p_v = 0..N-1 の順に頂点を並べて確かめる (辺は位置の小さい側から大きい側へ)。
// 見つからなければ No。O(N! (N + M)) なので大きい N は TLE する。
#include "pj.hpp"

#include <algorithm>
#include <numeric>
#include <vector>

int main() {
  int T;
  must_scan(scanf("%d", &T), 1);
  vector<int> ord, pos, mid;
  vector<char> from_s, to_t;
  while (T--) {
    int N, M, s, t;
    must_scan(scanf("%d %d %d %d", &N, &M, &s, &t), 4);
    vector<vector<int>> adj(N);
    for (int i = 0; i < M; ++i) {
      int u, v;
      must_scan(scanf("%d %d", &u, &v), 2);
      adj[u].push_back(v);
      adj[v].push_back(u);
    }
    ord.assign(N, 0);
    pos.assign(N, 0);
    from_s.assign(N, 0);
    to_t.assign(N, 0);
    mid.clear();
    for (int v = 0; v < N; ++v) {
      if (v != s && v != t) mid.push_back(v);
    }
    bool found = false;
    do {
      pos[s] = 0;
      for (int i = 0; i < (int)mid.size(); ++i) pos[mid[i]] = i + 1;
      pos[t] = N - 1;
      for (int v = 0; v < N; ++v) ord[pos[v]] = v;
      fill(from_s.begin(), from_s.end(), 0);
      fill(to_t.begin(), to_t.end(), 0);
      bool ok = true;
      from_s[s] = 1;
      for (int i = 0; i < N && ok; ++i) {
        int v = ord[i];
        if (!from_s[v]) ok = false;
        for (int u : adj[v]) {
          if (pos[u] > pos[v]) from_s[u] = 1;
        }
      }
      to_t[t] = 1;
      for (int i = N - 1; i >= 0 && ok; --i) {
        int v = ord[i];
        if (!to_t[v]) ok = false;
        for (int u : adj[v]) {
          if (pos[u] < pos[v]) to_t[u] = 1;
        }
      }
      if (ok) {
        found = true;
        break;
      }
    } while (next_permutation(mid.begin(), mid.end()));
    if (!found) {
      fputs("No\n", stdout);
    } else {
      fputs("Yes\n", stdout);
      print_all(pos, ' ');
    }
  }
  return 0;
}
