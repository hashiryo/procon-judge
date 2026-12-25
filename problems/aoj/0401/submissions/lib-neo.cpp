#include <iostream>
#include <vector>
#include "neo/algo/compute/game/ImpartialGame.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Game= pair<int, int>;
 auto f= [&](const Game& g) {
  vector<Game> ret;
  if(g.first > 0) ret.emplace_back(g), ret.back().first--;
  for(int i= min(g.first, g.second); i > 0; i--) ret.emplace_back(g), ret.back().second-= i;
  if(g.second > 0) ret.emplace_back(g), ret.back().first++, ret.back().second--;
  return ret;
 };
 ImpartialGame<Game, decltype(f)> ig(f);
 int sum= 0, N;
 in >> N;
 while(N--) {
  int w, b;
  in >> w >> b;
  sum^= ig.eval(Game(w, b));
 }
 out << !sum << '\n';
 return 0;
}
