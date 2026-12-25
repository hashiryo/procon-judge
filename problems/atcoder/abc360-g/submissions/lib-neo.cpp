// NeoLibrary の longest_increasing_subsequence (neo/algo/optimize/sequence/) の層 cand を使う。
// 今の Library の lib.cpp (mylib/misc/longest_increasing_subsequence.hpp) と同じ算法。
#include <iostream>
#include <vector>
#include "neo/algo/optimize/sequence/longest_increasing_subsequence.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> A(N + 2);
 A[0]= -(1 << 30), A[N + 1]= 1 << 30;
 for(int i= 1; i <= N; ++i) in >> A[i];
 auto [_, cand]= longest_increasing_subsequence(A);
 int K= cand.size();
 for(int i= 0; i + 1 < K; ++i) {
  int n= cand[i].size(), m= cand[i + 1].size();
  for(int j= 0, k= 0; j < n; ++j) {
   while(k < m && cand[i][j] + 2 > cand[i + 1][k]) ++k;
   if(k < m && A[cand[i][j]] + 2 <= A[cand[i + 1][k]]) return out << K - 1 << '\n', 0;
  }
 }
 out << K - 2 << '\n';
 return 0;
}
