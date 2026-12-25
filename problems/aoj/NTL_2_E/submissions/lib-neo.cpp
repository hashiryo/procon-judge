// NeoLibrary の BigInt (neo/base/core/nt/BigInt.hpp) で余りを求める。
// 今の Library の lib.cpp (mylib/fft/BigInt.hpp) と同じ入出力の形。
#include <iostream>
#include "neo/base/core/nt/BigInt.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 BigInt A, B;
 in >> A >> B;
 out << A % B << '\n';
 return 0;
}
