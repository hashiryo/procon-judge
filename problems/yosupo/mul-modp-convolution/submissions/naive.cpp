// Library Checker の convolution/mul_modp_convolution の sol/naive.cpp の写し
// (yosupo06/library-checker-problems、testdata.toml の pin 5994acc)。
// 方式: 係数の組 (i, j) をすべて見て c[(i * j) mod P] += a_i b_j を足す。O(P^2)。
// 変えた所は 3 つ。ACL の modint998244353 を、unsigned long long の積と % に置き換えたこと、
// P < 2^14 を前提にした assert を消したこと (大きい P は TLE にする)、そのために i * j を
// unsigned long long で掛けるようにしたこと (int では P > 46340 であふれる)。
#include <cstdio>
#include <vector>

using namespace std;

constexpr unsigned MOD = 998244353;

int main() {
  int P;
  scanf("%d", &P);
  vector<unsigned> a(P), b(P), c(P);
  for (unsigned &x : a) scanf("%u", &x);
  for (unsigned &x : b) scanf("%u", &x);
  for (int i = 0; i < P; i++)
    for (int j = 0; j < P; j++) {
      unsigned &d = c[static_cast<unsigned long long>(i) * j % P];
      d = static_cast<unsigned>((d + static_cast<unsigned long long>(a[i]) * b[j]) % MOD);
    }
  for (int i = 0; i < P; i++) printf("%u%c", c[i], " \n"[i + 1 == P]);
}
