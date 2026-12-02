// Library Checker の big_integer/multiplication_of_hex_big_integers
// (yosupo06/library-checker-problems、testdata.toml の pin 5994acc) の素朴解。
// sol には correct.cpp しか無いので、16 進の桁ごとの筆算を書いた。
// 時間は桁数の積に比例するので、大きいケースは TLE する。
#include <algorithm>

#include "pj.hpp"

namespace {

int hex_value(char c) { return c <= '9' ? c - '0' : c - 'A' + 10; }

char hex_digit(int d) { return d < 10 ? char('0' + d) : char('A' + d - 10); }

// 符号なし・先頭 0 なしの 16 進文字列どうしの積 (筆算)。
string mul_abs(const string& a, const string& b) {
  int n = (int)a.size(), m = (int)b.size();
  vector<unsigned char> c(n + m, 0);  // 16 進の 1 桁を値で持つ。c[0] が最上位
  for (int i = n - 1; i >= 0; --i) {
    int ai = hex_value(a[i]);
    unsigned carry = 0;
    for (int j = m - 1; j >= 0; --j) {
      unsigned cur = c[i + j + 1] + (unsigned)(ai * hex_value(b[j])) + carry;
      c[i + j + 1] = (unsigned char)(cur & 15);
      carry = cur >> 4;
    }
    c[i] = (unsigned char)carry;
  }
  string r;
  r.reserve(c.size());
  for (unsigned char d : c) r.push_back(hex_digit(d));
  size_t z = 0;
  while (z + 1 < r.size() && r[z] == '0') ++z;
  r.erase(r.begin(), r.begin() + (ptrdiff_t)z);
  return r;
}

}  // namespace

int main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  string out;
  while (t--) {
    string a = read_token(), b = read_token();
    bool na = a[0] == '-', nb = b[0] == '-';
    if (na) a.erase(a.begin());
    if (nb) b.erase(b.begin());
    string c = mul_abs(a, b);
    if (na != nb && c != "0") c.insert(c.begin(), '-');
    out += c;
    out.push_back('\n');
  }
  fwrite(out.data(), 1, out.size(), stdout);
}
