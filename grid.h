#pragma once

// Single definition of the grid dimensions shared by every translation unit.
// `inline` gives these constants external linkage so they are not duplicated.
inline constexpr int grid_pow = 8;
inline constexpr int grid_sz = 1 << grid_pow;
