#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/set_fps/zeta.hpp"
using namespace std;
signed main() {
 Scanner in;
 Printer out;
 int n= in.read();
 int N= 1 << n;
 // 積は 32 bit からあふれるが、読むのは n ビット目だけなので、符号なしで 2^32 を法として計算する。
 vector<unsigned> a[32], b[32];
 for(int i= 32; i--;) a[i].resize(N), b[i].resize(N);
 for(int i= 0; i < N; i++)
  for(int j= 0; j < 32; ++j) a[j][i]= in.read();
 for(int i= 0; i < N; i++)
  for(int j= 0; j < 32; ++j) b[j][i]= in.read();
 for(int i= 32; i--;) sps::hadamard(a[i]), sps::hadamard(b[i]);
 vector<unsigned> c[64];
 for(int i= 64; i--;) c[i].resize(N);
 for(int i= 32; i--;)
  for(int j= 32; j--;)
   for(int k= 0; k < N; ++k) c[i + j][k]+= a[i][k] * b[j][k];
 for(int i= 64; i--;) sps::hadamard(c[i]);
 for(int i= 0; i < N; ++i)
  for(int j= 0; j < 63; ++j) out << ((c[j][i] >> n) & 1) << " \n"[j == 62];
 return 0;
}
