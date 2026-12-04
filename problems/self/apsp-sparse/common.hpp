#pragma once
// この問題のハーネス・提出・愚直解が共有する口。
//
// 問題: n 頂点 m 辺の有向グラフ (重みは 0 以上 10^9 以下の整数。多重辺と自己ループを許す) の
// 全点対最短路を求める。n は 4096 まで、m は平均の出次数で 8 倍まで。
//
// 提出は次を実装する。
//   vector<i64> run(int n, const vector<array<i64, 3>>& edges);
// edges[i] は {u, v, w} で、u から v への重み w の辺。返すのは n * n 個の距離を行優先
// (s * n + v) で並べたもので、s から v へ届かない組は -1 (APSP_UNREACHABLE)。
//
// 計測区間は run の中だけ。edges は計測区間のあとまで生きているので、提出は参照を持ってよい。
constexpr i64 APSP_UNREACHABLE = -1;
