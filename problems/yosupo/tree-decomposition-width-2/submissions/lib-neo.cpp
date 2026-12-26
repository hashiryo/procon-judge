// Library Checker の graph/tree_decomposition_width_2 を、NeoLibrary の tree_decomposition_width2
// (neo/algo/decide/graph/tree_decomposition_width2.hpp) で解く。次数 2 以下の頂点を消していく縮約で
// 木幅が 2 以下かを判定し、2 以下なら袋 (消した頂点と、消すときの残りの隣) と袋の木を出す。
// 次数 3 以上の頂点が残れば -1。出力は PACE 2017 Track A の形 (s td K w N、b の行、木の辺の行)。
// 入出力は NeoLibrary の Scanner と Printer。
#include <array>
#include <string>
#include <vector>
#include "neo/algo/decide/graph/tree_decomposition_width2.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  std::string p, tw;
  int n, m;
  in >> p >> tw >> n >> m;
  std::vector<std::array<int, 2>> es(m);
  for (auto &[u, v] : es) in >> u >> v, --u, --v;
  const auto td = tree_decomposition_width2(n, es);
  if (!td) {
    out << "-1\n";
    return 0;
  }
  const int k = (int)td->start.size() - 1;
  out << "s td " << k << ' ' << td->width << ' ' << n << '\n';
  for (int i = 0; i < k; ++i) {
    out << "b " << i + 1;
    for (int j = td->start[i]; j < td->start[i + 1]; ++j) out << ' ' << td->vertex[j] + 1;
    out << '\n';
  }
  for (const auto &[u, v] : td->tree_edge) out << u + 1 << ' ' << v + 1 << '\n';
}
