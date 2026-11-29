#pragma once
// Library Checker の提出 393933 (chaihf、C++、0.133 s、C++ の最速) の写し。
// https://judge.yosupo.jp/submission/393933
//
// 中身: オフラインの矩形加算・点取得。長方形は初期のものもクエリで足すものも 1 本の列に時間順で並べ、
// 質問には「その時点で何個目の長方形までが有効か」を時刻として持たせる。時刻 [0, t) を 2 の冪の
// 区間 [end - width, end) に分け、end を 1 から順に、区間の x の辺と y の辺を併合しながら (2 進
// カウンタの分割統治)、区間の長方形の辺を x の順に Fenwick に載せ、質問を x で走査して y の和を読む。
// x が質問点以下の辺を先に処理するので、右端の辺で長方形が外れる。
//
// 写すときに変えた所:
// - 入出力と main はハーネスに任せ、toy::OfflineRectangleAddPointGet の算法だけを写した。
//   chaihf の toy ライブラリのうち Reader/Writer (SIMD の字句解析) は写していない。
// - radix_sort_u32 (16 bit の 2 桁) は中身をそのまま写した。8192 個未満で stable_sort に落とす
//   しきい値も同じ。
// - 座標と添字は u32、重みと答えは i64。AVX-512 も AVX2 も使っていない。
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

#include "pj.hpp"

struct Solver {
  Solver(const vector<array<i64, 5>> &rect, const vector<array<i64, 6>> &query)
      : rect_(rect), query_(query) {}

  void run();
  const vector<i64> &answers() const { return ans_; }

 private:
  struct Rectangle {
    u32 left, right, down, up;
    i64 weight;
  };
  struct Point {
    u32 x, y, time;  // time: この質問の時点で有効な長方形の数
  };
  struct Key {
    u32 coordinate, id;
  };

  const vector<array<i64, 5>> &rect_;
  const vector<array<i64, 6>> &query_;
  vector<i64> ans_;

  static u32 highest_power_of_two(u32 value) {
    return u32(1) << (31 - __builtin_clz(value));
  }
  // 32 bit の鍵を 16 bit ずつ 2 桁の基数ソート。8192 個未満は stable_sort。
  template <class Iterator, class KeyOf>
  static void radix_sort_u32(Iterator first, Iterator last, KeyOf key) {
    constexpr u32 bucket_count = u32(1) << 16;
    constexpr u32 mask = bucket_count - 1;
    using Value = typename std::iterator_traits<Iterator>::value_type;
    const std::size_t count = last - first;
    if (count < bucket_count / 8) {
      std::stable_sort(first, last, [&](const Value &a, const Value &b) {
        return key(a) < key(b);
      });
      return;
    }
    std::array<u32, bucket_count> low_count{}, high_count{};
    for (Iterator it = first; it != last; ++it) {
      const u32 c = key(*it);
      ++low_count[c & mask];
      ++high_count[(c >> 16) & mask];
    }
    for (u32 i = 1; i < bucket_count; ++i) {
      low_count[i] += low_count[i - 1];
      high_count[i] += high_count[i - 1];
    }
    std::vector<Value> temporary(count);
    for (std::size_t i = count; i--;) {
      const u32 c = key(first[i]);
      temporary[--low_count[c & mask]] = std::move(first[i]);
    }
    for (std::size_t i = count; i--;) {
      const u32 c = key(temporary[i]);
      first[--high_count[(c >> 16) & mask]] = std::move(temporary[i]);
    }
  }
};

