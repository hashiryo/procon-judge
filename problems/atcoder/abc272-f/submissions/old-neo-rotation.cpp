// 比べる相手。NeoLibrary の 2026-12-30 までの cyclic_rotation (_shared/old-neo/cyclic_rotation.hpp に写し) を使う。
// 中身は同じ問題の lib-neo-rotation.cpp と同じ。
#include <cstddef>
#include <string>
#include "_shared/old-neo/cyclic_rotation.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  std::size_t n;
  std::string s, t;
  in >> n >> s >> t;
  out << old_neo::count_cyclic_rotation_pairs(s, t) << '\n';
}
