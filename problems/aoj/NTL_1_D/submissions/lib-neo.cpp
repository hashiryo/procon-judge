// lib.cpp の Factors を NeoLibrary の Factors に替えたもの (totient も neo/base/core/nt/factors.hpp にある)。
#include <iostream>
#include "neo/base/core/nt/factors.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 long long n;
 in >> n;
 out << totient(n) << '\n';
 return 0;
}
