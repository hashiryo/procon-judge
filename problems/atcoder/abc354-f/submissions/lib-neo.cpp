#include <iostream>
#include <vector>
#include "neo/algo/optimize/sequence/longest_increasing_subsequence.hpp"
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
  vector<int> A(N);
  for(int i= 0; i < N; ++i) in >> A[i];
  auto [idx, _]= longest_increasing_subsequence(A);
  vector<int> ans;
  for(int i= 0; i < N; ++i)
   if(idx[i] != -1) ans.push_back(i);
  int m= ans.size();
  out << m << '\n';
  for(int i= 0; i < m; ++i) out << ans[i] + 1 << " \n"[i + 1 == m];
 }
 return 0;
}