inline void Solver::run() {
  vector<Rectangle> rectangles;
  rectangles.reserve(rect_.size() + query_.size());
  vector<Point> points;
  points.reserve(query_.size());
  const auto add_rectangle = [&rectangles](u32 left, u32 down, u32 right,
                                           u32 up, i64 weight) {
    if (left == right || down == up) return;
    rectangles.push_back({left, right, down, up, weight});
  };
  for (const auto &e : rect_)
    add_rectangle((u32)e[0], (u32)e[1], (u32)e[2], (u32)e[3], e[4]);
  for (const auto &e : query_) {
    if (e[0] == 0)
      add_rectangle((u32)e[1], (u32)e[2], (u32)e[3], (u32)e[4], e[5]);
    else
      points.push_back({(u32)e[1], (u32)e[2], (u32)rectangles.size()});
  }

  const u32 rectangle_count = (u32)rectangles.size();
  ans_.assign(points.size(), 0);
  if (rectangle_count == 0) return;

  const std::size_t events = std::size_t(2) * rectangle_count;
  vector<Key> x_events(events);
  vector<Key> y_events(events);
  for (u32 i = 0; i < rectangle_count; ++i) {
    x_events[2 * i] = {rectangles[i].left, 2 * i};
    x_events[2 * i + 1] = {rectangles[i].right, 2 * i + 1};
    y_events[2 * i] = {rectangles[i].down, 2 * i};
    y_events[2 * i + 1] = {rectangles[i].up, 2 * i + 1};
  }

  vector<vector<Key>> block_x(rectangle_count), block_y(rectangle_count);
  for (u32 i = 0; i < (u32)points.size(); ++i) {
    if (points[i].time == 0) continue;
    const u32 end = highest_power_of_two(points[i].time);
    block_x[end - 1].push_back({points[i].x, i});
    block_y[end - 1].push_back({points[i].y, i});
  }

  const auto less_coordinate = [](const Key &a, const Key &b) {
    return a.coordinate < b.coordinate;
  };
  vector<u32> event_y_rank(events);
  vector<u32> point_y_end(points.size());
  vector<i64> answers(points.size(), 0);

  for (u32 end = 1; end <= rectangle_count; ++end) {
    const u32 width = end & -end;
    for (u32 half = 1; half < width; half <<= 1) {
      auto x_right = x_events.begin() + 2 * end;
      auto x_middle = x_right - 2 * half;
      auto x_left = x_middle - 2 * half;
      std::inplace_merge(x_left, x_middle, x_right, less_coordinate);
      auto y_right = y_events.begin() + 2 * end;
      auto y_middle = y_right - 2 * half;
      auto y_left = y_middle - 2 * half;
      std::inplace_merge(y_left, y_middle, y_right, less_coordinate);
    }
    vector<Key> &queries_x = block_x[end - 1];
    if (queries_x.empty()) continue;
    vector<Key> &queries_y = block_y[end - 1];
    if (end == width) {
      radix_sort_u32(queries_x.begin(), queries_x.end(),
                     [](const Key &k) { return k.coordinate; });
      radix_sort_u32(queries_y.begin(), queries_y.end(),
                     [](const Key &k) { return k.coordinate; });
    }
    const u32 event_begin = 2 * (end - width);
    const u32 event_end = 2 * end;
    u32 y_count = 0, previous_y = 0;
    for (u32 i = event_begin; i < event_end; ++i) {
      if (i == event_begin || y_events[i].coordinate != previous_y) {
        previous_y = y_events[i].coordinate;
        ++y_count;
      }
      event_y_rank[y_events[i].id] = y_count - 1;
    }

    u32 y_event = event_begin, passed = 0;
    for (const Key &query : queries_y) {
      while (y_event < event_end &&
             y_events[y_event].coordinate <= query.coordinate) {
        const u32 coordinate = y_events[y_event].coordinate;
        ++passed;
        do {
          ++y_event;
        } while (y_event < event_end &&
                 y_events[y_event].coordinate == coordinate);
      }
      point_y_end[query.id] = passed;
    }

    vector<i64> fenwick(y_count + 1, 0);
    const auto add = [&](u32 position, i64 delta) {
      for (u32 i = position + 1; i <= y_count; i += i & -i) fenwick[i] += delta;
    };
    const auto prefix_sum = [&](u32 prefix_end) {
      i64 result = 0;
      for (u32 i = prefix_end; i; i -= i & -i) result += fenwick[i];
      return result;
    };

    u32 x_event = event_begin;
    for (const Key &query : queries_x) {
      while (x_event < event_end &&
             x_events[x_event].coordinate <= query.coordinate) {
        const u32 event_id = x_events[x_event++].id;
        const u32 rectangle = event_id >> 1;
        i64 weight = rectangles[rectangle].weight;
        if (event_id & 1) weight = -weight;
        add(event_y_rank[2 * rectangle], weight);
        add(event_y_rank[2 * rectangle + 1], -weight);
      }
      answers[query.id] += prefix_sum(point_y_end[query.id]);
    }

    for (const Key &query : queries_x) {
      const u32 remaining = points[query.id].time - end;
      if (remaining != 0) {
        const u32 next = end + highest_power_of_two(remaining);
        block_x[next - 1].push_back(query);
      }
    }
    for (const Key &query : queries_y) {
      const u32 remaining = points[query.id].time - end;
      if (remaining != 0) {
        const u32 next = end + highest_power_of_two(remaining);
        block_y[next - 1].push_back(query);
      }
    }
    queries_x.clear();
    queries_y.clear();
  }
  ans_ = std::move(answers);
}
