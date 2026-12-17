#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace fc
{
enum Block : uint8_t
{
    Air,
    Turf,
    Soil,
    Rock,
    Sand,
    Snow,
    Timber,
    Leaves,
    Copper,
    Crystal,
    Water,
    Bedrock,
    Count
};
constexpr int Height = 80, Sea = 24;
inline int chunk(int x, int width)
{
    return x / width - (x % width < 0);
}
inline uint32_t hash(int x, int y, uint32_t seed)
{
    uint32_t v = uint32_t(x) * 0x9e3779b1u ^ uint32_t(y) * 0x85ebca77u ^ seed;
    v ^= v >> 16;
    v *= 0x7feb352du;
    v ^= v >> 15;
    v *= 0x846ca68bu;
    return v ^ (v >> 16);
}
inline double smooth(double t)
{
    return t * t * (3 - 2 * t);
}
inline double noise(int x, int y, int scale, uint32_t seed)
{
    int i = chunk(x, scale), j = chunk(y, scale);
    double u = smooth(double(x - i * scale) / scale), v = smooth(double(y - j * scale) / scale);
    auto row = [&](int k) { return ((1 - u) * hash(i, k, seed) + u * hash(i + 1, k, seed)) / 4294967296.; };
    return row(j) * (1 - v) + row(j + 1) * v;
}
inline int ground(int x, int y, uint32_t seed)
{
    double ridge = noise(x, y, 85, seed);
    double h = 14 + 35 * ridge * ridge + 10 * noise(x, y, 21, seed + 1) + 4 * noise(x, y, 7, seed + 2);
    double t = smooth(std::clamp((std::hypot(x, y) - 5) / 18., 0., 1.));
    return int(30 + (h - 30) * t);
}
struct Face
{
    int x, y, z, side;
    uint8_t block;
};
struct Edit
{
    int x, y, z;
    uint8_t block;
};
constexpr int Dir[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
inline std::vector<Face> build(int ox, int oy, int n, uint32_t seed, const std::vector<Edit> &edits,
                               std::vector<uint8_t> *snapshot = nullptr)
{
    // One-cell halo for visibility, two extra cells for crowns across borders.
    std::vector<uint8_t> grid((n + 2) * (n + 2) * Height);
    auto cell = [&](int x, int y, int z) -> uint8_t & { return grid[((x + 1) * (n + 2) + y + 1) * Height + z]; };
    for (int i = -1; i <= n; i++)
        for (int j = -1; j <= n; j++)
        {
            int x = ox + i, y = oy + j, h = ground(x, y, seed);
            bool dry = noise(x, y, 60, seed + 3) > .72;
            cell(i, j, 0) = Bedrock;
            for (int z = 1; z <= std::max(h, Sea); z++)
            {
                auto &b = cell(i, j, z);
                if (z > h)
                    b = Water;
                else if (z >= h - 2)
                    b = h <= Sea + 1 || dry ? Sand : z < h ? Soil : h > 42 ? Snow : Turf;
                else
                {
                    double tube =
                        std::sin(x * .18 + z * .21) + std::cos(y * .23 - z * .14) + std::sin(z * .43 + seed % 127);
                    if (z > 3 && tube > 2.22)
                        continue;
                    uint32_t roll = hash(x, y, seed + z * 733u) % 500;
                    b = z < 14 && roll < 4 ? Crystal : roll < 19 ? Copper : Rock;
                }
            }
        }
    for (int i = -3; i <= n + 2; i++)
        for (int j = -3; j <= n + 2; j++)
        {
            int x = ox + i, y = oy + j;
            if (std::hypot(x, y) < 5 || hash(x, y, seed + 5) % 47 || noise(x, y, 60, seed + 3) > .72)
                continue;
            int h = ground(x, y, seed);
            if (h <= Sea + 1 || h > 42)
                continue;
            for (int a = std::max(-1, i - 2); a <= std::min(n, i + 2); a++)
                for (int b = std::max(-1, j - 2); b <= std::min(n, j + 2); b++)
                    for (int z = 1; z <= 7; z++)
                    {
                        auto &c = cell(a, b, h + z);
                        if (a == i && b == j && z <= 5 && (c == Air || c == Leaves))
                            c = Timber;
                        else if (!c && z >= 4 && std::abs(a - i) + std::abs(b - j) <= 7 - z)
                            c = Leaves;
                    }
        }
    for (auto e : edits)
        if (e.x >= -1 && e.x <= n && e.y >= -1 && e.y <= n && e.z > 0 && e.z < Height)
            cell(e.x, e.y, e.z) = e.block;
    if (snapshot)
    {
        snapshot->swap(grid);
        return {};
    }
    std::vector<Face> out;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            for (int z = 0; z < Height; z++)
            {
                auto b = cell(i, j, z);
                if (!b)
                    continue;
                for (int s = 0; s < 6; s++)
                {
                    auto &d = Dir[s];
                    int k = z + d[2];
                    if (k < 0)
                        continue;
                    int other = k == Height ? int(Air) : int(cell(i + d[0], j + d[1], k));
                    if (!other || (other == Water && b != Water))
                        out.push_back({i, j, z, s, b});
                }
            }
    return out;
}
} // namespace fc
