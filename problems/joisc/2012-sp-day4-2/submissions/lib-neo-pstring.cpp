// 融合永続, substr, insert, truncate
// NeoLibrary の neo/base/ds/string/PersistentString.hpp (永続文字列) で書いたもの。
// S[a, b) を取り出して S の c 文字目の後ろに挿み、先頭の M 文字を残す。
// 置き場が伸びたら gc で今の列から届く節と葉だけを詰める。
#include <iostream>
#include <string>
#include "neo/base/ds/string/PersistentString.hpp"
using namespace std;
signed main() {
  cin.tie(0);
  ios::sync_with_stdio(false);
  int M;
  cin >> M;
  string str;
  cin >> str;
  PersistentString s(str);
  int N;
  cin >> N;
  while (N--) {
    int a, b, c;
    cin >> a >> b >> c;
    const PersistentString t = s.substr(a, b - a);
    s.insert(c, t);
    s.truncate(M);
    if (PersistentString::pool_empty()) PersistentString::gc(s);
  }
  const string ans = s.to_string();
  cout << ans << '\n';
  return 0;
}
