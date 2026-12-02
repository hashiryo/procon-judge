#pragma once
// problems/_shared/srp/srp.hpp の StaticRangeProduct。M = Multiset<int> は view を返し、中で WaveletMatrix を使う。
// count(x) で [l, r) のうち x に等しい個数を引く。直に WaveletMatrix::freq を呼ぶ lib-neo.hpp と同じ束で比べる。
#include "pj.hpp"
#include "_shared/srp/srp.hpp"
struct Solver {
 srp::StaticRangeProduct<srp::Multiset<int>> wm;
 explicit Solver(const vector<int>& a): wm(a) {}
 int freq(int l, int r, int x) const { return wm.range(l, r).count(x); }
};
