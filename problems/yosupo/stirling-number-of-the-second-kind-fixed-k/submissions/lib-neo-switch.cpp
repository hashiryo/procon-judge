// 第 2 種スターリング数 S(K..N, K) を、K と len = N - K + 1 を見て 2 つの形から選んで出す。
// 積の形 (lib-neo-prod.cpp): Π_{i=1}^{K} (1 - i x) を poly_product の切り詰めで作り、その逆元を取る。
//   Σ_{n>=0} S(n+K, K) x^n = 1 / Π_{i=1}^{K} (1 - i x) なので、答えは逆元の先頭 len 項。
// fps::pow の形 (lib-neo.cpp): (e^x - 1)^K を exp と log で作り、n!/K! 倍する。
// 手元 (Apple M2 Max、SIMDe) の測定 (N = 500000 の格子、実行時間の ms) では、
//   K = 0 のときは fps::pow の形が速い (fps::pow 10 対 積の形 40。積の形は len 項の逆元を回す)。
//   K > 0 では K <= len のとき積の形が速く (K = 200000、len = 300001 で 積の形 120〜140 対 fps::pow 160〜180)、
//   K > len のとき fps::pow の形が速い (K = 300000、len = 200001 で fps::pow 100〜140 対 積の形 150〜170)。
//   積の形は葉が K 本の積の木と逆元 1 回、fps::pow の形は exp と log なので、K が len に比べて大きいほど後者が勝つ。
// 入出力は NeoLibrary の Scanner と Printer (neo/base/core/io/) で行う (lib-neo.cpp、lib-neo-prod.cpp と同じ)。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/poly/fps.hpp"
#include "neo/base/core/poly/poly_product.hpp"

using Mint = ZMod<998244353>;

signed main() {
  Scanner in;
  Printer out;
  int n, k;
  in >> n >> k;
  const int len = n - k + 1;
  if (k == 0 || k > len) {
    // fps::pow の形。S(n, k) = n!/k! [x^n] (e^x - 1)^k。
    const int N = n + 1;
    std::vector<Mint> fact(N), ifact(N);
    fact[0] = 1;
    for (int i = 1; i < N; ++i) fact[i] = fact[i - 1] * Mint(i);
    ifact[N - 1] = fact[N - 1].inv();
    for (int i = N - 1; i > 0; --i) ifact[i - 1] = ifact[i] * Mint(i);
    std::vector<Mint> f(N);
    for (int i = 1; i < N; ++i) f[i] = ifact[i];
    const std::vector<Mint> g = fps::pow(f, (unsigned long long)k, N);
    const Mint ik = ifact[k];
    for (int i = k; i <= n; ++i) out << (g[i] * fact[i] * ik).val() << (i < n ? ' ' : '\n');
  } else {
    // 積の形。答えは Π_{i=1}^{K} (1 - i x) の逆元の先頭 len 項。
    std::vector<std::vector<Mint>> fs(k);
    for (int i = 0; i < k; ++i) fs[i] = {Mint(1), -Mint(i + 1)};
    std::vector<Mint> p = poly_product(std::move(fs), len);
    // poly_product は先頭 len 項に 0 を詰めて返す。fps::inv は f が n 項より短くてもよいので、
    // 積の次数より後ろの 0 を落として渡す (K が小さいと、詰めた分だけ変換の長さが伸びる)。
    while (!p.empty() && p.back() == Mint(0)) p.pop_back();
    const std::vector<Mint> q = fps::inv(p, len);
    for (int i = 0; i < len; ++i) out << q[i].val() << (i + 1 < len ? ' ' : '\n');
  }
}
