// NeoLibrary の hamming_distance_matching (neo/algo/count/string/hamming_distance_matching.hpp) を使う。
// T を S の各位置にずらしたときのハミング距離を 1 回の畳み込みで求め、その最小を出す。
// 入出力は NeoLibrary の Scanner と Printer。
#include <algorithm>
#include <string>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/algo/count/string/hamming_distance_matching.hpp"

int main() {
  Scanner in;
  Printer out;
  std::string s, t;
  in >> s >> t;
  const std::vector<int> distances = hamming_distance_matching(s, t);
  out << *std::min_element(distances.begin(), distances.end()) << '\n';
}
