// Library Checker の graph/global_minimum_cut_of_dynamic_star_augmented_graph の愚直解。
// sol の nodata.cpp は correct.cpp と同じ問題の別解 (EVS 木) で、素朴解ではないので書いた。
// 各クエリで H (N+1 頂点) の全域最小カットを Stoer-Wagner で最初から計算する。
// 隣接行列で O(Q N^3) なので、N が大きいケースは TLE する。重みは非負なので Stoer-Wagner
// がそのまま使える。
#include "pj.hpp"

#include <algorithm>
#include <numeric>
#include <vector>

// 隣接行列 w (対称、非負) の全域最小カット。O(V^3)。
long long stoer_wagner(vector<vector<long long>> w, int V) {
  vector<int> verts(V);
  iota(verts.begin(), verts.end(), 0);
  vector<char> in(V, 0);
  vector<long long> conn(V, 0);
  long long best = -1;
  for (int phase = 0; phase + 1 < V; ++phase) {
    fill(in.begin(), in.end(), 0);
    fill(conn.begin(), conn.end(), 0);
    int prev = -1, last = -1;
    for (int i = 0; i < V - phase; ++i) {
      int sel = -1;
      for (int v : verts) {
        if (!in[v] && (sel < 0 || conn[v] > conn[sel])) sel = v;
      }
      in[sel] = 1;
      prev = last;
      last = sel;
      for (int v : verts) {
        if (!in[v]) conn[v] += w[sel][v];
      }
    }
    if (best < 0 || conn[last] < best) best = conn[last];
    // last を prev に併合する。
    for (int v : verts) {
      w[prev][v] += w[last][v];
      w[v][prev] = w[prev][v];
    }
    verts.erase(find(verts.begin(), verts.end(), last));
  }
  return best;
}

int main() {
  int n, m, q;
  must_scan(scanf("%d %d %d", &n, &m, &q), 3);
  vector<long long> a(n);
  for (auto &x : a) must_scan(scanf("%lld", &x), 1);
  const int V = n + 1;
  vector<vector<long long>> base(V, vector<long long>(V, 0));
  for (int i = 0; i < m; ++i) {
    int u, v;
    long long w;
    must_scan(scanf("%d %d %lld", &u, &v, &w), 3);
    base[u][v] += w;
    base[v][u] += w;
  }
  for (int i = 0; i < n; ++i) {
    base[i][n] += a[i];
    base[n][i] += a[i];
  }
  vector<i64> ans(q);
  for (int qi = 0; qi < q; ++qi) {
    int x;
    long long y;
    must_scan(scanf("%d %lld", &x, &y), 2);
    base[x][n] += y - a[x];
    base[n][x] = base[x][n];
    a[x] = y;
    ans[qi] = stoer_wagner(base, V);
  }
  print_all(ans);
  return 0;
}
