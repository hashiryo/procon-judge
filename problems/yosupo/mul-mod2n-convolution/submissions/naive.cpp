// Library Checker の convolution/mul_mod2n_convolution の sol/naive.cpp の写し
// (yosupo06/library-checker-problems、testdata.toml の pin 5994acc)。
// 方式: 係数の組 (i, j) をすべて見て c[(i * j) mod 2^N] += a_i b_j を足す。O(4^N)。
// 変えた所は 2 つ。n <= 14 を前提にした assert を消したこと (大きい n は TLE にする) と、
// そのために i * j を long long で掛けるようにしたこと (int では n >= 16 であふれる)。
#include <cstdio>
#include <vector>

using namespace std;

constexpr int MOD = 998244353;
int mul(int a, int b) {
  return static_cast<int>(static_cast<unsigned long long>(a) * b % MOD);
}

int main() {
  int n;
  scanf("%d", &n);
  const int N = 1 << n, mask = N - 1;
  vector<int> a(N), b(N), c(N);
  for (int &i : a) scanf("%d", &i);
  for (int &i : b) scanf("%d", &i);
  for (int i = 0; i < N; i++)
    for (int j = 0; j < N; j++) {
      const int k = static_cast<int>(static_cast<long long>(i) * j & mask);
      c[k] += mul(a[i], b[j]);
      if (c[k] >= MOD) c[k] -= MOD;
    }
  for (int i = 0; i < N; i++) printf("%d%c", c[i], " \n"[i + 1 == N]);
}
