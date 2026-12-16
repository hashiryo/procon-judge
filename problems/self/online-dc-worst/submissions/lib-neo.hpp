#pragma once
#include <array>
#include <string>
#include <vector>

#include "neo/base/ds/tree/OnlineDynamicConnectivity.hpp"

// NeoLibrary の OnlineDynamicConnectivity (HLT の段つき ETT、木の辺を切ったときの xor の近道つき) を
// 使う提出。問題のグラフは単純で、辺の追加と削除、連結性の問いだけなので、link、cut、connected に写せる。
// 復号はこの提出の中で行い、問いのたびに connected を引く。
namespace self_online_dc_worst_neo {
// 段の ETT の節の数。節は解放しないので、頂点 n と、link のたびに作る 2 個 (代わりの辺を
// 段に上げ直すたびにも 2 個) の和に余裕を見る。節は 1 個 32 byte なので、4 * 10^6 個で 128 MB。
inline constexpr std::size_t NODE_SIZE = 4'000'000;
}  // namespace self_online_dc_worst_neo

inline std::string run(int n, const std::vector<std::array<int, 3>> &ops) {
  using namespace self_online_dc_worst_neo;
  OnlineDynamicConnectivity<void, NODE_SIZE> odc(n);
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
