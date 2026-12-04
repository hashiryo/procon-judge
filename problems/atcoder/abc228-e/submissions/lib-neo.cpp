// NeoLibrary の ModIntExp (neo/base/core/algebra/ModIntExp.hpp) で M^(K^N) を出す。
// 今の Library の lib.cpp (mylib/algebra/ModInt_Exp.hpp) と同じ算法で、指数を λ の塔で持つ。
// Neo の型には入出力の演算子が無いので、整数で読んでから組み立て、値は val() で出す。
#include <iostream>
#include "neo/base/core/algebra/ModIntExp.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 using Mint= ModIntExp<998244353>;
 unsigned long long n, k, m;
 cin >> n >> k >> m;
 Mint mn(m), mk(k), nn(n);
 cout << mn.pow(mk.pow(nn)).val() << '\n';
 return 0;
}
