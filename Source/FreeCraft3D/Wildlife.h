#pragma once
#include "Terrain.h"

namespace fc
{
struct Rabbit
{
    float x = 0, y = 0, z = 0, heading = 0, rest = 0, progress = 1, fromX = 0, fromY = 0, fromZ = 0, duration = .4f;
    uint32_t turn = 0;
    bool active = false;
    float lift() const
    {
        return .8f * progress * (1 - progress);
    }
    float px() const
    {
        return fromX + (x - fromX) * progress;
    }
    float py() const
    {
        return fromY + (y - fromY) * progress;
    }
    float pz() const
    {
        return fromZ + (z - fromZ) * progress + lift();
    }
};
struct Part
{
    float x, y, z, w, d, h;
    int tint;
};
constexpr Part Parts[] = {{0, 0, .225f, .48f, .33f, .32f, 0},
                          {.24f, 0, .365f, .28f, .29f, .27f, 0},
                          {.19f, -.079f, .61f, .083f, .075f, .28f, 0},
                          {.19f, .079f, .61f, .083f, .075f, .28f, 0},
                          {.247f, -.08f, .621f, .016f, .042f, .19f, 1},
                          {.247f, .08f, .621f, .016f, .042f, .19f, 1},
                          {.318f, -.146f, .403f, .05f, .025f, .055f, 2},
                          {.318f, .146f, .403f, .05f, .025f, .055f, 2},
                          {.39f, 0, .33f, .048f, .07f, .046f, 1},
                          {-.26f, 0, .28f, .15f, .15f, .15f, 0},
                          {-.11f, -.12f, .067f, .25f, .116f, .13f, 0},
                          {-.11f, .12f, .067f, .25f, .116f, .13f, 0},
                          {.18f, -.09f, .07f, .11f, .09f, .14f, 0},
                          {.18f, .09f, .07f, .11f, .09f, .14f, 0}};
// Ground returns the dry surface height, or a negative value for unsuitable terrain.
template <class Ground>
void updateRabbit(Rabbit &b, int index, uint32_t seed, float dt, float x, float y, Ground groundAt)
{
    const float dx = b.x - x, dy = b.y - y, dist = dx * dx + dy * dy;
    if (dist > 32 * 32)
        b.active = false;
    if (b.active && b.progress < 1)
    {
        b.progress = std::min(1.f, b.progress + dt / b.duration);
        return;
    }
    const bool flee = b.active && dist < 16;
    if ((b.rest -= dt) > 0 && !flee)
        return;
    const auto roll = fc::hash(index, int(++b.turn), seed);
    if (!b.active)
    {
        const float angle = index * 2.4f + .75f + (b.turn - 1) * .81f;
        const float radius = 5.f + index * 1.7f;
        const float tx = std::floor(x + radius * std::cos(angle)) + .5f,
                    ty = std::floor(y + radius * std::sin(angle)) + .5f;
        const float tz = groundAt(tx, ty);
        b.rest = .35f + .1f * index;
        if (tz < 0)
            return;
        b.active = true;
        b.x = b.fromX = tx;
        b.y = b.fromY = ty;
        b.z = b.fromZ = tz;
        b.heading = angle + 3.14f;
        b.progress = 1;
        return;
    }
    float floorZ = groundAt(b.x, b.y);
    if (floorZ < 0 || std::abs(floorZ - b.z) > 1.01f)
    {
        b.active = false;
        b.rest = .5f;
        return;
    }
    b.z = floorZ;
    float angle = flee ? std::atan2(dy, dx) : b.heading + (int(roll % 201) - 100) * .019f;
    for (float offset : {0.f, .87f, -.87f, 1.5f, -1.5f})
    {
        const float dir = angle + offset;
        const float tx = b.x + std::cos(dir), ty = b.y + std::sin(dir), tz = groundAt(tx, ty);
        if (tz < 0 || std::abs(tz - b.z) > .01f)
            continue;
        b.fromX = b.x;
        b.fromY = b.y;
        b.fromZ = b.z;
        b.x = tx;
        b.y = ty;
        b.z = tz;
        b.heading = dir;
        b.progress = 0;
        b.duration = flee ? .24f : .42f;
        b.rest = flee ? .08f : .45f + (roll % 160) * .01f;
        return;
    }
    b.rest = .5f;
    b.heading += 2.4f;
}
} // namespace fc
