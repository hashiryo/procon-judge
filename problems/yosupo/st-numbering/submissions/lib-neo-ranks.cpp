// NeoLibrary の st_numbering_ranks (neo/algo/decide/graph/st_numbering_ranks.hpp、sirkit の写し) を使う。入出力は NeoLibrary の
// Scanner と Printer。中身は同じ問題の写し yosupo_419932.cpp と同じ (lib-neo.cpp は st_numbering.hpp を使う)。
#include <utility>
#include <vector>
#include "neo/algo/decide/graph/st_numbering_ranks.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  int tests;
  in >> tests;
  std::vector<std::pair<int, int>> edges;
  while (tests--) {
    int n, m, s, t;
    in >> n >> m >> s >> t;
    edges.resize(m);
    in >> edges;
    const auto ranks = st_numbering_ranks(n, s, t, edges);
    if (!ranks) {
      out << "No\n";
      continue;
    }
    out << "Yes\n";
    out << *ranks << '\n';  // 並びは空白で区切って書く
  }
}
