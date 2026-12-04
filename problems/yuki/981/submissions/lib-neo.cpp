// lib.cpp の mod_kth_root を NeoLibrary の kth_root_mod に替えたもの (引数の順が k, y, p)。
#include <iostream>
#include "neo/algo/compute/nt/kth_root_mod.hpp"
using namespace std;
int main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 int T;
 cin >> T;
 while(T--) {
  long long p, a;
  unsigned long long k;
  cin >> p >> k >> a;
  cout << kth_root_mod(k, a, p) << '\n';
 }
 return 0;
}
