// https://yukicoder.me/problems/no/2012
// 点 (x_j, -y_j) を凸包チャートに足し、方向 (y_i, x_i) で最大を引くと x_j y_i - x_i y_j の最大、つまり
// 三角形 O P_i P_j の面積の 2 倍の符号つきの値になる。i をすべて試せば、符号を入れ替えた向きも入るので
// 面積の最大の 2 倍が残る。
#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/algo/optimize/line/ConvexHullTrickXY.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> x(N), y(N);
 ConvexHullTrickXY<long long> cht;
 for(int i= 0; i < N; ++i) in >> x[i] >> y[i], cht.insert(x[i], -y[i]);
 long long ans= 0;
 for(int i= N; i--;) ans= max(ans, cht.get_max(y[i], x[i]));
 out << ans << '\n';
 return 0;
}
