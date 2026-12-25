// NeoLibrary の longest_increasing_subsequence (neo/algo/optimize/sequence/) の層 cand から、
// 1 層に 1 つしか無い要素を集める。今の Library の lib.cpp (mylib/misc/longest_increasing_subsequence.hpp) と同じ算法。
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
 vector<int> P(N);
 for(int i= 0; i < N; ++i) in >> P[i];
 auto [_, cand]= longest_increasing_subsequence(P);
 vector<int> ans;
 for(auto& c: cand)
  if(c.size() == 1) ans.push_back(P[c[0]]);
 int m= ans.size();
 out << m << '\n';
 for(int i= 0; i < m; ++i) out << ans[i] << " \n"[i + 1 == m];
 if(!m) out << " \n";
 return 0;
}
