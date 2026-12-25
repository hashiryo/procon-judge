// NeoLibrary の longest_increasing_subsequence (neo/algo/optimize/sequence/) の層 cand と
// ZMod<1000000007> (neo/base/core/algebra/ZMod.hpp) で LIS の個数を数える。
// 今の Library の lib.cpp (mylib/misc/longest_increasing_subsequence.hpp と mylib/algebra/ModInt.hpp) と同じ算法。
#include <iostream>
#include <vector>
#include "neo/algo/optimize/sequence/longest_increasing_subsequence.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<1000000007>;
 int N;
 in >> N;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) in >> A[i];
 auto [_, cand]= longest_increasing_subsequence(A);
 int k= cand.size();
 vector<Mint> dp(cand[0].size(), 1);
 for(int i= 1; i < k; ++i) {
  int n= cand[i - 1].size(), m= cand[i].size();
  vector<Mint> ndp(m);
  Mint sum= 0;
  for(int j= 0, l= 0, r= 0; j < m; ++j) {
   while(r < n && cand[i - 1][r] < cand[i][j]) sum+= dp[r++];
   while(l < n && A[cand[i - 1][l]] >= A[cand[i][j]]) sum-= dp[l++];
   ndp[j]= sum;
  }
  dp= std::move(ndp);
 }
 Mint ans= 0;
 for(auto x: dp) ans+= x;
 out << ans << '\n';
 return 0;
}
