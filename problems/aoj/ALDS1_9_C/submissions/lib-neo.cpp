// NeoLibrary の MeldableHeap (neo/base/ds/set/MeldableHeap.hpp)。大きい鍵から出すので Compare は std::greater。
#include <functional>
#include <iostream>
#include <string>
#include "neo/base/ds/set/MeldableHeap.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 MeldableHeap<int, greater<int>> q;
 for(string op; cin >> op && op != "end";) {
  if(op[0] == 'i') {
   int k;
   cin >> k;
   q.push(k);
  } else cout << q.pop() << '\n';
 }
 return 0;
}
