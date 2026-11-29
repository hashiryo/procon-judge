// lib.cpp の SkewHeap を NeoLibrary のもの (neo/base/ds/set/SkewHeap.hpp) にした。insert は push、extract は pop。
#include <iostream>
#include <string>
#include "neo/base/ds/set/SkewHeap.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 SkewHeap<int> S;
 string op;
 while(cin >> op && op != "end") {
  if(op[0] == 'i') {
   int k;
   cin >> k;
   S.push(k);
  } else cout << S.pop() << '\n';
 }
 return 0;
}
