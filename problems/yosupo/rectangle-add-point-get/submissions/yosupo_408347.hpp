#pragma once
// Library Checker の提出 408347 (ArcAki、Rust、0.126 s、この問題の最速) の写し。
// https://judge.yosupo.jp/submission/408347
//
// 中身: オフラインの半開矩形加算・点取得。質問点の y だけを座標圧縮し、初期の N 個の長方形の
// 寄与は x の走査でまとめて足す (x が質問点以下の辺をすべて BIT に載せてから BIT を読む)。
// クエリで足される長方形と質問は、時間で 2 分する分割統治 (CDQ)。左半分の長方形の辺と右半分の
// 質問を x で走査して BIT に載り、走査の終わりに BIT が 0 に戻ることを使って次の再帰へ渡す。
// BIT は質問点の y の順位の上に置く。全体で O((N + Q) log(N + Q) + Q log^2 Q)。
//
// 写すときに変えた所:
// - 入出力と main はハーネスに任せ、ソルバ (RectangleAddPointGet) の算法だけを写した。
//   Rust の proconio と Input/Output のコードは写していない。
// - 座標と順位は int、重みと BIT と答えは i64 (Rust 版の X = i32、Y = i32、w = i64 と同じ)。
// - Rust の Vec は vector、sort_unstable は std::sort にした。比較の意味は変えていない。
// - 幅か高さが 0 の長方形は初期のものも途中のものも寄与しないので、初期は作るときに落とし、
//   途中のものは辺を作らない (Rust 版の build の filter と push_add の early return と同じ)。
// - AVX-512 は使っていない。AVX2 もこの算法では使っていない。
#include <algorithm>
#include <climits>
#include <cstddef>
#include <vector>

#include "pj.hpp"

struct Solver {
  Solver(const vector<array<i64, 5>> &rect, const vector<array<i64, 6>> &query)
      : rect_(rect), query_(query) {}

  void run();
  const vector<i64> &answers() const { return ans_; }

 private:
  struct Op {
    bool query;          // false: 長方形の追加、true: 点の取得
    int lx, ly, rx, ry;  // 追加 (ly, ry は y の順位)
    i64 w;               // 追加の重み
    int x, y;            // 取得の x と、y の順位 + 1
    int answer;          // 取得の答えの番号
  };
  // hi == INT_MAX なら点の取得。そうでなければ [lo, hi) の両端に payload を足す辺。
  struct Event {
    int x, lo, hi;
    i64 payload;
  };

  const vector<array<i64, 5>> &rect_;
  const vector<array<i64, 6>> &query_;
  vector<i64> ans_;
  vector<i64> bit_;  // 質問点の y の順位の上の BIT

  void bit_add(int p, i64 w) {
    for (++p; p < (int)bit_.size(); p += p & -p) bit_[p] += w;
  }
  i64 bit_prefix(int r) const {
    i64 s = 0;
    for (; r; r &= r - 1) s += bit_[r];
    return s;
  }
  // 辺と質問を x の順に処理する。x が同じなら辺を先に処理する (x == 右端の辺で長方形を外し、
  // x == 左端の辺で入れる)。走査の終わりには差分配列が打ち消し合って BIT は 0 に戻る。
  void sweep(vector<Event> &seq) {
    sort(seq.begin(), seq.end(), [](const Event &a, const Event &b) {
      if (a.x != b.x) return a.x < b.x;
      return (a.hi == INT_MAX) < (b.hi == INT_MAX);
    });
    for (const Event &e : seq) {
      if (e.hi == INT_MAX) {
        ans_[e.payload] += bit_prefix(e.lo);
      } else {
        bit_add(e.lo, e.payload);
        bit_add(e.hi, -e.payload);
      }
    }
    seq.clear();
  }
  // 時間の区間 [l, r) を 2 分し、左半分の追加と右半分の取得の組だけを x で走査する。
  // 左半分に追加が無い、右半分に取得が無い側は、その先にも寄与が無いので降りない。
  void dfs(const vector<Op> &data, int l, int r, vector<Event> &seq) {
    if (r - l <= 1) return;
    const int m = (l + r) / 2;
    bool left_add = false;
    for (int i = l; i < m; ++i) {
      const Op &op = data[i];
      if (!op.query && op.ly < op.ry) {
        left_add = true;
        seq.push_back({op.lx, op.ly, op.ry, op.w});
        seq.push_back({op.rx, op.ly, op.ry, -op.w});
      }
    }
    bool right_query = false;
    for (int i = m; i < r; ++i) {
      const Op &op = data[i];
      if (op.query) {
        right_query = true;
        if (left_add) seq.push_back({op.x, op.y, INT_MAX, (i64)op.answer});
      }
    }
    if (left_add && right_query) {
      sweep(seq);
    } else {
      seq.clear();
    }
    if (left_add) dfs(data, l, m, seq);
    if (right_query) dfs(data, m, r, seq);
  }
};

