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
 int A[N], L[N], R[N];
 for(int i= 0; i < N; i++) in >> A[i];
 for(int i= 0; i < N; i++) in >> L[i] >> R[i];
 vector<int> r(N);
 for(int i= 0; i < N; i++) r[i]= A[i] + R[i];
 WaveletMatrix wm(r);
 long long ans= 0;
 for(int i= 0; i < N; i++) {
  int left= lower_bound(A, A + N, A[i] - L[i]) - A;
  ans+= wm.count(left, i, A[i], 0x7fffffff);
 }
 out << ans << "\n";
 return 0;
}
