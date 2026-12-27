#pragma once
#include <array>
#include <string>
#include <vector>

#include "neo/base/ds/tree/OnlineDynamicConnectivity.hpp"

// NeoLibrary の OnlineDynamicConnectivity (段つき ETT) を使う提出。
// 問題のグラフは単純 (自己ループと重複辺が無い) で、足す辺は無く、消す辺はあるので、
// 辺の追加と削除をそのまま link と cut に写せる。復号はこの提出の中で行い、問いのたびに
// connected を引く。

inline std::string run(int n, const std::vector<std::array<int, 3>> &ops) {
  OnlineDynamicConnectivity<> odc(n);
  int last = 0;
  std::string out;
  out.reserve(std::size_t(ops.size()) * 2);
  for (const auto &e : ops) {
    const int u = e[1] ^ last, v = e[2] ^ last;
    if (e[0] == 0) odc.link(u - 1, v - 1);
    else if (e[0] == 1) odc.cut(u - 1, v - 1);
    else {
      const bool connected = odc.connected(u - 1, v - 1);
      out += connected ? "Y\n" : "N\n";
      last = connected ? u : v;
    }
  }
  return out;
}