inline void Solver::run() {
  int queries = 0;
  for (const auto &e : query_) queries += e[0] == 1;
  ans_.assign(queries, 0);
  // 高さが 0 の長方形はどの点にも入らない。
  bool any_initial = false;
  for (const auto &e : rect_) any_initial |= e[0] < e[2] && e[1] < e[3];
  const int adds = (int)query_.size() - queries;
  if (queries == 0 || (!any_initial && adds == 0)) return;

  // 質問点の y だけを圧縮する。長方形の境界は登録しなくてよい。
  vector<int> ys;
  ys.reserve(queries);
  for (const auto &e : query_)
    if (e[0] == 1) ys.push_back((int)e[2]);
  sort(ys.begin(), ys.end());
  ys.erase(unique(ys.begin(), ys.end()), ys.end());
  const auto rank = [&ys](int y) {
    return (int)(lower_bound(ys.begin(), ys.end(), y) - ys.begin());
  };

  // 初期の長方形 (順位に直したもの)。
  vector<array<i64, 5>> ini;
  ini.reserve(rect_.size());
  for (const auto &e : rect_) {
    const int lx = (int)e[0], ly = (int)e[1], rx = (int)e[2], ry = (int)e[3];
    if (lx < rx && ly < ry) ini.push_back({lx, rank(ly), rx, rank(ry), e[4]});
  }

  // クエリを時間順のまま、順位に直して持つ。
  vector<Op> data(query_.size());
  int answer_index = 0;
  for (std::size_t i = 0; i < query_.size(); ++i) {
    const auto &e = query_[i];
    Op &op = data[i];
    if (e[0] == 0) {
      op.query = false;
      op.lx = (int)e[1];
      op.ly = rank((int)e[2]);
      op.rx = (int)e[3];
      op.ry = rank((int)e[4]);
      op.w = e[5];
    } else {
      op.query = true;
      op.x = (int)e[1];
      op.y = rank((int)e[2]) + 1;  // 順位以下の差分を読む
      op.answer = answer_index++;
    }
  }

  bit_.assign(ys.size() + 1, 0);

  // 初期の長方形: 左端と右端の辺を x で並べ、質問を x で並べて 1 回走査する。
  if (!ini.empty()) {
    vector<pair<int, int>> edges;
    vector<Event> seq;
    edges.reserve(2 * ini.size());
    for (int i = 0; i < (int)ini.size(); ++i) {
      if (ini[i][1] < ini[i][3]) {
        edges.push_back({(int)ini[i][0], i << 1});
        edges.push_back({(int)ini[i][2], (i << 1) | 1});
      }
    }
    seq.reserve(queries);
    for (const Op &op : data)
      if (op.query) seq.push_back({op.x, op.y, INT_MAX, (i64)op.answer});
    sort(edges.begin(), edges.end());
    sort(seq.begin(), seq.end(),
         [](const Event &a, const Event &b) { return a.x < b.x; });
    std::size_t p = 0;
    for (const Event &e : seq) {
      while (p < edges.size() && edges[p].first <= e.x) {
        const auto &c = ini[edges[p].second >> 1];
        const i64 w = (edges[p].second & 1) ? -c[4] : c[4];
        bit_add((int)c[1], w);
        bit_add((int)c[3], -w);
        ++p;
      }
      ans_[e.payload] += bit_prefix(e.lo);
    }
    fill(bit_.begin(), bit_.end(), 0);
  }

  // クエリで足される長方形と質問: 時間で 2 分する分割統治。
  if (adds != 0) {
    vector<Event> seq;
    dfs(data, 0, (int)data.size(), seq);
  }
}
