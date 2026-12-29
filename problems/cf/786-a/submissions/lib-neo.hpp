#pragma once
// NeoLibrary の後退解析 (neo/algo/compute/game/retrograde_analysis.hpp) を使う。辺の数が 2 (n - 1)^2 まで増えるので、隣は関数で渡す口を使う。
#include "common.hpp"
#include "neo/algo/compute/game/retrograde_analysis.hpp"

struct Solver {
  BerzerkState st;
  RetrogradeResult res;
  Solver(int n, vector<int> rick, vector<int> morty) : st(n, std::move(rick), std::move(morty)) {}
  void run() { res = retrograde_analysis(st.out_degree, st); }
  vector<int> answer() const {
    vector<int> ans;
    ans.reserve(2 * (st.n - 1));
    for (int x = 1; x < st.n; ++x) ans.push_back(res.result[x]), ans.push_back(res.result[st.n + x]);
    return ans;
  }
};
