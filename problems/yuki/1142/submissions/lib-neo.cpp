#include <iostream>
#include <numeric>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/set_fps/zeta.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Z= ZMod<1000000007>;
 int N, M, K;
 in >> N >> M >> K;
 vector<Z> A(1024), B(1024);
 A[0]= B[0]= 1;
 for(int i= 0, x= 0, a; i < N; ++i) in >> a, A[x^= a]+= 1;
 for(int i= 0, x= 0, b; i < M; ++i) in >> b, B[x^= b]+= 1;
 A= sps::xor_convolve(A, A), B= sps::xor_convolve(B, B);
 A[0]-= N + 1, B[0]-= M + 1;
 out << sps::xor_convolve(A, B)[K] / 4 << '\n';
 return 0;
}
