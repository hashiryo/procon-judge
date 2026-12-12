#pragma once
#include <utility>
#include <vector>

// 比べ相手の参照実装 (ライブラリを読まない)。法 M を素数べき p^e に分け、
//   n! = p^{v_p(n!)} U(n),  U(n) = Π_{1<=i<=n} (i / p^{v_p(i)}) mod p^e
// を使う。U(n) = f(n) U(⌊n/p⌋)、f(n) = f(p^e)^{⌊n/p^e⌋} f(n mod p^e) で、f は p で割れない
// 数の積の周期表 (p^e が 1 つの周期)。C(n, r) = p^v U(n) / (U(r) U(n-r)) mod p^e で、
// v >= e のときは 0。前計算は Σ p^e <= 10^6、1 問は各素数べきの log_p n に比例する。
// 最後に中国剰余定理で法 M の値に束ねる。
namespace loj181_reference {
using u64 = unsigned long long;
using u128 = unsigned __int128;

// a の法 m での逆元。a は m と互いに素。
inline u64 inv_mod(u64 a, u64 m) {
  long long old_r = (long long)a, r = (long long)m, old_s = 1, s = 0;
  while (r) {
    const long long q = old_r / r;
    const long long nr = old_r - q * r, ns = old_s - q * s;
    old_r = r, r = nr, old_s = s, s = ns;
  }
  old_s %= (long long)m;
  if (old_s < 0) old_s += (long long)m;
  return (u64)old_s;
}

struct PrimePower {
  int p = 1, e = 1, pe = 1;
  std::vector<unsigned> fac;

  void init(int p_, int e_) {
    p = p_, e = e_, pe = 1;
    for (int k = 0; k < e; ++k) pe *= p;
    fac.assign(pe, 1);
    for (int t = 1; t < pe; ++t) fac[t] = (unsigned)((u64)fac[t - 1] * (t % p ? t : 1) % pe);
  }
  // Π_{1<=i<=n, p∤i} i mod p^e
  u64 block_fact(u64 n) const {
    const u64 blocks = n / pe;
    const u64 res = (blocks & 1) ? (u64)fac[pe - 1] : 1;
    return (u128)res * fac[n % pe] % pe;
  }
  // U(n) = Π_{1<=i<=n} (i / p^{v_p(i)}) mod p^e
  u64 unit_part(u64 n) const {
    u64 res = 1;
    while (n) res = (u128)res * block_fact(n) % pe, n /= p;
    return res;
  }
  // v_p(n!)
  u64 vp_fact(u64 n) const {
    u64 s = 0;
    while (n) n /= p, s += n;
    return s;
  }
  int eval(u64 n, u64 r) const {
    const u64 s = n - r;
    const u64 v = vp_fact(n) - vp_fact(r) - vp_fact(s);
    if (v >= (u64)e) return 0;
    u64 res = unit_part(n);
    res = (u128)res * inv_mod(unit_part(r), pe) % pe;
    res = (u128)res * inv_mod(unit_part(s), pe) % pe;
    for (u64 k = 0; k < v; ++k) res = (u128)res * (u64)p % pe;
    return (int)res;
  }
};

inline std::vector<std::pair<int, int>> factorize(int m) {
  std::vector<std::pair<int, int>> f;
  for (int p = 2; (long long)p * p <= m; ++p)
    if (m % p == 0) {
      int e = 0;
      while (m % p == 0) m /= p, ++e;
      f.emplace_back(p, e);
    }
  if (m > 1) f.emplace_back(m, 1);
  return f;
}
}  // namespace loj181_reference

class Solver {
 public:
  explicit Solver(int mod) : mod_(mod) {}
  void build() {
    if (mod_ <= 1) return;
    for (const auto &[p, e] : loj181_reference::factorize(mod_)) {
      parts_.emplace_back();
      parts_.back().init(p, e);
    }
    for (const auto &part : parts_) {
      const unsigned long long mi = (unsigned long long)(mod_ / part.pe);
      const unsigned long long inv = loj181_reference::inv_mod(mi % part.pe, (unsigned long long)part.pe);
      coeff_.push_back((unsigned long long)((unsigned __int128)mi * inv % mod_));
    }
  }
  int query(long long n, long long r) const {
    if (mod_ <= 1 || r < 0 || n < r) return 0;
    unsigned long long x = 0;
    for (std::size_t i = 0; i < parts_.size(); ++i) {
      const unsigned long long ri =
          (unsigned long long)parts_[i].eval((unsigned long long)n, (unsigned long long)r);
      x += (unsigned long long)((unsigned __int128)ri * coeff_[i] % mod_);
      if (x >= (unsigned long long)mod_) x -= (unsigned long long)mod_;
    }
    return (int)x;
  }

 private:
  int mod_;
  std::vector<loj181_reference::PrimePower> parts_;
  std::vector<unsigned long long> coeff_;
};
