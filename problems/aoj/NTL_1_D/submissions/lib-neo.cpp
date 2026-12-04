// lib.cpp の Factors を NeoLibrary の Factors に替えたもの (totient も neo/base/core/nt/factors.hpp にある)。
#include <iostream>
#include "neo/base/core/nt/factors.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 long long n;
 cin >> n;
 cout << totient(n) << '\n';
 return 0;
}
