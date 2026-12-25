// 各箱の 3 辺を小さい順に並べ (a <= b <= c)、a の小さい順に、同じ a の箱はまとめて「問うてから入れる」。b を圧縮した Fenwick 木
// (NeoLibrary の Fenwick、neo/base/ds/range/Fenwick.hpp) に c の最小を持ち、b' < b の中の最小の c が c より小さい箱があれば Yes。
// O(N log N)。入出力は NeoLibrary の Scanner と Printer。
#include <algorithm>
#include <array>
#include <limits>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/range/Fenwick.hpp"
struct Min {
  using T = int;
  static T ti() { return std::numeric_limits<int>::max(); }
  static T op(T a, T b) { return std::min(a, b); }
};
int main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  std::vector<std::array<int, 3>> box(n);
  std::vector<int> bs(n);
  for (int i = 0; i < n; ++i) {
    in >> box[i];
    std::sort(box[i].begin(), box[i].end());
    bs[i] = box[i][1];
  }
  std::sort(box.begin(), box.end());
  std::sort(bs.begin(), bs.end()), bs.erase(std::unique(bs.begin(), bs.end()), bs.end());
  Fenwick<Min> fw(int(bs.size()));
  const auto rank = [&](int b) { return int(std::lower_bound(bs.begin(), bs.end(), b) - bs.begin()); };
  for (int i = 0; i < n;) {
    int j = i;
    while (j < n && box[j][0] == box[i][0]) ++j;
    for (int k = i; k < j; ++k)
      if (fw.prod(rank(box[k][1])) < box[k][2]) {
        out << "Yes\n";
        return 0;
      }
    for (int k = i; k < j; ++k) fw.add(rank(box[k][1]), box[k][2]);
    i = j;
  }
  out << "No\n";
}
