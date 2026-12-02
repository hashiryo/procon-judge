#pragma once
// problems/_shared/srp/srp.hpp の StaticRangeProduct。M = Multiset<int> は view を返し、中で WaveletMatrix を使う。
// kth(k) は [l, r) の小さい方から k 番目。直に WaveletMatrix を呼ぶ lib-neo.hpp と同じ束で比べる。
#include "pj.hpp"
#include "_shared/srp/srp.hpp"
struct Solver {
 srp::StaticRangeProduct<srp::Multiset<int>> wm;
 explicit Solver(const vector<int>& a): wm(a) {}
 int kth_smallest(int l, int r, int k) const { return wm.range(l, r).kth(k); }
};
