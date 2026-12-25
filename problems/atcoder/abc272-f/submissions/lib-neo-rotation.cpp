// NeoLibrary の count_cyclic_rotation_pairs (neo/base/ds/string/cyclic_rotation.hpp、sirkit の写し) を使う。入出力は NeoLibrary の
// Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include <string>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/string/cyclic_rotation.hpp"
int main() {
  Scanner in;
  Printer out;
  std::size_t n;
  std::string s, t;
  in >> n >> s >> t;
  out << count_cyclic_rotation_pairs(s, t) << '\n';
}
