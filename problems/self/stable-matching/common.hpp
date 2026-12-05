#pragma once
// この問題のハーネス・提出・愚直解が共有する口。
//
// 問題: 両側 n 人 (提案する側 A、受ける側 B) の希望の順位が与えられる。A の全員が、安定なマッチングのうち
// 自分が取れる中で最も好む相手を取るマッチング (A に最適な安定マッチング) を求めよ。n <= 1000。
// 入力の pref_a[i][k] は A の i が k 番目に好む B の人、pref_b[j][k] は B の j が k 番目に好む A の人。
// どちらも 0 から n - 1 の番号で、各行は 1 から n までの並べ替え。
//
// 提出は次を実装する。
//   std::vector<int> run(int n, const std::vector<std::vector<int>>& pref_a, const std::vector<std::vector<int>>& pref_b);
// 返すのは長さ n の列で、i 番目が A の i の相手 (B の番号)。
//
// 計測区間は run の中だけ。pref_a と pref_b は計測区間のあとまで生きているので、提出は参照を持ってよい。
