#pragma once
// 初回の費用の切り分け: 写しなしで、128 KB 以上の作業の配列を MADV_POPULATE_WRITE で先に用意させる。
#include "../common.hpp"
#include "_shared/ntt/cold_probe.hpp"
inline std::vector<u32> run(const std::vector<u32>& a, const std::vector<u32>& b) {
 const int n= (int)a.size(), m= (int)b.size();
 if (!n || !m) return {};
 cold_probe::place(cold_probe::cyclic_len(n, m), 4096, 1 << 17, 23);
 std::vector<u32> c(n + m - 1);
 cold_probe::conv(a.data(), n, b.data(), m, 0, n + m - 1, c.data());
 return c;
}
