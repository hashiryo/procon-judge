// Library Checker の big_integer/division_of_hex_big_integers
// (yosupo06/library-checker-problems、testdata.toml の pin 5994acc) の素朴解。
// sol には correct.cpp しか無いので、16 進の桁ごとの筆算の割り算を書いた。
// 1 桁ごとに割る数を最大 15 回引くので、時間は桁数の積に比例し、大きいケースは TLE する。
#include <algorithm>

#include "pj.hpp"

namespace {

int hex_value(char c) { return c <= '9' ? c - '0' : c - 'A' + 10; }

char hex_digit(int d) { return d < 10 ? char('0' + d) : char('A' + d - 10); }

// 16 進の桁を値で持つ。どちらも最上位が先頭で、先頭に 0 は無い (0 は空)。
using Digits = vector<unsigned char>;

Digits to_digits(const string& s) {
  Digits d;
  d.reserve(s.size());
  for (char c : s) d.push_back((unsigned char)hex_value(c));
  return d;
}

// a < b
bool less_digits(const Digits& a, const Digits& b) {
  if (a.size() != b.size()) return a.size() < b.size();
  return lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
}

// a - b。a >= b とする。
void sub_digits(Digits& a, const Digits& b) {
  int i = (int)a.size() - 1, j = (int)b.size() - 1, borrow = 0;
  while (i >= 0) {
    int d = (int)a[i] - borrow;
    if (j >= 0) d -= (int)b[j--];
    if (d < 0) {
      d += 16;
      borrow = 1;
    } else {
      borrow = 0;
    }
    a[i--] = (unsigned char)d;
  }
  size_t z = 0;
  while (z < a.size() && a[z] == 0) ++z;
  a.erase(a.begin(), a.begin() + (ptrdiff_t)z);
}

string to_hex(const Digits& d) {
  if (d.empty()) return "0";
  string s;
  s.reserve(d.size());
  for (unsigned char v : d) s.push_back(hex_digit(v));
  return s;
}

}  // namespace

int main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  string out;
  while (t--) {
    string a = read_token(), b = read_token();
    Digits divisor = to_digits(b), rem, quo;
    quo.reserve(a.size());
    for (char c : a) {
      // rem = rem * 16 + 桁
      int carry = hex_value(c);
      for (int i = (int)rem.size() - 1; i >= 0; --i) {
        int v = (int)rem[i] * 16 + carry;
        rem[i] = (unsigned char)(v & 15);
        carry = v >> 4;
      }
      if (carry) rem.insert(rem.begin(), (unsigned char)carry);
      // 引ける回数が商の桁になる。
      int qd = 0;
      while (!less_digits(rem, divisor)) {
        sub_digits(rem, divisor);
        ++qd;
      }
      quo.push_back((unsigned char)qd);
    }
    size_t z = 0;
    while (z + 1 < quo.size() && quo[z] == 0) ++z;
    quo.erase(quo.begin(), quo.begin() + (ptrdiff_t)z);
    out += to_hex(quo);
    out.push_back(' ');
    out += to_hex(rem);
    out.push_back('\n');
  }
  fwrite(out.data(), 1, out.size(), stdout);
}
