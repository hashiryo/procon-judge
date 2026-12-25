// RangeSet を std::map で持ち直した候補 (neo/base/ds/set/RangeSet.hpp) の mex で解く。
// lib.cpp (今の Library の RangeSet: std::set に前後の番兵、mex は covered_by の右端 + 1) と書き比べる。
#include <iostream>
#include <algorithm>
#include <numeric>
#include "neo/base/ds/set/RangeSet.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int T;
 in >> T;
 while(T--) {
  int N;
  in >> N;
  int L[N], R[N];
  for(int i= 0; i < N; ++i) in >> L[i] >> R[i];
  int ord[N];
  iota(ord, ord + N, 0), sort(ord, ord + N, [&](int l, int r) { return R[l] < R[r]; });
  RangeSet<int> rs;
  bool isok= true;
  for(int i: ord) {
   int l= rs.mex(L[i]);
   isok&= l <= R[i];
   rs.insert(l);
  }
  out << (isok ? "Yes" : "No") << '\n';
 }
 return 0;
}
