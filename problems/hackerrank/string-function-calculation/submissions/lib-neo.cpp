// 接尾辞木の節ごとに、出現する接尾辞の数 r - l と深さ hh の積の最大を求める。
#include <iostream>
#include <string>
#include "neo/base/ds/string/SuffixTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 string t;
 in >> t;
 SuffixTree st(t);
 long long ans= 0;
 for(auto [l, r, h, hh]: st) {
  ans= max(ans, (long long)(r - l) * hh);
 }
 out << ans << '\n';
 return 0;
}
