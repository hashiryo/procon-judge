#pragma once
// _shared/dynstr/SignatureString.hpp (署名の DAG の静的な文字列) だけを使い、接頭辞関数を素直に求める提出。
// 先に z[i] = lcp(0, i) を求め、接頭辞の長さ L ごとに j + z[j] >= L となる最小の j をヒープで探して pi[L - 1] = L - j とする。
// 特化したアルゴリズム (KMP) を使わない書き比べになる。lib-neo-pstr.hpp と同じ書き方で、型だけを SignatureString に替えてある。
#include <functional>
#include <queue>
#include <string>
#include <utility>
#include <vector>
#include "pj.hpp"
#define DYNASTR_PRIORITY_SALT 2
#include "_shared/dynstr/SignatureString.hpp"

struct Solver {
  SignatureString s;
  vector<int> pi;
  explicit Solver(const string &str): s(str) {}
  void run() {
    const int n= s.size();
    pi.assign(n, 0);
    vector<int> z(n);
    for(int i= 0; i < n; ++i) z[i]= s.lcp(0, i);
    // j は「接尾辞 s[j..) が接頭辞と L - j 文字一致する」位置。期限 j + z[j] の付いた j の最小を保つ。
    std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int>>, std::greater<std::pair<int, int>>> pq;
    for(int len= 1; len <= n; ++len) {
      const int j= len - 1;
      if(j >= 1 && z[j] > 0) pq.push({j, j + z[j]});
      while(!pq.empty() && pq.top().second < len) pq.pop();
      pi[len - 1]= pq.empty() ? 0 : len - pq.top().first;
    }
  }
  const vector<int> &answer() const { return pi; }
};
