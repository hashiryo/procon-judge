#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<Point<int>> ps(N);
 for(int i= 0; i < N; i++) in >> ps[i];
 if(N & 1) out << "NA" << '\n';
 else {
  Point p= ps[0] + ps[N / 2];
  bool isok= true;
  for(int i= N / 2; i--;) isok&= p == ps[i] + ps[N / 2 + i];
  if(isok) out.fixed(10), out <<0.5 * p.x << " " << 0.5 * p.y << '\n';
  else out << "NA" << '\n';
 }
 return 0;
}
