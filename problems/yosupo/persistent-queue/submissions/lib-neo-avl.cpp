// procon-judge の problems/_shared/seqbal/AvlSequence.hpp (WeightBalancedTree の釣り合いを AVL に替えたもの) で書いた、永続の形。
// 版を vector に持ち、置き場が伸びたら gc で詰める (この問題は版を全部残すので、詰めても減らない)。
#include <vector>
#include "_shared/seqbal/AvlSequence.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
signed main() {
  Scanner in;
  Printer out;
  int Q;
  in >> Q;
  using P = AvlSequence<int, false, true>;
  vector<P> S(Q + 1);
  for (int i = 1; i <= Q; ++i) {
    int op, t;
    in >> op >> t;
    S[i] = S[++t];
    if (op) {
      out << S[i].pop_front() << '\n';
    } else {
      int x;
      in >> x;
      S[i].push_back(x);
    }
    if (P::pool_empty()) P::gc(S);
  }
  return 0;
}
