// abc331-f の愚直解。
// 文字列を持ち、書き換えは 1 文字を直し、回文の判定は範囲の前と後ろから 1 文字ずつ直接比べる。
// ハッシュもセグメント木も使わないので、reference.cpp と lib-neo.cpp とは別の考え方になる。
// O(NQ) なので、小さい入力でだけ使う。
#include <cstdio>
#include <iostream>
#include <string>
using namespace std;
int main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int n, q;
 if(!(cin >> n >> q)) return 1;
 string s;
 cin >> s;
 string out;
 for(int i= 0; i < q; ++i) {
  int t;
  cin >> t;
  if(t == 1) {
   int x;
   char c;
   cin >> x >> c;
   s[x - 1]= c;
  } else {
   int l, r;
   cin >> l >> r;
   --l;
   bool ok= true;
   for(int a= l, b= r - 1; a < b; ++a, --b)
    if(s[a] != s[b]) {
     ok= false;
     break;
    }
   out+= ok ? "Yes\n" : "No\n";
  }
 }
 fwrite(out.data(), 1, out.size(), stdout);
 return 0;
}
