// BEST 定理 (NeoLibrary の best_theorem) で有向オイラー閉路の数を求める。
#include <utility>
#include <vector>
#include "neo/algo/count/graph/best_theorem.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
using Mint= ZMod<998244353>;
signed main() {
 ScannerSimd scan;
 Printer print;
 int N, M;
 scan >> N >> M;
 vector<pair<int, int>> es(M);
 scan >> es;
 print << best_theorem<Mint>(N, es) << '\n';
 return 0;
}
