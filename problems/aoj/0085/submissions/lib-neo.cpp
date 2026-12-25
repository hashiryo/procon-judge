// NeoLibrary の josephus_survivor (neo/algo/compute/permutation/josephus.hpp、sirkit の写し) を使う。答えは 1 始まりの番号。
// 入出力は NeoLibrary の Scanner と Printer。
#include <cstdint>
#include "neo/algo/compute/permutation/josephus.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  for (std::uint64_t n, m; in >> n >> m && (n || m);) out << josephus_survivor(n, m) + 1 << '\n';
}
