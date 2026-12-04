// T 個の A + B を、NeoLibrary の Scanner と Printer (neo/base/core/io/) で読み書きする。
// A, B は絶対値 10^37 までなので __int128 で受ける (Scanner と Printer は __int128 も読めるし書ける)。
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"

signed main() {
  Scanner in;
  Printer out;
  unsigned long long t;
  in >> t;
  for (unsigned long long i = 0; i < t; ++i) {
    __int128 a, b;
    in >> a >> b;
    out << a + b << '\n';
  }
  out.flush();
}
