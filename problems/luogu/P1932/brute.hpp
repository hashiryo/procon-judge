#pragma once
#include <string>
#include <vector>

// pj testdata crosscheck の愚直解。十進の桁をそのまま並べた筆算で、和、差、積、商、余りを出す。
// 整数は符号と 10 進の桁 (下位から、1 桁 1 要素) で持ち、割り算は小学校の筆算と同じく
// 上の桁から 1 桁ずつ商を 0..9 から選んで引く。小さい種 (seed 1000 以上、25 桁まで) だけで使う。
namespace p1932_brute {
using digits = std::vector<int>;

inline void trim(digits &a) {
  while (a.size() > 1 && a.back() == 0) a.pop_back();
}

inline digits parse(const std::string &s, bool &neg) {
  neg = false;
  std::size_t p = 0;
  while (p < s.size() && (s[p] == '-' || s[p] == '+')) {
    if (s[p] == '-') neg = !neg;
    ++p;
  }
  digits d;
  for (std::size_t i = s.size(); i-- > p;) d.push_back(s[i] - '0');
  trim(d);
  if (d.size() == 1 && d[0] == 0) neg = false;
  return d;
}

inline int cmp_abs(const digits &a, const digits &b) {
  if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
  for (std::size_t i = a.size(); i-- > 0;)
    if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
  return 0;
}

inline digits add_abs(const digits &a, const digits &b) {
  digits r;
  int carry = 0;
  for (std::size_t i = 0; i < a.size() || i < b.size() || carry; ++i) {
    int t = carry;
    if (i < a.size()) t += a[i];
    if (i < b.size()) t += b[i];
    r.push_back(t % 10);
    carry = t / 10;
  }
  trim(r);
  return r;
}

// a >= b のとき a - b。
inline digits sub_abs(const digits &a, const digits &b) {
  digits r(a.size());
  int borrow = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    int t = a[i] - borrow - (i < b.size() ? b[i] : 0);
    if (t < 0) t += 10, borrow = 1;
    else borrow = 0;
    r[i] = t;
  }
  trim(r);
  return r;
}

inline digits mul_abs(const digits &a, const digits &b) {
  digits r(a.size() + b.size(), 0);
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j) r[i + j] += a[i] * b[j];
  int carry = 0;
  for (std::size_t i = 0; i < r.size(); ++i) {
    const int t = r[i] + carry;
    r[i] = t % 10;
    carry = t / 10;
  }
  trim(r);
  return r;
}

inline digits mul_small(const digits &a, int m) {
  if (m == 0) return digits{0};
  digits r;
  int carry = 0;
  for (std::size_t i = 0; i < a.size() || carry; ++i) {
    int t = carry;
    if (i < a.size()) t += a[i] * m;
    r.push_back(t % 10);
    carry = t / 10;
  }
  trim(r);
  return r;
}

// 筆算の割り算。b > 0。
inline void divmod_abs(const digits &a, const digits &b, digits &q, digits &r) {
  q.assign(a.size(), 0);
  r = digits{0};
  for (std::size_t i = a.size(); i-- > 0;) {
    r.insert(r.begin(), 0);
    r[0] += a[i];
    trim(r);
    int qd = 0;
    for (int t = 9; t >= 1; --t)
      if (cmp_abs(mul_small(b, t), r) <= 0) {
        qd = t;
        break;
      }
    if (qd) r = sub_abs(r, mul_small(b, qd));
    q[i] = qd;
  }
  trim(q);
  trim(r);
}

struct Int {
  bool neg = false;
  digits d{0};
};

inline Int make(const std::string &s) {
  Int v;
  v.d = parse(s, v.neg);
  return v;
}

inline Int add(const Int &a, const Int &b) {
  Int r;
  if (a.neg == b.neg) {
    r.d = add_abs(a.d, b.d), r.neg = a.neg;
  } else if (cmp_abs(a.d, b.d) >= 0) {
    r.d = sub_abs(a.d, b.d), r.neg = a.neg;
  } else {
    r.d = sub_abs(b.d, a.d), r.neg = b.neg;
  }
  trim(r.d);
  if (r.d.size() == 1 && r.d[0] == 0) r.neg = false;
  return r;
}

inline Int sub(const Int &a, const Int &b) {
  Int nb = b;
  if (!(nb.d.size() == 1 && nb.d[0] == 0)) nb.neg = !nb.neg;
  return add(a, nb);
}

inline Int mul(const Int &a, const Int &b) {
  Int r;
  r.d = mul_abs(a.d, b.d);
  r.neg = a.neg != b.neg;
  if (r.d.size() == 1 && r.d[0] == 0) r.neg = false;
  return r;
}

inline void divmod(const Int &a, const Int &b, Int &q, Int &r) {
  divmod_abs(a.d, b.d, q.d, r.d);
  q.neg = a.neg != b.neg, r.neg = a.neg;
  if (q.d.size() == 1 && q.d[0] == 0) q.neg = false;
  if (r.d.size() == 1 && r.d[0] == 0) r.neg = false;
}

inline std::string str(const Int &v) {
  std::string s;
  if (v.neg) s.push_back('-');
  for (std::size_t i = v.d.size(); i-- > 0;) s.push_back((char)('0' + v.d[i]));
  return s;
}
}  // namespace p1932_brute

struct Solver {
  std::string sa, sb;
  std::vector<std::string> res;
  Solver(const std::string &a, const std::string &b) : sa(a), sb(b) {}
  void run() {
    using namespace p1932_brute;
    const Int a = make(sa), b = make(sb);
    Int q, r;
    divmod(a, b, q, r);
    res = {str(add(a, b)), str(sub(a, b)), str(mul(a, b)), str(q), str(r)};
  }
  std::vector<std::string> answers() const { return res; }
};
