#include <iostream>
#include <vector>
#include "neo/base/ds/range/WaveletMatrix.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) in >> A[i], --A[i];
 if(A[0] < A[1])
  for(auto& x: A) x= N - 1 - x;
 vector<int> B(N);
 for(int i= 0; i < N; ++i) {
  if(i & 1) {
   B[i]= A[i - 1];
   if(i + 1 < N) B[i]= min(B[i], A[i + 1]);
  } else {
   B[i]= 0;
   if(i) B[i]= max(B[i], A[i - 1]);
   if(i + 1 < N) B[i]= max(B[i], A[i + 1]);
  }
 }
 vector<int> ve(N, -1), vo(N, -1);
 for(int i= 0; i < N; ++i) {
  if(i & 1) vo[A[i]]= B[i];
  else ve[A[i]]= B[i];
 }
 WaveletMatrix<int> wme(ve), wmo(vo);
 long long ans= 0;
 for(int i= 0; i < N; ++i) {
  if(i & 1) {
   ans+= wme.count(0, B[i], 0, A[i]);
   ans+= wmo.count(0, B[i], A[i] + 1, N);
  } else {
   ans+= wme.count(B[i] + 1, N, 0, A[i]);
   ans+= wmo.count(B[i] + 1, N, A[i] + 1, N);
  }
 }
 ans= (ans - N) / 2;
 out << ans << '\n';
 return 0;
}
