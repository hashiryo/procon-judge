// 比べる相手。NeoLibrary の 2026-12-30 までの josephus (_shared/old-neo/josephus.hpp に写し) を使う。答えは 1 始まりの番号。
// 中身は同じ問題の lib-neo.cpp と同じ。
#include <cstdint>
#include "_shared/old-neo/josephus.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  for (std::uint64_t n, m; in >> n >> m && (n || m);) out << old_neo::josephus_survivor(n, m) + 1 << '\n';
}
