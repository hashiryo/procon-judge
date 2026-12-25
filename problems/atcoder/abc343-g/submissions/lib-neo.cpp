// NeoLibrary の shortest_common_superstring (neo/algo/optimize/sequence/shortest_common_superstring.hpp) を使う。
// 重複と、ほかの文字列に含まれる文字列を落とし、残った文字列の順序ごとの重なりの和をビット DP で最大化する。
// 入出力は NeoLibrary の Scanner と Printer。
#include <string>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/algo/optimize/sequence/shortest_common_superstring.hpp"

int main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  std::vector<std::string> words(n);
  in >> words;
  out << shortest_common_superstring(words) << '\n';
}
