// NeoLibrary の PersistentQueue (永続キュー) で書いたもの。版ごとに末尾へ足す・先頭を除く。
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/seq/PersistentQueue.hpp"
using namespace std;
signed main() {
  Scanner in;
  Printer out;
  int Q;
  in >> Q;
  PersistentQueue<int> pq;
  using V = PersistentQueue<int>::version_type;
  vector<V> S(Q + 1, PersistentQueue<int>::kEmpty);
  for (int i = 1; i <= Q; ++i) {
    int op, t;
    in >> op >> t;
    const V v = S[t + 1];
    if (op) {
      out << pq.front(v) << '\n';
      S[i] = pq.pop(v);
    } else {
      int x;
      in >> x;
      S[i] = pq.push(v, x);
    }
  }
  return 0;
}
