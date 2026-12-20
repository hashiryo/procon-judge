#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な Bron–Kerbosch。
// P と X を頂点の列で持ち、ピボットは P ∪ X の末尾の頂点 (単純なピボット)。候補は P \ N(u) を
// 選ばれた順に試し、v を選んだら P を N(v) と、X を N(v) と共通部分を取る。境界には隣接のビット列を
// 使い、頂点の集合はビット列ではなく頂点の列で持つ。
#include <algorithm>
#include <array>
#include <vector>

inline std::vector<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es) {
  std::vector<std::vector<int>> out;
  if (n == 0) return out;
  const int W = (n + 63) >> 6;
  std::vector<unsigned long long> adj((size_t)n * W, 0);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    if (u == v) continue;
    adj[(size_t)u * W + (v >> 6)] |= 1ULL << (v & 63);
    adj[(size_t)v * W + (u >> 6)] |= 1ULL << (u & 63);
  }
  auto linked = [&](int u, int v) -> bool { return (adj[(size_t)u * W + (v >> 6)] >> (v & 63)) & 1ULL; };
  std::vector<int> r;
  auto bk = [&](auto &&self, std::vector<int> P, std::vector<int> X) -> void {
    if (P.empty() && X.empty()) {
      out.push_back(r);
      return;
    }
    const int u = P.empty() ? X.back() : P.back();
    std::vector<int> cand;
    for (int v : P)
      if (!linked(u, v)) cand.push_back(v);
    for (int v : cand) {
      std::vector<int> P2, X2;
      for (int w : P)
        if (linked(v, w)) P2.push_back(w);
      for (int w : X)
        if (linked(v, w)) X2.push_back(w);
      r.push_back(v);
      self(self, std::move(P2), std::move(X2));
      r.pop_back();
      P.erase(std::find(P.begin(), P.end(), v));
      X.push_back(v);
    }
  };
  std::vector<int> P(n);
  for (int i = 0; i < n; ++i) P[i] = i;
  bk(bk, std::move(P), {});
  return out;
}
