#pragma once
#include <array>
#include <vector>
#include "neo/algo/compute/geo/convex_hull_3d.hpp"
#include "neo/base/core/geo/Point3D.hpp"
// NeoLibrary の convex_hull_3d を使う提出。
inline std::vector<std::array<int, 3>> run(const std::vector<std::array<long long, 3>>& ps) {
 std::vector<Point3D<long long>> qs(ps.size());
 for(size_t i= 0; i < ps.size(); ++i) qs[i]= Point3D<long long>{ps[i][0], ps[i][1], ps[i][2]};
 return convex_hull_3d(qs);
}
