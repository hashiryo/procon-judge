// lib.cpp の tables.hpp の gcd_convolve を NeoLibrary の divisor_transform に替えたもの。
#include <iostream>
#include <vector>
#include <numeric>
#include "neo/base/core/nt/divisor_transform.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 long long N;
 in >> N;
 vector<long long> a(1000'010);
 int g= 0;
 for(int i= 0, A; i < N; ++i) in >> A, ++a[A], g= gcd(g, A);
 if(g != 1) return out << "not coprime" << '\n', 0;
 auto b= gcd_convolve(a, a);
 out << (b[1] - a[1] == N * (N - 1) ? "pairwise" : "setwise") << " coprime" << '\n';
 return 0;
}
