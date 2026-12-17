#include "../Source/FreeCraft3D/Wildlife.h"
#include <array>
#include <cassert>
#include <iostream>
#include <set>
using namespace fc;
int main()
{
    assert(chunk(-1, 16) == -1 && chunk(-16, 16) == -1 && chunk(-17, 16) == -2);
    using Key = std::array<int, 5>;
    auto faces = [](int x, int y, int n, int seed) {
        std::set<Key> result;
        for (auto f : build(x, y, n, seed, {}))
        {
            assert(f.block > 0 && f.block < Count);
            assert(result.insert({x + f.x, y + f.y, f.z, f.side, f.block}).second);
        }
        return result;
    };
    for (int seed = 0; seed < 20; seed++)
    {
        int x = -65 + seed * 8, y = -27 - seed * 3;
        auto full = faces(x, y, 32, seed);
        for (int i : {0, 16})
            for (int j : {0, 16})
                for (auto f : faces(x + i, y + j, 16, seed))
                    assert(full.erase(f) == 1);
        assert(full.empty());
    }
    // The standalone preview must see exactly the material of every exposed Unreal face.
    std::vector<uint8_t> snapshot;
    std::vector<Edit> changes = {{4, 3, 51, Copper}, {0, 0, 30, Air}};
    build(-8, -8, 16, 9, changes, &snapshot);
    assert(snapshot.size() == 18 * 18 * Height);
    auto at = [&](int i, int j, int k) { return snapshot[((i + 1) * 18 + j + 1) * Height + k]; };
    assert(at(4, 3, 51) == Copper && at(0, 0, 30) == Air);
    for (const auto &face : build(-8, -8, 16, 9, changes))
        assert(at(face.x, face.y, face.z) == face.block);
    auto visible = [](std::vector<Edit> edits) {
        for (auto f : build(-16, 0, 16, 42, edits))
            if (f.x == 15 && f.y == 0 && f.z == 30 && f.side == 0)
                return true;
        return false;
    };
    assert(!visible({}) && visible({{16, 0, 30, Air}}) && !visible({{16, 0, 30, Rock}}));
    assert(faces(40, 40, 16, 1) != faces(40, 40, 16, 2));
    auto meadow = [](float, float) { return 31.f; };
    auto pond = [](float, float) { return -1.f; };
    Rabbit bunny;
    updateRabbit(bunny, 0, 9, .01f, 0, 0, pond);
    assert(!bunny.active);
    updateRabbit(bunny, 0, 9, 1.f, 0, 0, meadow);
    assert(bunny.active && bunny.pz() == 31);
    const float start = bunny.x, row = bunny.y;
    updateRabbit(bunny, 0, 9, .01f, start - 2, row, meadow);
    assert(bunny.x > start && bunny.px() == start);
    updateRabbit(bunny, 0, 9, .12f, start - 2, row, meadow);
    assert(bunny.pz() > 31 && bunny.px() > start && bunny.px() < bunny.x);
    updateRabbit(bunny, 0, 9, .12f, start - 2, row, meadow);
    assert(bunny.pz() == 31 && bunny.px() == bunny.x);
    const float ledge = bunny.x;
    auto cliff = [=](float x, float) { return x > ledge ? 25.f : 31.f; };
    updateRabbit(bunny, 0, 9, .1f, start - 2, row, cliff);
    assert(bunny.x == ledge);
    updateRabbit(bunny, 0, 9, 1.f, start - 2, row, pond);
    assert(!bunny.active);
    std::cout << "Passed terrain, seam, edit and rabbit checks\n";
}
