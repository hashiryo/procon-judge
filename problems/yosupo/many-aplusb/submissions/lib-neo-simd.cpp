// T 個の A + B を、NeoLibrary の ScannerSimd と PrinterSimd (neo/base/core/io/) でまとめて読み書きする。
// 2T 個の数を 1 本の vector に読み、和を vector に溜めてから 1 行に 1 つずつ書く。lib-neo.cpp は Scanner と Printer で 1 個ずつ読み書きする。
#include <vector>
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"

signed main() {
  ScannerSimd in;
  PrinterSimd out;
  int t;
  in >> t;
  std::vector<unsigned long long> a(2 * t), ans(t);
  in >> a;
  for (int i = 0; i < t; ++i) ans[i] = a[2 * i] + a[2 * i + 1];
  out.print_lines(ans);
  out.flush();
}
