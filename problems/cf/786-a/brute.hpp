#pragma once
// 愚直解。勝敗の表が変わらなくなるまで、全部の局面を繰り返し見る (後退解析の決まりをそのまま当てて収束を待つ)。
// 手の集合をそのまま回し、逆引きの関数は使わない。小さい入力 (gen.py の seed 1000 以上) でだけ使う。
#include "common.hpp"

struct Solver {
  BerzerkState st;
  vector<int> ans;

  Solver(int n, vector<int> rick, vector<int> morty) : st(n, std::move(rick), std::move(morty)) {}

  void run() {
    const int n = st.n;
    vector<int> r(2 * n, 0);
    for (int p = 0; p < 2; ++p) r[p * n] = -1;
    for (bool changed = true; changed;) {
      changed = false;
      for (int p = 0; p < 2; ++p)
        for (int x = 1; x < n; ++x) {
          const int u = p * n + x;
          if (r[u] != 0) continue;
          bool any_lose = false, all_win = true;
          for (const int s : st.moves[p]) {
            const int v = (1 - p) * n + (x + s) % n;
            if (r[v] == -1) any_lose = true;
            if (r[v] != 1) all_win = false;
          }
          if (any_lose) r[u] = 1, changed = true;
          else if (all_win) r[u] = -1, changed = true;
        }
    }
    ans.clear();
    for (int x = 1; x < n; ++x) ans.push_back(r[x]), ans.push_back(r[n + x]);
  }

  const vector<int> &answer() const { return ans; }
};
