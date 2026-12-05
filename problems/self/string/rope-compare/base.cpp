// 自作の問題。JOI 春合宿 2012 の「コピー＆ペースト」に、2 つの部分文字列の辞書順の大小を問うクエリを混ぜた問題。
// 永続の列の木 (葉に要素を詰めた形) にハッシュのモノイドを載せた実装の書き比べに使う。設計は algo-notes の
// notes/string-library-design.md にある。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const string &s, int m);           // 初期の文字列と、長さの上限
//     void copy_paste(int a, int b, int c);     // s[a, b) をコピーして、もとの列の c 文字目の後ろに貼る
//     int compare(int a, int b, int c, int d);  // s[a, b) と s[c, d) の辞書順 (-1、0、1)
//   };
//
// 入力の 1 行目は長さの上限 M、2 行目は初期の文字列 S (長さ 1 以上 M 以下)、3 行目はクエリの数 Q。
// 続く Q 行は、次のどちらか。
//   0 a b c      S[a, b) をコピーして、S の c 文字目の後ろに貼り、M 文字を超えた分を切り捨てる (0 <= a <= b <= |S|、0 <= c <= |S|)
//   1 a b c d    S[a, b) と S[c, d) の辞書順を答える (0 <= a <= b <= |S|、0 <= c <= d <= |S|。空の部分列も許す)
// 文字は英小文字。比較のクエリの答えを 1 行ずつ出す。
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "reference.hpp"
#endif
#include SUBMISSION_HPP

namespace {
struct Query {
  int t, a, b, c, d;
};
}  // namespace

signed main() {
  int m;
  must_scan(scanf("%d", &m), 1);
  string s = read_token();
  int q;
  must_scan(scanf("%d", &q), 1);
  vector<Query> qs(q);
  for (auto &e : qs) {
    must_scan(scanf("%d", &e.t), 1);
    e.d = 0;
    if (e.t == 0) must_scan(scanf("%d %d %d", &e.a, &e.b, &e.c), 3);
    else must_scan(scanf("%d %d %d %d", &e.a, &e.b, &e.c, &e.d), 4);
  }

  vector<signed char> ans;
  ans.reserve(qs.size());
  long long ns = 0;
  {
    auto t0 = chrono::steady_clock::now();
    Solver sol(s, m);
    for (auto &e : qs) {
      if (e.t == 0) sol.copy_paste(e.a, e.b, e.c);
      else ans.push_back((signed char)sol.compare(e.a, e.b, e.c, e.d));
    }
    auto t1 = chrono::steady_clock::now();
    ns = chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();
  }

  string out;
  for (signed char x : ans) out += x < 0 ? "-1\n" : x > 0 ? "1\n" : "0\n";
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics(ns);
}
