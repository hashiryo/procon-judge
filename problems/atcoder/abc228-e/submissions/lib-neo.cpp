// NeoLibrary の ModIntExp (neo/base/core/algebra/ModIntExp.hpp) で M^(K^N) を出す。
// 今の Library の lib.cpp (mylib/algebra/ModInt_Exp.hpp) と同じ算法で、指数を λ の塔で持つ。
// Neo の型には入出力の演算子が無いので、整数で読んでから組み立て、値は val() で出す。
#include <iostream>
#include "neo/base/core/algebra/ModIntExp.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ModIntExp<998244353>;
 unsigned long long n, k, m;
 in >> n >> k >> m;
 Mint mn(m), mk(k), nn(n);
 out << mn.pow(mk.pow(nn)).val() << '\n';
 return 0;
}
