// NeoLibrary の XorBasis (neo/base/core/linalg/XorBasis.hpp) で書いたもの。作れる値の数は、張る空間の元の数 2^(基底の大きさ)。
#include <cstdio>
#include "neo/base/core/linalg/XorBasis.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
Scanner in;
Printer out;
int main() {
 int n;
 in >> n;
 XorBasis<unsigned long long> b;
 for(int i= 0; i < n; ++i) {
  unsigned long long a;
  in >> a;
  b.insert(a);
 }
 out << (unsigned long long)b.count() << '\n';
}
