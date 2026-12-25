// NeoLibrary の find_grid_pattern (neo/algo/count/string/grid_pattern_matching.hpp、sirkit の写し) を使う。入出力は NeoLibrary の
// Scanner と Printer。
#include <string>
#include <vector>
#include "neo/algo/count/string/grid_pattern_matching.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  std::size_t h, w, r, c;
  in >> h >> w;
  std::vector<std::string> text(h);
  in >> text;
  in >> r >> c;
  std::vector<std::string> pattern(r);
  in >> pattern;
  for (const auto &[row, col] : find_grid_pattern(text, pattern)) out << row << ' ' << col << '\n';
}
