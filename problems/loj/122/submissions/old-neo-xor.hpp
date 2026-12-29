#pragma once
#include <array>
#include <string>
#include <vector>

#include "_shared/old-neo/RandomizedOnlineDynamicConnectivity.hpp"

// NeoLibrary の 2026-12-29 までの RandomizedOnlineDynamicConnectivity (_shared/old-neo に写し) を使う提出。全域森を LinkCutTree で持ち、非木辺ごとに
// 振った 64 bit の乱数の xor で、木の辺を切ったときの代わりの辺の有無を判定する。
// 同じ問題の lib-neo.hpp は OnlineDynamicConnectivity (段つき ETT、最悪 O(log^2 N) 償却) を使う。
// こちらは乱数の xor で代わりの辺を探す分だけ速いが、正しさは確率 1 - 2^-64 ほどで、最悪計算量の保証は無い。
// 問題のグラフは単純 (自己ループと重複辺が無い) で、足す辺は無く、消す辺はあるので、link と cut(u, v) に写せる。
inline std::string run(int n, const std::vector<std::array<int, 3>> &ops) {
 old_neo::RandomizedOnlineDynamicConnectivity<void> f(n);
 int last = 0;
 std::string out;
 out.reserve(std::size_t(ops.size()) * 2);
 for (const auto &e : ops) {
  const int u = e[1] ^ last, v = e[2] ^ last;
  if (e[0] == 0) f.link(u - 1, v - 1);
  else if (e[0] == 1) f.cut(u - 1, v - 1);
  else {
   const bool connected = f.connected(u - 1, v - 1);
   out += connected ? "Y\n" : "N\n";
   last = connected ? u : v;
  }
 }
 return out;
}
