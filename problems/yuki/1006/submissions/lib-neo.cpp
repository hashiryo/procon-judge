// lib.cpp の tables.hpp の factorize (篩で作る最小素因数) を NeoLibrary の LeastPrimeFactorTable に替えたもの。
// 約数の個数を求める形は同じで、素因数分解の作り方だけが違う。
#include <iostream>
#include <vector>
#include "neo/base/core/nt/multiplicative_table.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int X;
 in >> X;
 LeastPrimeFactorTable lpf(X);
 auto f= [&](int N) {
  int d= 1;
  for(auto [p, e]: lpf.factorize(N)) d*= e + 1;
  return N - d;
 };
 int best= 1 << 30;
 vector<int> ans;
 for(int A= 1; A < X; ++A) {
  int val= abs(f(A) - f(X - A));
  if(best > val) best= val, ans.clear();
  if(best == val) ans.push_back(A);
 }
 for(auto A: ans) out << A << ' ' << X - A << '\n';
 return 0;
}
