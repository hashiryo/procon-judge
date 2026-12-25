// https://yukicoder.me/problems/no/186
// 3 本の合同式 x ≡ X_i (mod Y_i) (0 <= X_i < Y_i <= 10^6) の最小の正整数解を出す。Y_i の積は 10^18 未満で、
// 法の最小公倍数が 2^64 に収まるので、NeoLibrary の chinese_remainder (解 x と lcm を返す側) で解ける。
// 最小の正整数解は、すべての X_i が 0 のとき lcm、それ以外は x。
#include <cstdio>
#include "neo/base/core/nt/chinese_remainder.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
using u32= unsigned;
using u64= unsigned long long;
signed main() {
 u32 x[3], y[3];
 for(int i= 0; i < 3; ++i) in >> x[i] >> y[i];
 auto res= chinese_remainder<u32>(x, y, 3);
 if(!res) out << "-1" << '\n';
 else out << (res->first == 0 ? res->second : res->first) << '\n';
}
