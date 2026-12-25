// ポテンシャルUF
#include <iostream>
#include <map>
#include <string>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 while(in >> N && N != 0) {
  PotentializedUnionFind<long long> uf(2 * N);
  int cnt= 0;
  map<string, int> mp;
  bool isok= true;
  for(int i= 0; i < N; i++) {
   string one, A, eq, pow, B;
   in >> one >> A >> eq >> pow >> B;
   if(!isok) continue;
   int a, b;
   if(auto it= mp.find(A); it != mp.end()) a= it->second;
   else a= mp[A]= cnt++;
   if(auto it= mp.find(B); it != mp.end()) b= it->second;
   else b= mp[B]= cnt++;
   pow= pow.substr(3);
   int x= stoi(pow);
   isok&= uf.unite(a, b, x) != 2;
  }
  out << (isok ? "Yes" : "No") << '\n';
 }
 return 0;
}
