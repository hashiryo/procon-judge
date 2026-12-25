// s を周期 N で繰り返した列の各位置から、t が何回続けて現れるかを、位置ごとの移動先を
// たどって求める。部分列の比較はローリングハッシュ (法 2^61 - 1)。
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/RollingHash.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 string s, t;
 in >> s >> t;
 int N= s.length(), M= t.length();
 string ss= s;
 for(int i= (M + N - 1) / N; i--;) ss+= s;
 RollingHash rs(ss), rt(t);
 vector<int> next(N, -1);
 auto th= rt.sub(0).hash();
 for(int i= 0; i < N; ++i)
  if(rs.sub(i, i + M).hash() == th) next[i]= (i + M) % N;
 vector<int> dep(N, -1), path;
 int ans= 0;
 for(int i= 0; i < N; ++i) {
  // 長さが決まっている位置か、次の無い位置か、始めの位置に戻るまでたどる。たどった位置は最大 N 個なので再帰は使わない。
  path.clear();
  int v= i;
  while(v != -1 && dep[v] == -1 && (v != i || path.empty())) path.push_back(v), v= next[v];
  int d= v == -1 ? -1 : dep[v] != -1 ? dep[v] : N;  // 始めに戻ったら限りなく続くので N 以上にする
  for(int k= int(path.size()); k--;) dep[path[k]]= ++d;
  ans= max(ans, d);
 }
 out << (ans >= N ? -1 : ans) << '\n';
 return 0;
}
