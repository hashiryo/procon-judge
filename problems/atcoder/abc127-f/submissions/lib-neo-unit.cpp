// NeoLibrary の SlopeTrickUnit (neo/algo/optimize/slope/SlopeTrickUnit.hpp、sirkit の写しの軽い slope trick) を使う。入出力は
// NeoLibrary の Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include <cstdint>
#include "neo/algo/optimize/slope/SlopeTrickUnit.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  int q;
  in >> q;
  SlopeTrickUnit f;
  while (q--) {
    int type;
    in >> type;
    if (type == 1) {
      std::int64_t a, b;
      in >> a >> b;
      f.add_abs(a), f.add_constant(b);
    } else out << *f.argmin().lower << ' ' << f.min_value() << '\n';
  }
}
