// https://codeforces.com/problemset/problem/786/A
//
// n 個のマス 0..n-1 が円状に並び、駒を置く。2 人は交互に、自分の手の集合の数 s だけ駒を時計回りに動かす
// (x -> (x + s) mod n)。駒が 0 にある手番の人は動けず負ける。開始位置 1..n-1 のそれぞれについて、
// Rick の手番で始めた結果と Morty の手番で始めた結果 (Win / Lose / Loop、手番の人から見た勝敗) を出す。
//
// 入力: n、Rick の手の数と手の列、Morty の手の数と手の列。制約は 2 <= n <= 7000、
// それぞれの手の集合は大きさ 1 以上 n - 1 以下で、1..n - 1 の相異なる整数。
// 出力: 2 行。1 行目は Rick の手番で始めた開始位置 1..n-1 の結果、2 行目は Morty の手番で始めた結果を、空白で区切る。
// Codeforces のページは 403 で開けなかったので、入出力の形は記憶によっていて、原典とは突き合わせていない。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, vector<int> rick, vector<int> morty);  // 計測区間の外。
//     void run();                                          // ここだけ測る。
//     vector<int> answer() const;  // 2 (n - 1) 個: 開始位置 i = 1..n-1 ごとに Rick の番、Morty の番。
//                                  // 1 = Win, -1 = Lose, 0 = Loop
//   };
// テストデータは自作 (gen.py)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  auto read_moves = [&] {
    int k;
    must_scan(scanf("%d", &k), 1);
    vector<int> mv(k);
    for (auto &x : mv) must_scan(scanf("%d", &x), 1);
    return mv;
  };
  vector<int> rick = read_moves(), morty = read_moves();

  Solver sol(n, std::move(rick), std::move(morty));

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  const vector<int> ans = sol.answer();
  string out;
  out.reserve(ans.size() * 5);
  for (int who = 0; who < 2; ++who)
    for (int i = 0; i < n - 1; ++i) {
      const int x = ans[2 * i + who];
      out += x > 0 ? "Win" : x < 0 ? "Lose" : "Loop";
      out += i + 1 < n - 1 ? ' ' : '\n';
    }
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
