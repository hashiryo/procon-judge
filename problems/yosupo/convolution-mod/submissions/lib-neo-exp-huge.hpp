#pragma once
// 初回の費用の切り分け: 写しなしで、2 MB 以上の作業の配列を 2 MB 境界に置いて MADV_HUGEPAGE を頼む。
#include "../common.hpp"
#include "_shared/ntt/cold_probe.hpp"
inline std::vector<u32> run(const std::vector<u32>& a, const std::vector<u32>& b) {
 const int n= (int)a.size(), m= (int)b.size();
 if (!n || !m) return {};
 cold_probe::place(cold_probe::cyclic_len(n, m), 1 << 21, 1 << 21, 14);
 std::vector<u32> c(n + m - 1);
 cold_probe::conv(a.data(), n, b.data(), m, 0, n + m - 1, c.data());
 return c;
}
