// T 個の A + B を、NeoLibrary の Scanner と Printer (neo/base/core/io/) で読み書きする。
// T <= 10^6、A, B <= 10^18 なので和は 2 * 10^18 で 64 bit に収まる。
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"

signed main() {
  Scanner in;
  Printer out;
  unsigned long long t;
  in >> t;
  for (unsigned long long i = 0; i < t; ++i) {
    unsigned long long a, b;
    in >> a >> b;
    out << a + b << '\n';
  }
  out.flush();
}
