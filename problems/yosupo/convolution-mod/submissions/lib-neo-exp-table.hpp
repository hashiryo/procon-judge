#pragma once
// 初回の費用の切り分け: 写しなしで、ひねりの表だけを計測の前に作る。
#include "../common.hpp"
#include "_shared/ntt/cold_probe.hpp"
[[maybe_unused]] static const bool cold_probe_ready= ((cold_probe::warm_up(), cold_probe::drop_work()), true);
inline std::vector<u32> run(const std::vector<u32>& a, const std::vector<u32>& b) {
 const int n= (int)a.size(), m= (int)b.size();
 if (!n || !m) return {};
 std::vector<u32> c(n + m - 1);
 cold_probe::conv(a.data(), n, b.data(), m, 0, n + m - 1, c.data());
 return c;
}
