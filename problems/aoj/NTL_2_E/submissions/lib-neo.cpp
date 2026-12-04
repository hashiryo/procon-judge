// NeoLibrary の BigInt (neo/base/core/nt/BigInt.hpp) で余りを求める。
// 今の Library の lib.cpp (mylib/fft/BigInt.hpp) と同じ入出力の形。
#include <iostream>
#include "neo/base/core/nt/BigInt.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 BigInt A, B;
 cin >> A >> B;
 cout << A % B << '\n';
 return 0;
}
