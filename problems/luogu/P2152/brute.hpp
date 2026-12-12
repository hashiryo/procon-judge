#pragma once
#include <string>
#include <utility>

// pj testdata crosscheck の愚直解。十進の文字列のまま 2 進 gcd (Stein の方法) を取る。
// 割り算を使わず、偶数を 2 で割ることと引き算だけで進む。参照実装 (Euclid の割り算) とは
// 別の考え方で、小さい種 (seed 1000 以上、30 桁まで) だけで使う。
namespace p2152_brute {
using std::string;

inline string trim(const string &s) {
  std::size_t p = 0;
  while (p + 1 < s.size() && s[p] == '0') ++p;
  return s.substr(p);
}

inline bool less_than(const string &a, const string &b) {
  if (a.size() != b.size()) return a.size() < b.size();
  return a < b;
}

// a >= b のとき a - b。
inline string sub(const string &a, const string &b) {
  string r(a.size(), '0');
  int borrow = 0;
  for (int i = (int)a.size() - 1, j = (int)b.size() - 1; i >= 0; --i, --j) {
    int d = (a[i] - '0') - (j >= 0 ? b[j] - '0' : 0) - borrow;
    if (d < 0) d += 10, borrow = 1;
    else borrow = 0;
    r[i] = (char)('0' + d);
  }
  return trim(r);
}

inline bool is_even(const string &s) { return (s.back() - '0') % 2 == 0; }

inline string half(const string &s) {
  string r;
  int rem = 0;
  for (char c : s) {
    const int cur = rem * 10 + (c - '0');
    r.push_back((char)('0' + cur / 2));
    rem = cur % 2;
  }
  return trim(r);
}

inline string dbl(const string &s) {
  string r(s.size() + 1, '0');
  int carry = 0;
  for (int i = (int)s.size() - 1; i >= 0; --i) {
    const int cur = (s[i] - '0') * 2 + carry;
    r[i + 1] = (char)('0' + cur % 10);
    carry = cur / 10;
  }
  r[0] = (char)('0' + carry);
  return trim(r);
}

inline string gcd_decimal(const string &sa, const string &sb) {
  string u = trim(sa), v = trim(sb);
  if (u == "0") return v;
  if (v == "0") return u;
  int shift = 0;
  while (is_even(u) && is_even(v)) u = half(u), v = half(v), ++shift;
  while (is_even(u)) u = half(u);
  for (;;) {
    while (is_even(v)) v = half(v);
    if (less_than(v, u)) std::swap(u, v);
    v = sub(v, u);
    if (v == "0") break;
  }
  while (shift--) u = dbl(u);
  return u;
}
}  // namespace p2152_brute

struct Solver {
  std::string a, b;
  Solver(const std::string &sa, const std::string &sb)
      : a(p2152_brute::trim(sa)), b(p2152_brute::trim(sb)) {}
  void run() { a = p2152_brute::gcd_decimal(a, b); }
  std::string answer() const { return a; }
};
