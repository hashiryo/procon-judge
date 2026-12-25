// 融合永続, substr, insert, truncate
// NeoLibrary の neo/base/ds/string/PersistentString.hpp (永続文字列) で書いたもの。
// S[a, b) を取り出して S の c 文字目の後ろに挿み、先頭の M 文字を残す。
// 置き場が伸びたら gc で今の列から届く節と葉だけを詰める。
#include <iostream>
#include <string>
#include "neo/base/ds/string/PersistentString.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
  int M;
  in >> M;
  string str;
  in >> str;
  PersistentString s(str);
  int N;
  in >> N;
  while (N--) {
    int a, b, c;
    in >> a >> b >> c;
    const PersistentString t = s.substr(a, b - a);
    s.insert(c, t);
    s.truncate(M);
    if (PersistentString::pool_empty()) PersistentString::gc(s);
  }
  const string ans = s.to_string();
  out << ans << '\n';
  return 0;
}
