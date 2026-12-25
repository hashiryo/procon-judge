// NeoLibrary の edit_distance (neo/algo/optimize/sequence/edit_distance.hpp、sirkit の写し) を使う。入出力は NeoLibrary の
// Scanner と Printer。
#include <string>
#include "neo/algo/optimize/sequence/edit_distance.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  std::string a, b;
  in >> a >> b;
  out << edit_distance(a, b) << '\n';
}
