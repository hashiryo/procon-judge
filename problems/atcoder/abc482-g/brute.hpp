#pragma once
// 愚直解。辺の部分集合を全部試し、どの頂点の次数も A_i 以下になるもののうち辺数が最大のものを返す (2^m m)。
// 小さい入力 (gen.py の seed 1000 以上、辺 20 本まで) でだけ使う。それより辺が多い入力では答えを作らず -1 を返す。
struct Solver {
  const vector<Case> &cases;
  vector<int> ans;

  Solver(const vector<Case> &cases) : cases(cases) {}

  void run() {
    const int t = cases.size();
    ans.assign(t, -1);
    for (int ti = 0; ti < t; ++ti) {
      const Case &c = cases[ti];
      const int m = c.e.size();
      if (m > 20) continue;
      vector<int> deg(c.n);
      int best = 0;
      for (unsigned s = 0; s < (1u << m); ++s) {
        const int sz = __builtin_popcount(s);
        if (sz <= best) continue;
        fill(deg.begin(), deg.end(), 0);
        bool ok = true;
        for (int i = 0; i < m && ok; ++i) {
          if (!(s >> i & 1)) continue;
          const int u = c.e[i][0], v = c.e[i][1];
          if (++deg[u] > c.a[u] || ++deg[v] > c.a[v]) ok = false;
        }
        if (ok) best = sz;
      }
      ans[ti] = best;
    }
  }

  const vector<int> &answer() const { return ans; }
};
