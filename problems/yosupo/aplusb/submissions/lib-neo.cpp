// A + B を、NeoLibrary の Scanner と Printer (neo/base/core/io/) で読み書きする。
// 値は 10^9 以下なので long long で受ける。
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"

signed main() {
  Scanner in;
  Printer out;
  long long a, b;
  in >> a >> b;
  out << a + b << '\n';
  out.flush();
}
