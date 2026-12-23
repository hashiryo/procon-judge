// NeoLibrary の bernoulli_numbers (neo/algo/count/nt/bernoulli.hpp) で B_0, ..., B_N を出す。
// 今の Library の lib.cpp (mylib/fft/sequences.hpp の bernoulli) と同じ入出力の形。
#include <vector>
#include "neo/algo/count/nt/bernoulli.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
signed main() {
 Scanner in;
 PrinterSimd out;
 using Mint= ZMod<998244353>;
 int N;
 in >> N;
 out.print(bernoulli_numbers<Mint>(N));
 return 0;
}
