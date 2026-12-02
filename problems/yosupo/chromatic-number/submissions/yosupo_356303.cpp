#include "pj.hpp"
// Chromatic Number (N <= 20)
//
// Library Checker の chromatic_number の提出
// (https://judge.yosupo.jp/submission/356303、littlepants、ケースの最大 2 ms) の写し。
// 方式: DSATUR (飽和度と次数の大きい未着色の頂点から選ぶ) の分枝限定。貪欲彩色の
// 色数を上界にして、上界を改善しない枝を切る。どの枝も切らずに残るのは上界より
// 少ない色数の割り当てだけなので、返る値は彩色数の厳密解になる。
// 変えた所: 入出力を must_scan と printf にした。<bits/stdc++.h> をやめて、
// 使うもの (algorithm) を名指しにした。それ以外は元のソースのまま。
namespace {
int N, M;
int adj[20];  // 隣接マスク
int col[20];  // 割り当てた色 (0 始まり)、-1 は未着色
int sat[20];  // 隣が使っている色のビットマスク
int best;     // 現時点の上界 (彩色数)

// 上界: DSATUR の貪欲彩色 (バックトラックなし)
int greedyUpperBound() {
  int c[20];
  fill(c, c + N, -1);
  int s[20] = {};
  int maxC = 0;
  for (int iter = 0; iter < N; iter++) {
    int v = -1, bSat = -1, bDeg = -1;
    for (int i = 0; i < N; i++) {
      if (c[i] != -1) continue;
      int si = __builtin_popcount(s[i]);
      int di = __builtin_popcount(adj[i]);
      if (si > bSat || (si == bSat && di > bDeg)) v = i, bSat = si, bDeg = di;
    }
    int color = __builtin_ctz(~s[v]);  // 最小の空き色
    c[v] = color;
    maxC = max(maxC, color + 1);
    for (int tmp = adj[v]; tmp; tmp &= tmp - 1)
      if (int u = __builtin_ctz(tmp); c[u] == -1) s[u] |= 1 << color;
  }
  return maxC;
}

// 下界: 貪欲なクリーク (この問題では枝の切りに使っていない)
int greedyClique() {
  int lb = 1;
  for (int start = 0; start < N; start++) {
    int cand = adj[start], clique = 1 << start;
    while (cand) {
      int best_v = -1, best_cnt = -1;
      for (int tmp = cand; tmp; tmp &= tmp - 1) {
        int u = __builtin_ctz(tmp);
        int cnt = __builtin_popcount(adj[u] & cand);
        if (cnt > best_cnt) best_cnt = cnt, best_v = u;
      }
      clique |= 1 << best_v;
      cand &= adj[best_v];
    }
    lb = max(lb, __builtin_popcount(clique));
  }
  return lb;
}

// DSATUR バックトラック。colored は着色済みの頂点数、maxColor は使った色数。
void solve(int colored, int maxColor) {
  if (colored == N) {
    best = maxColor;
    return;
  }
  if (maxColor >= best) return;  // これ以上改善しない枝

  int v = -1, bSat = -1, bDeg = -1;
  for (int i = 0; i < N; i++) {
    if (col[i] != -1) continue;
    int s = __builtin_popcount(sat[i]);
    int d = __builtin_popcount(adj[i]);
    if (s > bSat || (s == bSat && d > bDeg)) v = i, bSat = s, bDeg = d;
  }

  // 既存の色 0..maxColor-1 のうち隣が使っていないものと、新色 maxColor。
  int tryMask = ((1 << maxColor) - 1) & ~sat[v];
  if (maxColor < best - 1) tryMask |= (1 << maxColor);

  while (tryMask) {
    int bit = tryMask & -tryMask;  // 最小のビットから
    tryMask ^= bit;
    int c = __builtin_ctz(bit);

    col[v] = c;
    int newMax = max(maxColor, c + 1);

    int oldSat[20];
    for (int tmp = adj[v]; tmp; tmp &= tmp - 1) {
      int u = __builtin_ctz(tmp);
      if (col[u] == -1) oldSat[u] = sat[u], sat[u] |= bit;
    }

    solve(colored + 1, newMax);

    col[v] = -1;
    for (int tmp = adj[v]; tmp; tmp &= tmp - 1) {
      int u = __builtin_ctz(tmp);
      if (col[u] == -1) sat[u] = oldSat[u];
    }
  }
}
}  // namespace

signed main() {
  must_scan(scanf("%d%d", &N, &M), 2);
  for (int i = 0; i < M; i++) {
    int u, v;
    must_scan(scanf("%d%d", &u, &v), 2);
    adj[u] |= 1 << v;
    adj[v] |= 1 << u;
  }

  best = greedyUpperBound();
  (void)greedyClique();

  fill(col, col + N, -1);
  fill(sat, sat + N, 0);
  solve(0, 0);

  printf("%d\n", best);
}
