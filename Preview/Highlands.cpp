#define NOMINMAX
#include <windows.h>
#include "../Source/FreeCraft3D/Wildlife.h"
#include <fstream>
#include <string>
#include <chrono>
#include <thread>
#include <algorithm>
#include <filesystem>
#include <cstdio>
using namespace fc;
constexpr int W = 480, H = 270, N = 160;
constexpr float pi = 3.14159265f;
using Color = uint32_t;
Color pixels[H][W];
std::vector<uint8_t> grid;
struct Vec
{
    float x, y, z;
    Vec operator+(Vec b) const
    {
        return {x + b.x, y + b.y, z + b.z};
    }
    Vec operator*(float k) const
    {
        return {x * k, y * k, z * k};
    }
};
struct Game
{
    Vec p = {.5f, .5f, 32.65f};
    float yaw = .73f, pitch = -.23f, hp = 100, food = 100, air = 100, stamina = 100, clock = 0;
    int stock[Count] = {}, slot = 1, pick = 0, seed = 9;
    bool creative = false;
} g;
float vz = 0;
bool grounded = false, menu = true, paused = false, bag = false, flight = false;
std::filesystem::path savePath;
std::string notice;
float noticeTime = 0;
void tell(std::string msg)
{
    notice = msg;
    noticeTime = 2;
}
bool inside(int x, int y, int z)
{
    return unsigned(x + N / 2) < N && unsigned(y + N / 2) < N && unsigned(z) < Height;
}
uint8_t &cell(int x, int y, int z)
{
    return grid[((x + N / 2 + 1) * (N + 2) + y + N / 2 + 1) * Height + z];
}
int block(int x, int y, int z)
{
    return inside(x, y, z) ? cell(x, y, z) : int(Air);
}
bool solid(int b)
{
    return b != Air && b != Water;
}
void generate()
{
    build(-N / 2, -N / 2, N, g.seed, {}, &grid);
}
bool collides(Vec p)
{
    if (std::abs(p.x) > N / 2 - .32f || std::abs(p.y) > N / 2 - .32f || p.z < 1.65f || p.z > Height - 1)
        return true;
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2)
            for (float dz : {-1.59f, -.75f, .14f})
                if (solid(block(int(floor(p.x + i * .29f)), int(floor(p.y + j * .29f)), int(floor(p.z + dz)))))
                    return true;
    return false;
}
bool save()
{
    if (menu)
        return false;
    auto tmp = savePath;
    tmp += L".tmp";
    std::ofstream s(tmp, std::ios::binary);
    s.write("FC03", 4);
    s.write((char *)&g, sizeof g);
    s.write((char *)grid.data(), grid.size());
    s.close();
    return s.good() && MoveFileExW(tmp.c_str(), savePath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
bool load()
{
    std::ifstream s(savePath, std::ios::binary);
    char tag[4];
    Game state;
    std::vector<uint8_t> data((N + 2) * (N + 2) * Height);
    if (!s.read(tag, 4) || memcmp(tag, "FC03", 4) || !s.read((char *)&state, sizeof state) ||
        !s.read((char *)data.data(), data.size()))
        return false;
    if (state.slot < 1 || state.slot > 9 ||
        !std::isfinite(state.p.x + state.p.y + state.p.z + state.yaw + state.pitch + state.clock) ||
        std::abs(state.p.x) >= N / 2 || std::abs(state.p.y) >= N / 2 || state.p.z < 0 || state.p.z > Height ||
        *std::max_element(data.begin(), data.end()) >= Count)
        return false;
    grid.swap(data);
    g = state;
    return true;
}
Color mix(Color a, Color b, float t)
{
    int k = int(std::clamp(t, 0.f, 1.f) * 256), l = 256 - k;
    return ((((a & 0xff00ff) * l + (b & 0xff00ff) * k) >> 8) & 0xff00ff) |
           ((((a & 0xff00) * l + (b & 0xff00) * k) >> 8) & 0xff00);
}
constexpr Color palette[] = {0,        0x8fac4b, 0xaf7654, 0xa4a099, 0xf0cd8b, 0xf5fbff,
                             0x93613f, 0x418753, 0xe88050, 0x43ffda, 0x339dc3, 0x343543};
struct Hit
{
    int x = 0, y = 0, z = 0, axis = 0, step = 0, id = 0;
    float dist = 0;
};
float day = 1;
Color mist = 0xffedca, sky = 0x428bc6;
Vec forward()
{
    return {cosf(g.yaw) * cosf(g.pitch), sinf(g.yaw) * cosf(g.pitch), sinf(g.pitch)};
}
Rabbit rabbits[6];
float depth[H][W];
float surface(float x, float y)
{
    int i = int(floor(x)), j = int(floor(y));
    if (!inside(i, j, 1))
        return -1;
    int top = ground(i, j, g.seed);
    for (int k = Height - 1; k >= Sea; k--)
    {
        int id = block(i, j, k);
        if (id == Air)
            continue;
        return id == Water || k > top ? -1.f : float(k + 1);
    }
    return -1;
}
void wildlife(float dt)
{
    for (int i = 0; i < 6; i++)
        updateRabbit(rabbits[i], i, g.seed, dt, g.p.x, g.p.y, surface);
}
float dot(Vec a, Vec b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
// Ray-box tests are restricted to the projected bounds of each rabbit.
int drawRabbits(Vec f, Vec r, Vec u)
{
    constexpr Color fur[] = {0xffecc5, 0xf78d86, 0x201c23};
    int count = 0;
    for (const auto &b : rabbits)
    {
        if (!b.active)
            continue;
        Vec relative = {b.px() - g.p.x, b.py() - g.p.y, b.pz() - g.p.z};
        Vec mid = relative + Vec{0, 0, .38f};
        float distance = dot(mid, f);
        if (distance < .15f)
            continue;
        float radius = 280.f / std::max(.15f, distance - .65f);
        float cx = W * .5f + 270 * dot(mid, r) / distance, cy = H * .5f - 270 * dot(mid, u) / distance;
        float cs = cosf(b.heading), sn = sinf(b.heading);
        auto local = [&](Vec v) { return Vec{cs * v.x + sn * v.y, cs * v.y - sn * v.x, v.z}; };
        Vec origin = local(relative * -1.f);
        for (int y = std::max(0, int(cy - radius)); y < std::min(H, int(cy + radius) + 1); y++)
            for (int x = std::max(0, int(cx - radius)); x < std::min(W, int(cx + radius) + 1); x++)
            {
                Vec d = local(f + r * ((x - W / 2) / 270.f) + u * ((H / 2 - y) / 270.f));
                auto inverse = [](float v) { return fabsf(v) < 1e-7f ? 1e7f : 1 / v; };
                Vec inv = {inverse(d.x), inverse(d.y), inverse(d.z)};
                for (auto part : Parts)
                {
                    float lo = 0, hi = depth[y][x], light = .7f;
                    auto slab = [&](float center, float size, float invDir, float shade) {
                        float a = (center - size * .5f) * invDir, bound = (center + size * .5f) * invDir;
                        if (a > bound)
                            std::swap(a, bound);
                        if (a > lo)
                        {
                            lo = a;
                            light = shade;
                        }
                        hi = std::min(hi, bound);
                        return lo < hi;
                    };
                    if (!slab(part.x - origin.x, part.w, inv.x, .86f) ||
                        !slab(part.y - origin.y, part.d, inv.y, .72f) || !slab(part.z - origin.z, part.h, inv.z, 1.f))
                        continue;
                    depth[y][x] = lo;
                    pixels[y][x] =
                        mix(mix(0x101622, fur[part.tint], light * (.3f + .7f * day)), mist, lo * lo * .00030f);
                    ++count;
                }
            }
    }
    return count;
}
// Grid traversal stops at the first opaque cell. Water blends over the bed below.
Color trace(Vec d, Hit *hit = nullptr, float *range = nullptr)
{
    int c[] = {int(floor(g.p.x)), int(floor(g.p.y)), int(floor(g.p.z))};
    float p[] = {g.p.x, g.p.y, g.p.z}, v[] = {d.x, d.y, d.z}, dt[3], next[3];
    int step[3];
    for (int i = 0; i < 3; i++)
    {
        step[i] = v[i] > 0 ? 1 : -1;
        dt[i] = 1 / std::max(1e-7f, fabsf(v[i]));
        next[i] = dt[i] * (step[i] > 0 ? c[i] + 1 - p[i] : p[i] - c[i]);
    }
    float water = block(c[0], c[1], c[2]) == Water ? 0.f : -1.f;
    for (int iter = 0; iter < 140; iter++)
    {
        int a = next[0] < next[1] ? 0 : 1;
        if (next[2] < next[a])
            a = 2;
        float t = next[a];
        if (t > (hit ? 6.5f : 58.f))
            break;
        c[a] += step[a];
        next[a] += dt[a];
        int x = c[0], y = c[1], z = c[2];
        if (!inside(x, y, z))
            break;
        int id = cell(x, y, z);
        if (!id)
            continue;
        if (id == Water)
        {
            if (water < 0)
                water = t;
            continue;
        }
        if (hit)
        {
            *hit = {x, y, z, a, step[a], id, t};
            return 0;
        }
        if (range)
            *range = t;
        Vec q = g.p + d * t;
        unsigned rnd = fc::hash(int(floor(q.x * 8)), int(floor(q.y * 8)), unsigned(int(floor(q.z * 8))));
        float light = (a == 2   ? (step[a] < 0 ? 1.f : .44f)
                       : a == 1 ? .8f
                                : .64f) *
                      (.86f + .005f * (rnd % 29)) * (.25f + .75f * day);
        if (id == Crystal)
            light = 1;
        Color base = mix(0x101624, palette[id], light);
        if (water >= 0)
        {
            float ripple = sinf(g.clock * 2 + water * d.x * 2 + g.p.x * 2 + 3 * sinf((g.p.y + water * d.y) * 1.3f));
            base = mix(base, mix(0x123752, 0x47c9d6, day * (.6f + .12f * ripple)), .46f + .09f * (t - water));
        }
        return mix(base, mist, t * t * .00030f);
    }
    if (water >= 0)
        return mix(0x113653, 0x409bbc, day);
    float h = d.z / sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    Color bg = mix(mist, sky, h * 1.65f);
    float sun = (d.x * .68f + d.y * .59f + d.z * .435f) / sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    return mix(bg, 0xfff0ba, day * (sun > .998f ? 1.f : std::max(0.f, (sun - .94f) * 5)));
}
void render()
{
    Game player = g;
    if (menu)
    {
        g.p = {-7, -8, 41};
        g.pitch = -.32f;
    }
    day = .5f + .5f * cosf(g.clock * .018f);
    mist = mix(0x253556, 0xffebca, day);
    sky = mix(0x080e28, 0x448fcc, day);
    Vec f = forward(), r = {-sinf(g.yaw), cosf(g.yaw), 0},
        u = {-cosf(g.yaw) * sinf(g.pitch), -sinf(g.yaw) * sinf(g.pitch), cosf(g.pitch)};
    auto stripe = [&](int start) {
        for (int y = start; y < H; y += 4)
        {
            Vec line = f + u * ((H / 2 - y) / 270.f);
            for (int x = 0; x < W; x++)
            {
                depth[y][x] = 60;
                pixels[y][x] = trace(line + r * ((x - W / 2) / 270.f), nullptr, &depth[y][x]);
            }
        }
    };
    std::thread a(stripe, 1), b(stripe, 2), c(stripe, 3);
    stripe(0);
    a.join();
    b.join();
    c.join();
    drawRabbits(f, r, u);
    g = player;
}

void interact(bool place)
{
    Hit h;
    trace(forward(), &h);
    if (!h.id)
        return;
    if (place)
    {
        if (!g.creative && !g.stock[g.slot])
            return tell("Empty slot");
        int c[] = {h.x, h.y, h.z};
        c[h.axis] -= h.step;
        if (!inside(c[0], c[1], c[2]))
            return;
        auto &b = cell(c[0], c[1], c[2]);
        auto old = b;
        b = uint8_t(g.slot);
        if (collides(g.p))
        {
            b = old;
            return;
        }
        if (!g.creative)
            --g.stock[g.slot];
    }
    else
    {
        if (h.id == Bedrock)
            return;
        if (!g.creative)
        {
            if (h.id == Copper && g.pick < 1)
                return tell("Craft a stone pick first");
            if (h.id == Crystal && g.pick < 2)
                return tell("Craft a copper pick first");
            ++g.stock[h.id];
            if (h.id == Leaves)
                g.food = std::min(100.f, g.food + 5);
        }
        cell(h.x, h.y, h.z) = Air;
    }
}
bool held(int k)
{
    return GetAsyncKeyState(k) < 0;
}
float autosave = 0;
void tick(float t)
{
    if (!menu)
        wildlife(t);
    g.clock += t;
    noticeTime -= t;
    if (menu)
    {
        g.yaw += t * .07f;
        return;
    }
    if ((autosave += t) > 45)
    {
        autosave = 0;
        if (!save())
            tell("Save failed");
    }
    bool wet = block(int(floor(g.p.x)), int(floor(g.p.y)), int(floor(g.p.z - .65f))) == Water;
    bool under = block(int(floor(g.p.x)), int(floor(g.p.y)), int(floor(g.p.z))) == Water;
    float f = float(held('W') - held('S')), s = float(held('D') - held('A'));
    bool run = held(VK_SHIFT) && g.stamina > 1 && (f || s);
    g.stamina = std::clamp(g.stamina + t * (run ? -14 : 10), 0.f, 100.f);
    float scale = (flight ? 9.f : wet ? 3.f : run ? 7.f : 4.5f) * t / std::max(1.f, sqrtf(f * f + s * s));
    Vec q = g.p;
    q.x += (f * cosf(g.yaw) - s * sinf(g.yaw)) * scale;
    if (!collides(q))
        g.p = q;
    q = g.p;
    q.y += (s * cosf(g.yaw) + f * sinf(g.yaw)) * scale;
    if (!collides(q))
        g.p = q;
    if (flight || wet)
        vz = (held(VK_SPACE) ? 5.f : held(VK_CONTROL) ? -4.f : wet ? -.6f : 0);
    else
    {
        if (grounded && held(VK_SPACE))
            vz = 8;
        vz = std::max(-32.f, vz - 23 * t);
    }
    q = g.p;
    q.z += vz * t;
    grounded = false;
    if (!collides(q))
        g.p = q;
    else
    {
        grounded = vz <= 0;
        if (!g.creative && vz < -15)
            g.hp -= (-15 - vz) * 3;
        vz = 0;
    }
    if (!g.creative)
    {
        g.food = std::max(0.f, g.food - t * (run ? .16f : .055f));
        g.air = std::clamp(g.air + t * (under ? -6 : 20), 0.f, 100.f);
        if (!g.air || !g.food)
            g.hp -= t * 8;
        else if (g.food > 75)
            g.hp = std::min(100.f, g.hp + t);
        if (g.hp <= 0)
        {
            g.hp = g.food = g.air = 100;
            g.p = {.5f, .5f, 33};
            vz = 0;
            tell("Back at camp");
        }
    }
}
HWND win;
int width = 960, height = 540;
void mouse()
{
    static bool captured = false;
    POINT pt, center = {width / 2, height / 2};
    ClientToScreen(win, &center);
    GetCursorPos(&pt);
    if (!menu && !paused && !bag && GetForegroundWindow() == win)
    {
        if (!captured)
            pt = center;
        captured = true;
        g.yaw += (pt.x - center.x) * .0025f;
        g.pitch = std::clamp(g.pitch - (pt.y - center.y) * .0025f, -1.54f, 1.54f);
        SetCursorPos(center.x, center.y);
    }
    else
        captured = false;
}
void key(int k)
{
    if (k == VK_ESCAPE)
    {
        if (bag)
            bag = false;
        else if (menu)
            DestroyWindow(win);
        else
            paused = !paused;
        return;
    }
    if (menu)
    {
        if (k == VK_LEFT || k == VK_RIGHT)
        {
            g.creative = !g.creative;
            return;
        }
        if (k == 'N')
        {
            g.seed = (g.seed * 53 + 19) % 99999;
            generate();
            return;
        }
        if (k == VK_RETURN)
        {
            savePath = g.creative ? L"creative.fc" : L"survival.fc";
            if (std::filesystem::exists(savePath) && !load())
            {
                tell("Unable to read save");
                return;
            }
            menu = false;
            g.clock = std::max(0.f, g.clock);
            return;
        }
        return;
    }
    if (paused)
    {
        if (k == 'Q')
            DestroyWindow(win);
        return;
    }
    if (k >= '1' && k <= '9')
        g.slot = k - '0';
    if (k == 'R' && g.creative)
        flight = !flight;
    if (k == 'E')
        bag = !bag;
    if (k == VK_F6)
        tell(save() ? "World saved" : "Save failed");
    if (k == 'C' && bag && !g.creative)
    {
        int ore = g.stock[Copper] >= 3 ? Copper : Rock;
        if (g.stock[Timber] < 2 || g.stock[ore] < 3)
            return tell("Missing materials");
        g.stock[Timber] -= 2;
        g.stock[ore] -= 3;
        g.pick = ore == Rock ? 1 : 2;
        tell(g.pick == 1 ? "Stone pick" : "Copper pick");
    }
}
LRESULT CALLBACK events(HWND w, UINT m, WPARAM a, LPARAM b)
{
    switch (m)
    {
    case WM_SIZE:
        width = LOWORD(b);
        height = HIWORD(b);
        return 0;
    case WM_KILLFOCUS:
        if (!menu)
            paused = true;
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(b) == HTCLIENT)
        {
            SetCursor(nullptr);
            return TRUE;
        }
        break;
    case WM_KEYDOWN:
        if (!(b & (1 << 30)))
            key(int(a));
        return 0;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        if (!menu && !paused && !bag)
            interact(m == WM_RBUTTONDOWN);
        return 0;
    case WM_DESTROY:
        if (!menu)
            save();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, m, a, b);
}
BITMAPINFO info()
{
    BITMAPINFO bi = {};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB};
    return bi;
}
void paint()
{
    HDC screen = GetDC(win), dc = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateCompatibleBitmap(screen, width, height);
    auto original = SelectObject(dc, bmp);
    auto bi = info();
    StretchDIBits(dc, 0, 0, width, height, 0, 0, W, H, pixels, &bi, DIB_RGB_COLORS, SRCCOPY);
    SetBkMode(dc, TRANSPARENT);
    auto rect = [&](int x, int y, int w, int h, Color c = 0x102126) {
        RECT r = {x, y, x + w, y + h};
        auto br = CreateSolidBrush(RGB(c >> 16, c >> 8, c));
        FillRect(dc, &r, br);
        DeleteObject(br);
    };
    auto label = [&](int x, int y, std::string str, int size = 18, Color c = 0xfff4dd) {
        HFONT font =
            CreateFontA(-size, 0, 0, 0, 600, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, "Segoe UI");
        auto old = SelectObject(dc, font);
        SetTextColor(dc, RGB(c >> 16, c >> 8, c));
        TextOutA(dc, x, y, str.c_str(), int(str.size()));
        SelectObject(dc, old);
        DeleteObject(font);
    };
    int x = width / 2, y = height / 2;
    constexpr Color gold = 0xffc675;
    if (menu)
    {
        int a = std::max(16, width / 12);
        rect(a, y - 152, 410, 304);
        rect(a, y - 152, 5, 304, gold);
        label(a + 28, y - 129, "H I G H L A N D S     /     WINDOWS PREVIEW", 15, gold);
        label(a + 26, y - 100, "FREECRAFT 3D", 46);
        label(a + 28, y - 27, g.creative ? "<   Creative   >" : "<   Survival   >", 23, gold);
        label(a + 28, y + 14, "N   New seed   /   " + std::to_string(g.seed) + "   (new worlds only)", 16);
        label(a + 28, y + 52, "One save per mode   /   Esc to exit", 16);
        label(a + 28, y + 94, "ENTER    Play or resume", 21, gold);
    }
    else
    {
        char stats[128];
        sprintf_s(stats, "HP %d    Food %d    Air %d    Run %d", int(g.hp), int(g.food), int(g.air), int(g.stamina));
        rect(16, 16, 333, 38);
        label(28, 24, g.creative ? "Creative    /    R toggles flight" : stats);
        rect(x - 7, y, 15, 2, 0xffffff);
        rect(x, y - 7, 2, 15, 0xffffff);
        const char *names[] = {"", "Grass", "Soil", "Stone", "Sand", "Snow", "Wood", "Leaf", "Copper", "Crystal"};
        int w = std::min(73, width / 10);
        for (int i = 1; i <= 9; i++)
        {
            int l = x + (i - 5) * w - w / 2;
            rect(l, height - 72, w - 2, 58);
            rect(l, height - 72, w - 2, i == g.slot ? 7 : 3, i == g.slot ? gold : palette[i]);
            label(l + 6, height - 62, names[i], 14);
            label(l + 6, height - 40, g.creative ? "--" : std::to_string(g.stock[i]), 15, gold);
        }
        if (bag || paused)
        {
            rect(x - 220, y - 90, 440, 180);
            label(x - 198, y - 70, paused ? "PAUSED" : "FIELD KIT", 27, gold);
            label(x - 198, y - 23,
                  paused ? "WASD move   /   Space jump   /   Shift sprint"
                         : "C   Craft pick with 2 wood and 3 stone or copper",
                  16);
            label(x - 198, y + 4,
                  paused ? "LMB mine   /   RMB build   /   E kit   /   F6 save"
                         : "Collect leaves to restore food. Pick tier " + std::to_string(g.pick),
                  16);
            label(x - 198, y + 43, paused ? "Esc   Resume          Q   Save and exit" : "E   Close", 18, gold);
        }
    }
    if (noticeTime > 0)
    {
        rect(x - 130, 12, 260, 32);
        label(x - 120, 17, notice, 16, gold);
    }
    BitBlt(screen, 0, 0, width, height, dc, 0, 0, SRCCOPY);
    SelectObject(dc, original);
    DeleteObject(bmp);
    DeleteDC(dc);
    ReleaseDC(win, screen);
}
int check()
{
    menu = false;
    g.pitch = -1.45f;
    interact(false);
    if (g.stock[Turf] != 1 || cell(0, 0, 30) != Air)
        return 1;
    interact(true);
    if (g.stock[Turf] || cell(0, 0, 30) != Turf)
        return 2;
    g.pitch = -.23f;
    g.stock[Timber] = 2;
    g.stock[Rock] = 3;
    bag = true;
    key('C');
    if (g.pick != 1)
        return 3;
    savePath = L"preview-test.fc";
    if (!save())
        return 4;
    g.pick = 0;
    cell(0, 0, 30) = Air;
    if (!load() || g.pick != 1 || cell(0, 0, 30) != Turf)
        return 5;
    std::filesystem::remove(savePath);
    wildlife(.01f);
    if (!rabbits[0].active)
        return 7;
    g.yaw = .7854f;
    g.pitch = -.34f;
    render();
    auto bi2 = info();
    BITMAPFILEHEADER hdr = {0x4d42, DWORD(54 + sizeof pixels), 0, 0, 54};
    std::ofstream view("wildlife.bmp", std::ios::binary);
    view.write((char *)&hdr, 14);
    view.write((char *)&bi2, 40);
    view.write((char *)pixels, sizeof pixels);
    menu = true;
    render();
    auto bi = info();
    BITMAPFILEHEADER h = {0x4d42, DWORD(54 + sizeof pixels), 0, 0, 54};
    std::ofstream image("frame.bmp", std::ios::binary);
    image.write((char *)&h, 14);
    image.write((char *)&bi, 40);
    image.write((char *)pixels, sizeof pixels);
    return image.good() ? 0 : 6;
}
int WINAPI WinMain(HINSTANCE app, HINSTANCE, LPSTR args, int)
{
    generate();
    if (strstr(args, "--check"))
        return check();
    bool smoke = strstr(args, "--smoke") != nullptr;
    if (!smoke)
    {
        wchar_t folder[MAX_PATH];
        if (auto length = GetEnvironmentVariableW(L"LOCALAPPDATA", folder, MAX_PATH); !length || length >= MAX_PATH)
            return 10;
        auto dir = std::filesystem::path(folder) / L"FreeCraft3DPreview";
        std::filesystem::create_directories(dir);
        std::filesystem::current_path(dir);
    }
    WNDCLASSW wc = {};
    wc.hInstance = app;
    wc.lpfnWndProc = events;
    wc.lpszClassName = L"HighlandsPreview";
    if (!RegisterClassW(&wc))
        return 11;
    win = CreateWindowW(wc.lpszClassName, L"FreeCraft 3D | Highlands Preview",
                        WS_OVERLAPPEDWINDOW | (smoke ? 0 : WS_VISIBLE), CW_USEDEFAULT, CW_USEDEFAULT, 1152, 700,
                        nullptr, nullptr, app, nullptr);
    if (!win)
        return 12;
    using Clock = std::chrono::steady_clock;
    auto last = Clock::now();
    for (;;)
    {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE))
        {
            if (m.message == WM_QUIT)
                return 0;
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        auto now = Clock::now();
        float dt = std::chrono::duration<float>(now - last).count();
        if (IsIconic(win) || !width || !height)
        {
            last = now;
            Sleep(60);
            continue;
        }
        if (dt < .016f)
        {
            Sleep(1);
            continue;
        }
        last = now;
        mouse();
        if (!paused)
        {
            dt = std::min(.1f, dt);
            while (dt > 0)
            {
                tick(std::min(.01f, dt));
                dt -= .01f;
            }
            render();
        }
        paint();
        if (smoke)
        {
            DestroyWindow(win);
            return 0;
        }
        if (paused)
            Sleep(40);
    }
}
