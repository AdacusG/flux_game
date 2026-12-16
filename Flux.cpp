#define NOMINMAX
#include <GL/gl.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <queue>
#include <random>
#include <string>
#include <vector>
#include <windows.h>
using namespace std;
using Color = unsigned;
constexpr Color ice = 0x44eaff, fire = 0xff5166, gold = 0xffd36a, white = 0xf4faff, ink = 0x091323;
constexpr int N = 17, limit = 45;
constexpr float pi = 3.14159265f;
struct V
{
    float x = 0, y = 0, z = 0;
    V operator+(V b) const
    {
        return {x + b.x, y + b.y, z + b.z};
    }
    V operator-(V b) const
    {
        return {x - b.x, y - b.y, z - b.z};
    }
    V operator*(float f) const
    {
        return {x * f, y * f, z * f};
    }
    float len() const
    {
        return sqrt(x * x + y * y + z * z);
    }
    V unit() const
    {
        return *this * (1 / max(.001f, len()));
    }
};
V forward(float a)
{
    return {sin(a), 0, -cos(a)};
}
mt19937 rng(145);
float rnd()
{
    return generate_canonical<float, 24>(rng);
}
struct Arena
{
    string name, theme;
    Color sky, floor, wall, trim;
    array<string, N> rows;
};
Arena maps[] = {
    {"SOLAR YARD",
     "ORBITAL FOUNDRY",
     0xffbb88,
     0x775459,
     0xc0694d,
     0xffe169,
     {"#################", "#...............#", "#..###..#..###..#", "#.......#.......#", "#.#..#.....#..#.#",
      "#.#..#######..#.#", "#...............#", "###.##..#..##.###", "#......###......#", "###.##..#..##.###",
      "#...............#", "#.#..#######..#.#", "#.#..#.....#..#.#", "#.......#.......#", "#..###..#..###..#",
      "#...............#", "#################"}},
    {"RIFT PORT",
     "GLACIAL TRANSIT",
     0x94dcff,
     0x466282,
     0x689ac4,
     0x85ffdf,
     {"#################", "#...............#", "#.##..##.##..##.#", "#..#.........#..#", "#.....#...#.....#",
      "####..#.#.#..####", "#.......#.......#", "#..##..###..##..#", "#..##.......##..#", "#..##..###..##..#",
      "#.......#.......#", "####..#.#.#..####", "#.....#...#.....#", "#..#.........#..#", "#.##..##.##..##.#",
      "#...............#", "#################"}},
    {"NIGHT GRID",
     "NEON DISTRICT",
     0x8157bb,
     0x39335b,
     0x695192,
     0xff7fe9,
     {"#################", "#...............#", "#.####.....####.#", "#......###......#", "#..#...###...#..#",
      "#..#.........#..#", "#..###..#..###..#", "#.....#...#.....#", "#.###.#...#.###.#", "#.....#...#.....#",
      "#..###..#..###..#", "#..#.........#..#", "#..#...###...#..#", "#......###......#", "#.####.....####.#",
      "#...............#", "#################"}},
    {"CANOPY",
     "RECLAIMED LAB",
     0xbce5aa,
     0x385550,
     0x408474,
     0xd3ff73,
     {"#################", "#...............#", "#..##...#...##..#", "#.......#.......#", "###..##...##..###",
      "#....#.....#....#", "#.##...###...##.#", "#...#.......#...#", "#.#.#.##.##.#.#.#", "#...#.......#...#",
      "#.##...###...##.#", "#....#.....#....#", "###..##...##..###", "#.......#.......#", "#..##...#...##..#",
      "#...............#", "#################"}},
    {"EMBER VAULT",
     "MAGMA REFINERY",
     0xfb7866,
     0x49333f,
     0x86414b,
     0xffa344,
     {"#################", "#...............#", "#..#..#####..#..#", "#..#.........#..#", "#.....##.##.....#",
      "#.###.......###.#", "#...#..#.#..#...#", "###...##.##...###", "#.....#...#.....#", "###...##.##...###",
      "#...#..#.#..#...#", "#.###.......###.#", "#.....##.##.....#", "#..#.........#..#", "#..#..#####..#..#",
      "#...............#", "#################"}},
    {"SKYLINE",
     "HIGH ALTITUDE",
     0xa7c9fa,
     0x475271,
     0x8393ac,
     0xffcb53,
     {"#################", "#...............#", "#.##..#...#..##.#", "#.....#...#.....#", "#..##...#...##..#",
      "#...#..###..#...#", "#.#...#...#...#.#", "#.###.#...#.###.#", "#.......#.......#", "#.###.#...#.###.#",
      "#.#...#...#...#.#", "#...#..###..#...#", "#..##...#...##..#", "#.....#...#.....#", "#.##..#...#..##.#",
      "#...............#", "#################"}}};
struct Gun
{
    string name;
    int cap, damage, count;
    float delay, spread, load;
    Color tint;
};
Gun guns[] = {
    {"PULSE", 28, 23, 1, .105f, .009f, 1.3f, ice},           {"BURST CORE", 6, 17, 9, .72f, .091f, 1.75f, gold},
    {"LANCE", 5, 105, 1, 1.05f, 0, 1.9f, 0xd79aff},          {"BREAKER SG", 8, 15, 13, .88f, .112f, 2.05f, 0xff9860},
    {"VECTOR IX", 36, 14, 1, .065f, .024f, 1.18f, 0x76ecc1}, {"FALCON", 12, 54, 1, .34f, .004f, 1.53f, 0x9cb9ff},
    {"TITAN", 72, 25, 1, .134f, .022f, 3.15f, 0xff7a5e},     {"EMBER", 16, 32, 1, .205f, .012f, .94f, 0xff98ba}};
constexpr int gunCount = size(guns);
const char *roles[] = {"ASSAULT", "SPREAD", "PRECISION", "SHOTGUN", "SMG", "MARKSMAN", "SUPPORT", "SIDEARM"};
const char *fabrics[] = {"SLATE", "RANGER", "SAND", "FROST"};
Color cloth[] = {0x485969, 0x58644a, 0x947858, 0x98abb3};
constexpr int maxLevel = 12;
int xp = 0, legacy = 0, roundXP = 0, subpage = 0, editMod = 0;
float rankTime = 0, lockedTime = 0;
const int gunLevel[] = {1, 1, 1, 1, 3, 6, 9, 2};
const char *rewards[] = {"",
                         "Four starter guns + Halo",
                         "Ember + Moss",
                         "Vector IX + Soft grip",
                         "Rapid cell",
                         "Prism + Arctic",
                         "Falcon",
                         "Return grip",
                         "Reserve cell",
                         "Titan",
                         "Cinder",
                         "Ocean",
                         "Solar"};
const char *categories[] = {"OPTIC", "GRIP", "POWER CELL", "CAMO"};
struct Option
{
    const char *name;
    int level;
    const char *effect;
};
const vector<Option> options[] = {
    {{"DEFAULT", 1, "Standard sights"},
     {"HALO", 1, "Faster ADS and cyan ring"},
     {"PRISM", 5, "Extra zoom and violet reticle"}},
    {{"DEFAULT", 1, "Standard recoil"}, {"SOFT", 3, "Less camera kick"}, {"RETURN", 7, "Faster recoil recovery"}},
    {{"DEFAULT", 1, "Standard capacity"},
     {"RAPID", 4, "Shorter reload animation"},
     {"RESERVE", 8, "Greater ammo capacity"}},
    {{"FACTORY", 1, "Original finish"},
     {"MOSS", 2, "Green woodland pattern"},
     {"ARCTIC", 5, "Snow and slate pattern"},
     {"CINDER", 10, "Charcoal and ember pattern"},
     {"OCEAN", 11, "Blue digital pattern"},
     {"SOLAR", 12, "Gold and black pattern"}}};
int level()
{
    return min(maxLevel, 1 + xp / 1000);
}
bool unlocked(int g)
{
    return level() >= gunLevel[g] || (legacy & (1 << g));
}
struct Kit
{
    array<int, 4> slots{0, 1, 2, 3};
    int fabric = 0;
    array<array<int, 4>, gunCount> mod{};
};
int capacity(const Kit &k, int g)
{
    return guns[g].cap + (k.mod[g][2] == 2 ? (guns[g].cap + 3) / 4 : 0);
}
float loadTime(const Kit &k, int g)
{
    return guns[g].load * (k.mod[g][2] == 1 ? .8f : 1.f);
}
Kit kit, draft;
int editSlot = 0;
bool saved = true;
float displayTime = 0;
int slotOf(const Kit &k, int g)
{
    return int(find(k.slots.begin(), k.slots.end(), g) - k.slots.begin());
}
bool valid(const Kit &k)
{
    if (k.fabric < 0 || k.fabric >= 4)
        return false;
    for (int i = 0; i < 4; i++)
        if (k.slots[i] < 0 || k.slots[i] >= gunCount || slotOf(k, k.slots[i]) != i)
            return false;
    return true;
}
wstring kitPath()
{
    wchar_t dir[MAX_PATH] = {};
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", dir, MAX_PATH);
    if (!n || n >= MAX_PATH)
        return {};
    return wstring(dir) + L"\\FluxArena-loadout.txt";
}
bool storeKit(wstring file = kitPath())
{
    if (file.empty())
        return false;
    wstring temp = file + L".tmp";
    FILE *out = _wfopen(temp.c_str(), L"w");
    if (!out)
        return false;
    fprintf(out, "%d %d %d %d %d\nXP2 %d %d\n", kit.slots[0], kit.slots[1], kit.slots[2], kit.slots[3], kit.fabric, xp,
            legacy);
    for (auto m : kit.mod)
        fprintf(out, "%d %d %d %d\n", m[0], m[1], m[2], m[3]);
    bool good = !ferror(out);
    good = fclose(out) == 0 && good;
    return good && MoveFileExW(temp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
void restoreKit(wstring file = kitPath())
{
    if (file.empty())
        return;
    FILE *in = _wfopen(file.c_str(), L"r");
    if (!in)
        return;
    Kit k;
    int points = 0, keep = 0;
    bool good =
        fscanf(in, "%d%d%d%d%d", &k.slots[0], &k.slots[1], &k.slots[2], &k.slots[3], &k.fabric) == 5 && valid(k);
    if (good)
    {
        char id[8] = {};
        if (fscanf(in, "%7s", id) == 1)
        {
            good = string(id) == "XP2" && fscanf(in, "%d%d", &points, &keep) == 2 && points >= 0 &&
                   points <= 99999999 && keep >= 0 && keep < 256;
            for (auto &row : k.mod)
                for (int j = 0; j < 4; j++)
                {
                    int &v = row[j];
                    if (fscanf(in, "%d", &v) != 1 || v < 0 || v >= int(options[j].size()) ||
                        options[j][v].level > min(maxLevel, 1 + points / 1000))
                        good = false;
                }
        }
        else
            for (int g : k.slots)
                keep |= 1 << g;
    }
    fclose(in);
    if (good)
    {
        xp = points;
        legacy = keep;
        for (int g : k.slots)
            if (!unlocked(g))
                return;
        kit = k;
    }
}
struct Player
{
    float run = 0, gait = 0;
    V p, goal, lastSeen, cover, patrol, slideDir;
    float crouch = 0, slide = 0, sprint = 0, slideLock = 0, memory = 0, retreat = 0, think = 0, strafe = 1,
          tracking = 0;
    bool heldLow = false;
    float eyeHeight() const
    {
        return 1.52f - .64f * crouch;
    }
    float height() const
    {
        return 1.93f - .71f * crouch;
    }
    float yaw = 0, hp = 100, dead = 0, shield = 0, cd = 0, reload = 0, path = 0, flash = 0, hurt = 0, stride = 0;
    int gun = 0, ammo[gunCount] = {}, streak = 0, kills = 0, deaths = 0, target = -1;
};
Player b[8];
Player &me = b[0];
string names[] = {"YOU", "KITE", "ROOK", "WISP", "ONYX", "BOLT", "NOVA", "HEX"};
struct Beam
{
    V a, c;
    Color tint;
    float life;
};
vector<Beam> beams;
enum Mode
{
    Armory,
    Lobby,
    Play,
    Pause,
    Vote
};
Mode mode = Lobby, returnTo = Lobby;
int arena = 0, score[2], votes[3], pick = -1;
int pool = 0;
float ads = 0, scan = 0, boost = 0, noticeTime = 0;
string notice;
float blend()
{
    return ads * ads * (3 - 2 * ads);
}
float zoom()
{
    return 1 + blend() * ((kit.mod[me.gun][0] == 2 ? .47f : 0.f) + (me.gun == 2   ? 2.1f
                                                                    : me.gun == 5 ? .87f
                                                                    : me.gun == 3 ? .15f
                                                                                  : .32f));
}
void resetLife()
{
    ads = scan = boost = noticeTime = 0;
    me.streak = 0;
}
void reward()
{
    int tier = me.streak % 7;
    if (tier == 3)
    {
        scan = 12;
        notice = "RADAR SCAN   /   12 S";
    }
    else if (tier == 5)
    {
        me.hp = 100;
        notice = "HEALTH RESTORED";
    }
    else if (tier == 0)
    {
        boost = 20;
        notice = "FAST RELOAD   /   20 S";
    }
    else
        return;
    noticeTime = 2.4f;
}
float matchTime, pitch, vy, hit, kill, elapsed, voteTime;
bool keys[256], focused = false, aim = false, muted = false, testing = false;
void grantXP(int n)
{
    int before = level();
    xp = min(99999999, xp + n);
    roundXP += n;
    if (level() > before)
        rankTime = 3;
    if (!testing)
        saved = storeKit();
}
struct Spring
{
    float offset = 0, speed = 0;
    void step(float dt, float rate)
    {
        float v = speed + rate * offset, e = exp(-dt * rate);
        offset = (offset + v * dt) * e;
        speed = (speed - rate * v * dt) * e;
    }
};
Spring rise, drift;
float heat = 0;
void settle()
{
    rise = {};
    drift = {};
    heat = 0;
}
float cameraPitch()
{
    return clamp(pitch + rise.offset, -1.43f, 1.43f);
}
float cameraYaw()
{
    return me.yaw + drift.offset;
}
string feed;
float feedTime;
Color team(int i)
{
    return i < 4 ? ice : fire;
}
bool wall(int x, int z)
{
    return x < 0 || x >= N || z < 0 || z >= N || maps[arena].rows[z][x] == '#';
}
int cell(V p)
{
    return int(p.z / 3) * N + int(p.x / 3);
}
V center(int k)
{
    return {3.f * (k % N) + 1.5f, 0, 3.f * (k / N) + 1.5f};
}
bool clearAt(V p)
{
    for (float x : {-.36f, .36f})
        for (float z : {-.36f, .36f})
            if (wall(int((p.x + x) / 3), int((p.z + z) / 3)))
                return false;
    return true;
}
void walk(Player &a, V d)
{
    V old = a.p;
    if (clearAt(a.p + V{d.x, 0, 0}))
        a.p.x += d.x;
    if (clearAt(a.p + V{0, 0, d.z}))
        a.p.z += d.z;
    a.stride += (a.p - old).len() * 3;
    a.gait = (a.p - old).len() > .0001f ? 1 : 0;
}
// Breadth-first route to the next unobstructed tile.
V route(V p, V q)
{
    int start = cell(p), end = cell(q), prev[N * N] = {};
    if (start == end)
        return q;
    queue<int> todo;
    todo.push(start);
    prev[start] = start;
    while (!todo.empty())
    {
        int k = todo.front();
        todo.pop();
        for (int n : {k - N, k + N, k - 1, k + 1})
            if (!prev[n] && !wall(n % N, n / N))
            {
                prev[n] = k;
                if (n == end)
                {
                    while (prev[n] != start)
                        n = prev[n];
                    return center(n);
                }
                todo.push(n);
            }
    }
    return p;
}
// Ray distance to the level geometry using grid traversal.
float rangeToWall(V p, V d)
{
    int x = int(p.x / 3), z = int(p.z / 3), sx = d.x > 0 ? 1 : -1, sz = d.z > 0 ? 1 : -1;
    float dx = 3 / max(abs(d.x), .000001f), dz = 3 / max(abs(d.z), .000001f);
    float tx = abs(x + (sx > 0) - p.x / 3) * dx, tz = abs(z + (sz > 0) - p.z / 3) * dz;
    float t = 100;
    while (!wall(x, z))
    {
        if (tx < tz)
        {
            x += sx;
            t = tx;
            tx += dx;
        }
        else
        {
            z += sz;
            t = tz;
            tz += dz;
        }
        if (t > 100)
            return 100;
    }
    return t;
}
bool visible(V p, V q)
{
    V d = q - p;
    return rangeToWall(p, d.unit()) >= d.len();
}
void spawn(int i)
{
    auto &a = b[i];
    int k = a.kills, d = a.deaths, g = a.gun;
    a = {};
    a.kills = k;
    a.deaths = d;
    a.gun = i ? int(rng() % gunCount) : (slotOf(kit, g) < 4 ? g : kit.slots[0]);
    for (int j = 0; j < gunCount; j++)
        a.ammo[j] = i ? guns[j].cap : capacity(kit, j);
    a.yaw = i < 4 ? 0 : pi;
    a.shield = 1.5f;
    a.cd = .35f;
    float best = -1;
    for (int x = 1; x <= 15; x++)
    {
        V p = center((i < 4 ? 15 : 1) * N + x);
        float v = rnd() * 2;
        if (!i)
            v += min(18.f, rangeToWall(p, forward(0))) * .75f;
        float nearDist = 10;
        for (auto &other : b)
            if (&other != &a && other.hp > 0)
                nearDist = min(nearDist, (other.p - p).len());
        v += nearDist;
        if (v > best)
        {
            best = v;
            a.p = p;
        }
    }
    a.goal = a.p;
    a.patrol = center((i < 4 ? 1 : 15) * N + 2 + (i % 4) * 4);
    if (!i)
    {
        pitch = vy = 0;
        settle();
    }
}
void start(int m)
{
    mode = Play;
    arena = m;
    pool = m / 3 * 3;
    roundXP = 0;
    rankTime = 0;
    matchTime = 0;
    resetLife();
    score[0] = score[1] = 0;
    beams.clear();
    hit = kill = feedTime = 0;
    aim = false;
    for (auto &a : b)
        a = {};
    me.gun = kit.slots[0];
    for (int i = 0; i < 8; i++)
        spawn(i);
}
void ballot()
{
    if (max(score[0], score[1]) >= limit)
        grantXP(score[0] > score[1] ? 750 : 500);
    mode = Vote;
    pool = 3 - pool;
    voteTime = 12;
    pick = -1;
    fill_n(votes, 3, 0);
    for (int i = 1; i < 8; i++)
        votes[rng() % 3]++;
}
void choose(int m)
{
    if (pick >= 0)
        votes[pick]--;
    votes[m]++;
    pick = m;
}
int winner()
{
    int w = pick < 0 ? rng() % 3 : pick;
    for (int j = 0; j < 3; j++)
        if (votes[j] > votes[w])
            w = j;
    return pool + w;
}

// Short synthesized clips are mixed into stereo blocks, independent of match RNG.
namespace Audio
{
constexpr int rate = 44100, frames = 672;
HWAVEOUT output = nullptr;
struct Block
{
    WAVEHDR header{};
    short pcm[frames * 2] = {};
};
Block blocks[4];
vector<float> clips[10];
mt19937 noiseRng(1433);
float noise()
{
    return 2 * generate_canonical<float, 24>(noiseRng) - 1;
}
struct Voice
{
    int id;
    float cursor, rate, left, right;
};
vector<Voice> voices;
void generate()
{
    const float tone[] = {86, 66, 62, 54, 118, 81, 73, 127};
    const float duration[] = {.39, .53, .75, .69, .26, .47, .52, .3};
    for (int i = 0; i < 10; i++)
    {
        auto &clip = clips[i];
        clip.resize(int(rate * (i < 8 ? duration[i] : .23f)));
        float lo = 0, mid = 0, tail = 0;
        for (int n = 0; n < int(clip.size()); n++)
        {
            float t = float(n) / rate, r = noise();
            lo += .064f * (r - lo);
            mid += .32f * (r - mid);
            tail += .018f * (r - tail);
            float sample = 0;
            if (i < 8)
            {
                float time = t / duration[i], f = tone[i];
                float crack = (r - mid) * exp(-t * 335) * .82f;
                float body = sin(2 * pi * f * (t + .008f * (1 - exp(-t * 190)))) * exp(-time * 15) * .83f;
                float grit = (mid - lo) * exp(-time * 17) * 1.17f + lo * exp(-time * 7) * 2.3f;
                float space = tail * exp(-time * 3.9f) * 1.55f;
                float click = t > .046f ? (r - mid) * exp(-(t - .046f) * 187) * .23f : 0;
                sample = tanh(crack + body + grit + space + click) * .87f;
                for (int delay : {1687, 2891, 5039})
                    if (n > delay)
                        sample += clip[n - delay] * .13f;
            }
            else if (i == 8)
            {
                for (float at : {0.f, .049f, .117f})
                    if (t >= at)
                        sample += exp(-(t - at) * 82) * (mid + .3f * sin(t * 5660));
            }
            else
                sample = .26f * (sin(t * 4300) + .65f * sin(t * 6400)) * exp(-22 * t);
            clip[n] = sample * min(1.f, (clip.size() - n) / 900.f);
        }
    }
}
void open()
{
    WAVEFORMATEX fmt = {WAVE_FORMAT_PCM, 2, rate, rate * 4, 4, 16, 0};
    if (waveOutOpen(&output, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR)
    {
        output = nullptr;
        return;
    }
    for (auto &b : blocks)
    {
        b.header.lpData = (LPSTR)b.pcm;
        b.header.dwBufferLength = sizeof b.pcm;
        waveOutPrepareHeader(output, &b.header, sizeof(WAVEHDR));
    }
}
void play(int id, float gain = 1, float pan = 0)
{
    if (muted || (!output && !testing))
        return;
    if (voices.size() >= 48)
        voices.erase(voices.begin());
    voices.push_back({id, 0, 1 + .042f * noise(), gain * sqrt(1 - pan), gain * sqrt(1 + pan)});
}
void mix(short *samples)
{
    float buf[frames * 2] = {};
    for (auto &v : voices)
    {
        auto &src = clips[v.id];
        for (int k = 0; k < frames && int(v.cursor) < int(src.size()); k++)
        {
            float x = src[int(v.cursor)];
            v.cursor += v.rate;
            buf[2 * k] += v.left * x;
            buf[2 * k + 1] += v.right * x;
        }
    }
    erase_if(voices, [](Voice v) { return v.cursor >= clips[v.id].size(); });
    for (int k = 0; k < frames * 2; k++)
        samples[k] = muted || (!testing && !focused) ? 0 : short(28500 * tanh(.71f * buf[k]));
}
void pump()
{
    if (!output)
        return;
    for (auto &b : blocks)
        if (!(b.header.dwFlags & WHDR_INQUEUE))
        {
            mix(b.pcm);
            waveOutWrite(output, &b.header, sizeof(WAVEHDR));
        }
}
void close()
{
    if (!output)
        return;
    waveOutReset(output);
    for (auto &b : blocks)
        waveOutUnprepareHeader(output, &b.header, sizeof(WAVEHDR));
    waveOutClose(output);
    output = nullptr;
}
} // namespace Audio
void shoot(int i, V dir)
{
    auto &a = b[i];
    auto &g = guns[a.gun];
    if (a.cd > 0 || a.reload > 0 || a.hp <= 0)
        return;
    if (!a.ammo[a.gun])
    {
        a.reload = i ? g.load : loadTime(kit, a.gun);
        return;
    }
    a.ammo[a.gun]--;
    a.cd = g.delay * (i ? 1.48f : 1);
    a.flash = .085f;
    a.shield = 0;
    V eye = a.p + V{0, a.eyeHeight(), 0};
    if (!i)
    {
        Audio::play(a.gun);
        const float impulse[] = {.94f, 1.87f, 2.61f, 2.29f, .68f, 1.52f, 1.25f, .95f};
        float force = impulse[a.gun] * (1 - .33f * blend()) * (kit.mod[a.gun][1] == 1 ? .71f : 1.f);
        heat = min(5.f, heat + 1);
        rise.speed += force * (1 + .061f * heat);
        drift.speed += force * (rnd() - .5f) * .75f;
    }
    else if (!testing)
    {
        V delta = a.p - me.p, side = forward(cameraYaw() + pi / 2);
        float pan = clamp((side.x * delta.x + side.z * delta.z) / max(.01f, delta.len()), -.94f, .94f);
        float gain = .48f / (1 + .014f * delta.len() * delta.len());
        Audio::play(a.gun, gain * (visible(me.p, a.p) ? 1.f : .36f), pan);
    }
    for (int n = 0; n < g.count; n++)
    {
        float spread = g.spread * (i ? 1 : 1 - blend() * (a.gun == 3 ? .14f : .55f)) +
                       (i ? .071f - .027f * min(1.f, a.tracking) : 0);
        auto jitter = [&]() { return (2 * rnd() - 1) * spread; };
        V d = (dir + V{jitter(), jitter(), jitter()}).unit();
        float t = rangeToWall(eye, d);
        if (d.y < 0)
            t = min(t, -eye.y / d.y);
        int victim = -1;
        for (int j = 0; j < 8; j++)
            if (j / 4 != i / 4 && b[j].hp > 0)
            {
                V r = b[j].p - eye;
                float h = d.x * d.x + d.z * d.z, u = (r.x * d.x + r.z * d.z) / h;
                float off = pow(r.x - u * d.x, 2) + pow(r.z - u * d.z, 2);
                if (off > .215f || u < 0)
                    continue;
                float v = max(0.f, u - sqrt((.215f - off) / h));
                if (v < t && d.y * u >= r.y && d.y * u <= r.y + b[j].height())
                {
                    t = v;
                    victim = j;
                }
            }
        beams.push_back({eye + d * .53f + V{0, -.23f, 0}, eye + d * t, team(i), .085f});
        if (victim < 0 || b[victim].shield > 0)
            continue;
        auto &v = b[victim];
        v.hp -= g.damage * (a.gun == 3 ? clamp((16.f - t) / 9.f, .12f, 1.f) : 1.f) * (i ? .68f : 1);
        v.hurt = .23f;
        if (!i)
            hit = .16f;
        if (v.hp <= 0)
        {
            v.dead = 3;
            v.deaths++;
            v.streak = 0;
            if (!victim)
                resetLife();
            a.kills++;
            a.streak++;
            if (!i)
            {
                reward();
                grantXP(100);
            }
            score[i / 4]++;
            feed = names[i] + "    /    " + g.name + "    /    " + names[victim];
            feedTime = 2.4f;
            if (!i)
            {
                kill = 1.15f;
                Audio::play(9);
            }
            if (score[i / 4] >= limit)
                break;
        }
    }
}

// Prefer nearby reachable cover with a clear approach and a blocked sight line.
bool findCover(Player &a, V threat)
{
    int origin = cell(a.p);
    float cost = 100;
    for (int dz = -3; dz <= 3; dz++)
        for (int dx = -3; dx <= 3; dx++)
        {
            int x = origin % N + dx, z = origin / N + dz;
            if (wall(x, z))
                continue;
            V q = center(z * N + x);
            float dist = (q - a.p).len();
            if (dist > 8 || visible(threat, q))
                continue;
            float value = dist + (visible(a.p, q) ? 0 : 2) - .25f * (q - threat).len();
            if (value < cost)
            {
                cost = value;
                a.cover = q;
            }
        }
    return cost < 100;
}
void bot(int i, float dt)
{
    auto &a = b[i];
    int target = -1;
    float rank = 1e6f;
    a.memory -= dt;
    a.retreat -= dt;
    a.think -= dt;
    a.path -= dt;
    for (int j = 0; j < 8; j++)
    {
        auto &enemy = b[j];
        if (i / 4 == j / 4 || enemy.hp <= 0)
            continue;
        V d = enemy.p - a.p;
        float dist = d.len();
        if (!visible(a.p, enemy.p))
            continue;
        V facing = forward(a.yaw);
        if (dist > 7 && d.x * facing.x + d.z * facing.z < -.24f * dist && enemy.flash <= 0 && a.hurt <= 0)
            continue;
        float value = dist + enemy.hp * .05f + (enemy.shield > 0 ? 15 : 0) - (j == a.target ? 3 : 0);
        if (value < rank)
        {
            target = j;
            rank = value;
        }
    }
    if (a.target != target)
    {
        a.tracking = 0;
        a.path = 0;
        if (target >= 0)
            a.cd = max(a.cd, .21f + .19f * rnd());
    }
    a.target = target;
    auto &gun = guns[a.gun];
    if (a.reload <= 0 && (a.ammo[a.gun] == 0 || (target < 0 && a.ammo[a.gun] <= gun.cap / 3)))
        a.reload = gun.load;
    if (target >= 0)
    {
        a.tracking += dt;
        a.lastSeen = b[target].p;
        a.memory = 3.6f;
        // Nearby squadmates investigate the last reported location.
        for (int j = 1; j < 8; j++)
            if (j != i && j / 4 == i / 4 && b[j].memory <= 0 && (b[j].p - a.p).len() < 13)
            {
                b[j].lastSeen = a.lastSeen;
                b[j].memory = 2.3f;
                b[j].path = 0;
            }
        if (a.think <= 0)
        {
            a.think = .47f + rnd() * .54f;
            if (rnd() < .65f)
                a.strafe = -a.strafe;
            if (a.retreat <= 0 && (a.reload > 0 || (a.hp < 38 && a.hurt > 0)) && findCover(a, a.lastSeen))
            {
                a.retreat = max(1.25f, a.reload);
                a.path = 0;
            }
        }
        V d = a.lastSeen - a.p;
        a.yaw = atan2(d.x, -d.z);
        if (b[target].shield <= 0 && (a.gun != 3 || d.len() < 12))
            shoot(i, (d + V{0, b[target].height() * .59f - a.eyeHeight(), 0}).unit());
    }
    V motion;
    if (target >= 0 && a.retreat <= 0)
    {
        float dist = (a.p - a.lastSeen).len();
        float ideal = a.gun == 2 || a.gun == 5 ? 15.f : a.gun == 0 || a.gun == 6 ? 9.f : 4.5f;
        V side = forward(a.yaw + pi / 2) * a.strafe;
        if (!clearAt(a.p + side * .62f))
        {
            a.strafe = -a.strafe;
            side = side * (-1);
        }
        motion = forward(a.yaw) * (dist > ideal + 1      ? 1.f
                                   : dist < ideal * .56f ? -.85f
                                                         : 0.f) +
                 side * (dist > ideal + 1 ? .23f : .78f);
        a.path = 0;
    }
    else
    {
        if ((a.p - a.patrol).len() < 1.25f)
            a.patrol = center((a.p.z < 25 ? 15 : 1) * N + 1 + rng() % 15);
        if (a.memory > 0 && (a.p - a.lastSeen).len() < 1.1f)
            a.memory = 0;
        V dest = a.retreat > 0 ? a.cover : a.memory > 0 ? a.lastSeen : a.patrol;
        dest.y = 0;
        if (a.path <= 0 || (a.goal - a.p).len() < .16f)
        {
            a.goal = route(a.p, dest);
            a.path = .43f;
            V step = (a.goal - a.p).unit();
            if (!clearAt(a.p + step * .35f) && (center(cell(a.p)) - a.p).len() > .25f)
                a.goal = center(cell(a.p));
        }
        motion = (a.goal - a.p).unit();
        if (target < 0 && motion.len() > .1f)
            a.yaw = atan2(motion.x, -motion.z);
    }
    for (auto &o : b)
        if (&o != &a && o.hp > 0 && (a.p - o.p).len() < 1.08f)
            motion = motion + (a.p - o.p).unit() * .68f;
    walk(a, motion * (dt * (a.retreat > 0 ? 4.85f : 3.85f) / max(1.f, motion.len())));
}
void movePlayer(Player &a, V d, float dt)
{
    bool low = keys['C'] || keys[VK_CONTROL];
    bool grounded = a.p.y <= 0;
    bool running = keys[VK_SHIFT] && !keys[VK_LBUTTON] && !aim && d.len() > .1f && grounded;
    a.slideLock -= dt;
    if (low && !a.heldLow && running && a.sprint >= .12f && a.slideLock <= 0)
    {
        a.slide = .67f;
        a.slideLock = 1.18f;
        a.slideDir = d.unit();
    }
    a.heldLow = low;
    a.sprint = running && !low && a.slide <= 0 ? a.sprint + dt : 0;
    a.run = clamp(a.run + dt * (a.sprint > 0 && a.reload <= 0 ? 5.f : -9.f), 0.f, 1.f);
    if (keys[VK_SPACE] && grounded)
    {
        vy = 5;
        a.slide = 0;
    }
    bool down = grounded && (low || a.slide > 0) && !keys[VK_SPACE];
    a.crouch = clamp(a.crouch + (down ? 7.f : -6.f) * dt, 0.f, 1.f);
    if (a.slide > 0)
    {
        V old = a.p;
        walk(a, a.slideDir * (dt * (2.6f + 13.f * a.slide)));
        a.slide -= (a.p - old).len() < dt ? 1.f : dt;
    }
    else
    {
        float speed = down ? 2.65f : aim ? 3.f : running ? 8.f : 5.6f;
        walk(a, d.unit() * (speed * dt));
    }
}
void update(float dt)
{
    if (mode == Vote)
    {
        if ((voteTime -= dt) <= 0)
            start(winner());
        return;
    }
    if (mode != Play)
        return;
    elapsed += dt;
    rankTime -= dt;
    float rate = kit.mod[me.gun][1] == 2 ? 28 : 18;
    rise.step(dt, rate);
    drift.step(dt, rate * .88f);
    heat = max(0.f, heat - dt * 3);
    matchTime += dt;
    scan -= dt;
    boost -= dt;
    noticeTime -= dt;
    bool raise = keys[VK_RBUTTON] && me.hp > 0 && me.reload <= 0 && !keys['R'];
    ads = clamp(ads + dt * (raise ? (me.gun == 2 ? 3.1f : 4.9f) * (kit.mod[me.gun][0] == 1 ? 1.3f : 1.f) : -6.5f), 0.f,
                1.f);
    feedTime -= dt;
    hit -= dt;
    kill -= dt;
    for (auto &e : beams)
        e.life -= dt;
    erase_if(beams, [](Beam e) { return e.life <= 0; });
    for (int i = 0; i < 8; i++)
    {
        auto &a = b[i];
        a.cd -= dt;
        a.flash -= dt;
        a.shield -= dt;
        a.hurt -= dt;
        if (a.hp <= 0)
        {
            if ((a.dead -= dt) <= 0)
                spawn(i);
            continue;
        }
        if (a.reload > 0 && (a.reload -= dt * (!i && boost > 0 ? 2.f : 1.f)) <= 0)
        {
            a.ammo[a.gun] = i ? guns[a.gun].cap : capacity(kit, a.gun);
            if (!i)
                Audio::play(8);
        }
        if (i)
            bot(i, dt);
        else
        {
            aim = keys[VK_RBUTTON];
            V d = forward(a.yaw) * (keys['W'] - keys['S']) + forward(a.yaw + pi / 2) * (keys['D'] - keys['A']);
            movePlayer(a, d, dt);
            vy -= 14 * dt;
            a.p.y = max(0.f, a.p.y + dt * vy);
            if (keys['R'] && a.reload <= 0 && a.ammo[a.gun] < capacity(kit, a.gun))
                a.reload = loadTime(kit, a.gun);
            if (keys[VK_LBUTTON])
                shoot(0, forward(cameraYaw()) * cos(cameraPitch()) + V{0, sin(cameraPitch()), 0});
        }
        if (score[i / 4] >= limit)
            break;
    }
    if (max(score[0], score[1]) >= limit)
        ballot();
}

HWND window;
HDC dc;
int W = 1280, H = 720;
float aspect = 16.f / 9, uiW = 1280;
void color(Color c, float f = 1, float alpha = 1)
{
    glColor4f(((c >> 16) & 255) * f / 255, ((c >> 8) & 255) * f / 255, (c & 255) * f / 255, alpha);
}
GLuint grain, clouds;
float noise(int x, int y, int period)
{
    unsigned v = unsigned(x & (period - 1)) * 314159u + unsigned(y & (period - 1)) * 762791u;
    v = (v ^ (v >> 16)) * 0x7feb352dU;
    v = (v ^ (v >> 15)) * 0x846ca68bU;
    return ((v ^ (v >> 16)) & 65535) / 65535.f;
}
float field(float u, float v, int period)
{
    float x = u * period, y = v * period;
    int i = int(x), j = int(y);
    float a = x - i, b = y - j;
    a = a * a * (3 - 2 * a);
    b = b * b * (3 - 2 * b);
    return (1 - b) * ((1 - a) * noise(i, j, period) + a * noise(i + 1, j, period)) +
           b * ((1 - a) * noise(i, j + 1, period) + a * noise(i + 1, j + 1, period));
}
void materials()
{
    for (int k = 0; k < 2; k++)
    {
        GLuint &id = k ? clouds : grain;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        vector<unsigned char> pixels(512 * 512);
        for (int y = 0; y < 512; y++)
            for (int x = 0; x < 512; x++)
            {
                float u = x / 512.f, v = y / 512.f;
                float f = field(u, v, 4) * .45f + field(u, v, 8) * .28f + field(u, v, 16) * .15f +
                          field(u, v, 32) * .08f + field(u, v, 64) * .04f;
                float m = k ? clamp((f - .42f) * 2.5f, 0.f, 1.f) * 175
                            : 149 + f * 68 + noise(x, y, 512) * 45 + field(u, v, 128) * 23 -
                                  (noise(x, y, 512) < .018f ? 70 : 0);
                pixels[y * 512 + x] = (unsigned char)clamp(m, 0.f, 255.f);
            }
        for (int n = 512, level = 0; n >= 1; n /= 2, level++)
        {
            GLenum fmt = k ? GL_ALPHA : GL_LUMINANCE;
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, level, fmt, n, n, 0, fmt, GL_UNSIGNED_BYTE, pixels.data());
            for (int j = 0; j < n / 2; j++)
                for (int i = 0; i < n / 2; i++)
                {
                    int q = 2 * (j * n + i);
                    pixels[j * n / 2 + i] = (pixels[q] + pixels[q + 1] + pixels[q + n] + pixels[q + n + 1]) / 4;
                }
        }
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
}
void vertex(V p)
{
    glVertex3f(p.x, p.y, p.z);
}
void box(float x, float y, float z, float w, float h, float depth, Color c, float light = 1)
{
    float l = x - w / 2, r = x + w / 2, bottom = y - h / 2, t = y + h / 2, f = z + depth / 2, k = z - depth / 2;
    glBegin(GL_QUADS);
    auto face = [&](float shade, V a, V b, V d, V e) {
        float u = (b - a).len() / 2.6f, v = (e - a).len() / 2.6f;
        color(c, light * shade);
        glTexCoord2f(0, 0);
        vertex(a);
        glTexCoord2f(u, 0);
        vertex(b);
        glTexCoord2f(u, v);
        vertex(d);
        glTexCoord2f(0, v);
        vertex(e);
    };
    face(1.19, {l, t, k}, {r, t, k}, {r, t, f}, {l, t, f});
    face(.49, {l, bottom, k}, {r, bottom, k}, {r, bottom, f}, {l, bottom, f});
    face(.96, {l, t, f}, {r, t, f}, {r, bottom, f}, {l, bottom, f});
    face(.8, {l, t, k}, {r, t, k}, {r, bottom, k}, {l, bottom, k});
    face(.69, {l, t, f}, {l, t, k}, {l, bottom, k}, {l, bottom, f});
    face(.85, {r, t, f}, {r, t, k}, {r, bottom, k}, {r, bottom, f});
    glEnd();
}
void rect(float x, float y, float w, float h, Color c, float alpha = 1)
{
    color(c, 1, alpha);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}
GLuint fontTex;
int widths[128];
// Rasterize the system font once into a portable OpenGL 1.1 atlas.
void fontInit()
{
    HDC mem = CreateCompatibleDC(dc);
    BITMAPINFO bi = {};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), 1024, -512, 1, 32, BI_RGB};
    void *pixels = nullptr;
    HBITMAP bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
    auto old = SelectObject(mem, bmp);
    HFONT font = CreateFontA(-50, 0, 0, 0, 800, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, "Segoe UI");
    auto prev = SelectObject(mem, font);
    SetTextColor(mem, RGB(255, 255, 255));
    SetBkColor(mem, 0);
    for (char ch = 32; ch < 127; ch++)
    {
        SIZE sz;
        GetTextExtentPoint32A(mem, &ch, 1, &sz);
        widths[int(ch)] = sz.cx;
        TextOutA(mem, ch % 16 * 64 + 2, ch / 16 * 64, &ch, 1);
    }
    GdiFlush();
    vector<unsigned char> alpha(1024 * 512);
    for (int i = 0; i < 1024 * 512; i++)
        alpha[i] = ((unsigned char *)pixels)[4 * i];
    glGenTextures(1, &fontTex);
    glBindTexture(GL_TEXTURE_2D, fontTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, 1024, 512, 0, GL_ALPHA, GL_UNSIGNED_BYTE, alpha.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    SelectObject(mem, prev);
    SelectObject(mem, old);
    DeleteObject(font);
    DeleteObject(bmp);
    DeleteDC(mem);
}
void label(string s, float x, float y, float size, Color c = white, float align = 0)
{
    float scale = size / 50;
    for (int ch : s)
        x -= align * (widths[ch] + 1) * scale;
    color(c);
    glEnable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
    for (int ch : s)
    {
        float u = ch % 16 / 16.f, v = ch / 16 / 8.f, r = x + 64 * scale, t = y + 64 * scale;
        glTexCoord2f(u, v);
        glVertex2f(x, y);
        glTexCoord2f(u + .0625f, v);
        glVertex2f(r, y);
        glTexCoord2f(u + .0625f, v + .125f);
        glVertex2f(r, t);
        glTexCoord2f(u, v + .125f);
        glVertex2f(x, t);
        x += (widths[ch] + 1) * scale;
    }
    glEnd();
    glDisable(GL_TEXTURE_2D);
}
void ortho()
{
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, uiW, 720, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}
void perspective(float zoom)
{
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    double y = .045 / zoom;
    glFrustum(-y * aspect, y * aspect, -y, y, .065, 180);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}
GLuint scenery[6];
// Bake tilted sunlight and ambient contact shading into the floor mesh.
void pavement(int x, int z, Color base, int seed)
{
    constexpr int n = 10;
    float shade[n + 1][n + 1];
    for (int j = 0; j <= n; j++)
        for (int i = 0; i <= n; i++)
        {
            float u = clamp(3.f * i / n, .01f, 2.99f), v = clamp(3.f * j / n, .01f, 2.99f);
            V p = {3 * x + u, 0, 3 * z + v};
            float edge = min({wall(x - 1, z) ? u : 4.f, wall(x + 1, z) ? 3 - u : 4.f, wall(x, z - 1) ? v : 4.f,
                              wall(x, z + 1) ? 3 - v : 4.f});
            float light = clamp((rangeToWall(p, {-.84f, 0, .543f}) - 3.4f) * 2, 0.f, 1.f);
            shade[j][i] = (.81f + light * .56f + seed * .002f) * (1 - .49f * exp(-edge * 2.8f));
        }
    for (int j = 0; j < n; j++)
    {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= n; i++)
            for (int k : {j, j + 1})
            {
                float u = float(i) / n, v = float(k) / n;
                color(base, shade[k][i]);
                glTexCoord2f(u, v);
                glVertex3f((x + u) * 3, 0, (z + v) * 3);
            }
        glEnd();
    }
    float X = x * 3 + 1.5f, Z = z * 3 + 1.5f;
    box(X, .001, Z - 1.49, 3, .002, .023, 0x222737);
    box(X - 1.49, .001, Z, .023, .002, 3, 0x222737);
    if (seed % 6 == 0)
    {
        box(X + .96, .002, Z, .55, .004, 1.76, 0x202b32);
        for (int k = 0; k < 13; k++)
            box(X + .96, .006, Z - .78 + k * .13, .48, .006, .054, 0x56636c);
    }
}
void buildArena()
{
    auto &m = maps[arena];
    for (int z = 0; z < N; z++)
        for (int x = 0; x < N; x++)
        {
            V p = center(z * N + x);
            float X = p.x, Z = p.z;
            int seed = (x * 79 + z * 37 + x * z * 17) % 29;
            if (!wall(x, z))
            {
                pavement(x, z, m.floor, seed);
                if ((x == 2 || x == 14 || x == 8) && z % 2)
                    box(X, .003, Z, .085, .01, 1.7, m.trim);
                continue;
            }
            bool edge = x == 0 || x == 16 || z == 0 || z == 16;
            float h = edge ? 5.6f : 3.55f + (seed % 4) * .42f;
            Color accent = z < 3 ? fire : z > 13 ? ice : m.trim;
            box(X, h / 2, Z, 3, h, 3, m.wall, .87f + seed * .007f);
            box(X, .27, Z, 3.06, .55, 3.06, 0x22293d);
            // Recessed service panels on exposed faces.
            for (int k = 0; k < 4; k++)
            {
                if (wall(x + (k == 1) - (k == 3), z + (k == 0) - (k == 2)))
                    continue;
                glPushMatrix();
                glTranslatef(X, 0, Z);
                glRotatef(k * 90, 0, 1, 0);
                box(0, h - .76, 1.51, 2.76, .033, .025, 0x353b45);
                box(0, .87, 1.51, 2.76, .026, .023, 0x353b45);
                for (int j : {-1, 1})
                {
                    box(j * 1.24, h * .5, 1.505, .028, h - .86, .025, 0x384251);
                    for (float y : {1.03f, h - .91f})
                        box(j * 1.13, y, 1.526, .066, .066, .025, 0x374654);
                }
                if (seed % 3 == 1)
                {
                    box(0, 1.81, 1.52, 1.59, 1.28, .055, 0x303c47);
                    box(0, 1.81, 1.552, 1.48, 1.19, .026, m.wall, .81);
                    box(-.49, 1.86, 1.582, .09, .36, .06, 0x18212e);
                    for (int l = 0; l < 5; l++)
                        box(.27, 1.56 + l * .078, 1.57, .59, .035, .03, 0x263342);
                    box(.27, 2.14, 1.576, .56, .068, .036, accent);
                }
                if (seed % 3 == 2)
                {
                    for (int l = 0; l < 7; l++)
                        box(-.87 + l * .29, 1.7, 1.519, .12, 1.43, .042, m.wall, .78);
                }
                glPopMatrix();
            }
            box(X, .62, Z, 3.075, .085, 3.075, accent);
            box(X, h - .18, Z, 3.08, .36, 3.08, 0x29364a);
            box(X, h - .41, Z, 3.09, .075, 3.09, accent);
            for (int j : {-1, 1})
            {
                box(X + j * 1.41, h / 2, Z, .13, h, 3.04, 0x374258);
                box(X, h / 2, Z + j * 1.41, 3.04, h, .13, 0x374258);
            }
            if (seed % 3 == 0)
            {
                for (int j = 0; j < 4; j++)
                {
                    box(X, 1.45 + j * .17, Z, 1.64, .095, 3.035, 0x2b3549);
                    box(X, 1.45 + j * .17, Z, 3.035, .095, 1.64, 0x2b3549);
                }
            }
            if (edge && seed % 3 == 1)
            {
                box(X, h + 1.15, Z, .1, 2.3, .1, ink);
                box(X, h + 2.35, Z, .22, .24, .22, accent);
            }
        }
    for (int i = 0; i < 62; i++)
    {
        float a = i * 2 * pi / 62, r = 48 + (i * 7) % 13, x = 25 + r * sin(a), z = 25 + r * cos(a), h = 7 + i * 17 % 21;
        box(x, h / 2, z, 6, h, 6, m.wall, .57f);
        for (int j = 0; j < 4; j++)
            box(x, h - 1 - j * .8, z, 6.04, .16, 6.04, m.trim, .8);
        if (i % 3 == 0)
            box(x, h + 2, z, .22, 4, .22, ink);
    }
}
// Rounded hard-surface shapes with a directional highlight along the bevel.
void shell(float x, float y, float z, float w, float h, float depth, Color c, float curve = .24f)
{
    float r = min(w, h) * curve;
    auto point = [&](int j, float inset, float zz) {
        float angle = (j / 4 + (j % 4) / 3.f) * pi * .5f;
        return V{x + (j / 4 == 0 || j / 4 == 3 ? 1 : -1) * (w / 2 - r) + (r - inset) * cos(angle),
                 y + (j < 8 ? 1 : -1) * (h / 2 - r) + (r - inset) * sin(angle), z + zz};
    };
    float rim = min(depth * .18f, r * .42f);
    for (int k = 0; k < 2; k++)
    {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 16; j++)
        {
            int m = j % 16;
            float a = (m / 4 + (m % 4) / 3.f) * pi * .5f;
            float L = .7f + .45f * sin(a) - .12f * cos(a) + .36f * pow(max(0.f, sin(a - .52f)), 16);
            color(c, L + (k ? .28f : 0));
            vertex(point(m, 0, k ? depth / 2 - rim : -depth / 2));
            color(c, k ? 1.04f : L);
            vertex(point(m, k ? rim : 0, k ? depth / 2 : depth / 2 - rim));
        }
        glEnd();
    }
    for (int j : {-1, 1})
    {
        glBegin(GL_POLYGON);
        color(c, j > 0 ? .86f : .63f);
        for (int k = 0; k < 16; k++)
            vertex(point(k, j > 0 ? rim : 0, j * depth / 2));
        glEnd();
    }
}

// Elliptical surfaces and articulated limbs share the same local coordinate frame.
void oval(V center, V radius, Color c)
{
    glPushMatrix();
    glTranslatef(center.x, center.y, center.z);
    glScalef(radius.x, radius.y, radius.z);
    struct Sample
    {
        V n;
        float light;
    };
    static const auto samples = []() {
        array<array<Sample, 17>, 9> mesh{};
        for (int j = 0; j <= 8; j++)
            for (int k = 0; k <= 16; k++)
            {
                float a = (j - 4) * pi / 8, b = k * pi / 8;
                V n = {cos(a) * cos(b), sin(a), cos(a) * sin(b)};
                mesh[j][k] = {n, .66f + .53f * max(0.f, n.y * .79f - n.x * .47f - n.z * .38f) + n.y * .15f};
            }
        return mesh;
    }();
    for (int l = 0; l < 8; l++)
    {
        glBegin(GL_QUAD_STRIP);
        for (int k = 0; k <= 16; k++)
            for (int j : {l, l + 1})
            {
                const auto &point = samples[j][k];
                color(c, point.light);
                glTexCoord2f(k / 16.f, j / 8.f);
                vertex(point.n);
            }
        glEnd();
    }
    glPopMatrix();
}
void limb(V from, V to, float r, Color c)
{
    V d = to - from, p = (from + to) * .5f;
    float len = d.len();
    if (len < .001f)
        return;
    glPushMatrix();
    glTranslatef(p.x, p.y, p.z);
    if (abs(d.x) + abs(d.z) > .0001f)
        glRotatef(acos(clamp(d.y / len, -1.f, 1.f)) * 180 / pi, d.z, 0, -d.x);
    oval({}, {r, len * .5f + r * .51f, r}, c);
    glPopMatrix();
}
void operatorModel(const Player &a, Color teamColor, Color fabric, float time, bool preview)
{
    float stride = a.stride, run = a.gait, cycle = sin(stride) * run;
    float shift = .021f * abs(cycle) + sin(time * 2.5f) * .005f;
    float reload = a.reload > 0 ? sin(pi * a.reload / guns[a.gun].load) : 0;
    Color web = 0x27313a, guard = 0x394754, rubber = 0x151b23;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, grain);
    for (int side : {-1, 1})
    {
        float swing = side * cycle, lift = max(0.f, cos(stride) * side) * .155f * run;
        V hip = {side * .12f, .94f + shift, 0},
          knee = {side * .151f, .553f + lift * .5f, -.067f - .155f * swing - .12f * lift};
        V ankle = {side * .179f, .141f + lift, .29f * -swing + .061f * side};
        limb(hip, knee, .117, fabric);
        limb(knee, ankle, .092, fabric);
        oval(knee + V{0, 0, -.074}, {.092, .115, .056}, guard);
        shell(knee.x, knee.y, knee.z - .126, .121, .094, .028, web);
        shell(hip.x + side * .104, .77 + shift, knee.z * .44, .08, .18, .154, guard);
        shell(ankle.x, ankle.y - .033, ankle.z - .045, .173, .166, .302, rubber, .43);
        shell(ankle.x, ankle.y - .105, ankle.z - .049, .182, .049, .319, web);
        oval(ankle, {.094, .113, .107}, web);
        for (int k = 0; k < 3; k++)
            box(ankle.x, ankle.y + .016 * k, ankle.z - .107, .111, .011, .024, guard);
    }
    glPushMatrix();
    glTranslatef(0, shift, 0);
    oval({0, .945, 0}, {.255, .18, .158}, fabric);
    oval({0, 1.235, 0}, {.291, .339, .186}, fabric);
    shell(0, 1.014, 0, .51, .084, .339, rubber);
    shell(0, 1.257, -.018, .497, .412, .358, web, .30);
    shell(0, 1.299, .179, .396, .374, .178, guard);
    shell(0, 1.324, .278, .283, .072, .025, teamColor);
    for (int j = 0; j < 4; j++)
        shell((j - 1.5) * .103, 1.141, -.219, .092, .19, .084, guard);
    for (int j = 0; j < 3; j++)
        box(0, 1.116 + j * .044, -.267, .403, .015, .015, web);
    shell(0, 1.348, -.207, .194, .064, .032, teamColor);
    shell(0, 1.251, .272, .225, .033, .032, teamColor);
    for (int side : {-1, 1})
    {
        shell(side * .192, 1.398, -.156, .072, .219, .12, guard, .32);
        shell(side * .242, 1.014, -.066, .084, .152, .21, web);
        oval({side * .295f, 1.409, 0}, {.137, .141, .149}, fabric);
        shell(side * .325, 1.43, -.026, .174, .112, .284, teamColor, .44);
    }
    oval({0, 1.565, -.025}, {.123, .131, .125}, rubber);
    glPushMatrix();
    glTranslatef(.025, 1.705, -.076);
    glRotatef(-7 + reload * 14, 1, 0, 0);
    oval({}, {.148, .191, .155}, web);
    oval({0, .075, 0}, {.184, .142, .188}, fabric);
    shell(0, .049, -.137, .315, .041, .162, guard);
    shell(0, -.016, -.144, .293, .108, .088, rubber, .44);
    for (int side : {-1, 1})
    {
        oval({side * .163f, -.005, 0}, {.043, .086, .084}, guard);
        shell(side * .069, -.012, -.188, .128, .069, .022, 0x38617a, .45);
        shell(side * .067, .002, -.205, .088, .014, .007, 0x8cbace);
    }
    oval({0, -.099, -.122}, {.103, .084, .077}, rubber);
    for (int j = 0; j < 3; j++)
        box(0, -.087 - j * .019, -.199, .082, .008, .009, guard);
    shell(0, .111, -.17, .105, .067, .044, web);
    glPopMatrix();
    float lower = reload * .18f + (preview ? .12f : 0.f) + .047f * run;
    V grip = {.118f, 1.341f - lower, -.295f}, support = {-.044f, 1.337f - lower - .1f * reload, -.552f + .22f * reload};
    for (int side : {-1, 1})
    {
        V shoulder = {side * .304f, 1.398f, 0}, elbow = {side * .355f, 1.13f - lower * .41f, -.21f},
          hand = side > 0 ? grip : support;
        limb(shoulder, elbow, .102, fabric);
        limb(elbow, hand, .083, fabric);
        oval(elbow, {.098, .102, .098}, web);
        oval(hand, {.079, .085, .099}, rubber);
    }
    glDisable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, fontTex);
    glTranslatef(grip.x, grip.y + .075, grip.z);
    glRotatef(13 + reload * 22, 0, 1, 0);
    glRotatef(preview ? -13 : -4 - reload * 22, 1, 0, 0);
    float length = a.gun == 7 ? .19f : a.gun == 2 ? .74f : a.gun == 4 ? .36f : .54f;
    shell(0, 0, -length * .34, .115, .126, length + .105, web);
    shell(0, .035, -length * .44, .118, .046, length * .77, guard);
    shell(0, 0, -length, .068, .069, .135, rubber, .48);
    shell(0, -.099, -.125, .079, .162, .089, rubber);
    shell(0, .079, -.089, .068, .051, .095, guns[a.gun].tint);
    if (a.flash > 0)
        oval({0, 0, -length - .105f}, {.064, .068, .161}, gold);
    glPopMatrix();
}
void robot(int i)
{
    auto &a = b[i];
    if (a.hp <= 0)
        return;
    glPushMatrix();
    glTranslatef(a.p.x, a.p.y, a.p.z);
    glRotatef(-a.yaw * 180 / pi, 0, 1, 0);
    glBegin(GL_TRIANGLE_FAN);
    color(ink, 1, .75);
    glVertex3f(0, .018, 0);
    for (int k = 0; k <= 32; k++)
    {
        color(ink, 1, 0);
        glVertex3f(.92f * cos(pi * k / 16), .018, .67f * sin(pi * k / 16));
    }
    glEnd();
    operatorModel(a, a.hurt > .15 ? white : team(i), i < 4 ? 0x526a80 : 0x805150, elapsed, false);
    if (i < 4 || a.shield > 0)
        box(0, 2.12, 0, .261, .052, .261, a.shield > 0 ? gold : ice);
    glPopMatrix();
}
GLuint paint[6];
void makePaint()
{
    Color palette[][4] = {{},
                          {0x263632, 0x637248, 0xbfa77b, 0x3b4c2d},
                          {0x485967, 0xafc7cf, 0xe2edf0, 0x748091},
                          {0x181b22, 0x8e3931, 0xf27d35, 0x353341},
                          {0x172856, 0x276197, 0x64ccdf, 0x207797},
                          {0x28252d, 0xf5ba46, 0xffe791, 0x85571d}};
    for (int c = 1; c <= 5; c++)
    {
        vector<unsigned char> rgb(256 * 256 * 3);
        for (int y = 0; y < 256; y++)
            for (int x = 0; x < 256; x++)
            {
                float u = (c == 4 ? x / 8 * 8 : x) / 256.f, v = (c == 4 ? y / 8 * 8 : y) / 256.f;
                float n = field(u, v, 8) * .58f + field(u, v, 16) * .29f + field(u, v, 32) * .13f;
                Color tint = palette[c][n < .35 ? 0 : n < .54 ? 1 : n < .67 ? 3 : 2];
                for (int j = 0; j < 3; j++)
                    rgb[(y * 256 + x) * 3 + j] = ((tint >> (16 - j * 8)) & 255) * (.87f + .13f * noise(x, y, 256));
            }
        glGenTextures(1, &paint[c]);
        glBindTexture(GL_TEXTURE_2D, paint[c]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 256, 256, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
}
void viewModel(bool preview = false)
{
    if (!preview && me.hp <= 0)
        return;
    glClear(GL_DEPTH_BUFFER_BIT);
    perspective(1);
    const Kit &setup = preview ? draft : kit;
    int g = preview ? draft.slots[editSlot] : me.gun;
    auto mod = setup.mod[g];
    Color c = guns[g].tint;
    float recoil = preview ? 0 : max(me.flash, 0.f),
          reload = !preview && me.reload > 0 ? sin(pi * me.reload / loadTime(kit, g)) : 0;

    float a = blend(), hip = 1 - a;
    float phase = preview ? 1 : clamp(1 - me.reload / loadTime(kit, g), 0.f, 1.f);
    auto ease = [](float x) {
        x = clamp(x, 0.f, 1.f);
        return x * x * (3 - 2 * x);
    };
    float reach = ease(phase * 4) * (1 - ease((phase - .76f) * 4.2f));
    float dip = ease((phase - .21f) * 3.7f) * (1 - ease((phase - .49f) * 3.7f));
    float run = hip * me.run * (1 - reload);
    float sway = sin(me.stride * .71f), bounce = abs(cos(me.stride * .71f));
    glTranslatef(-.116f * reload + run * (.071f * sway - .018f), .112f * reload + run * (.041f * bounce - .086f),
                 -.095f * reload);
    glRotatef(-17 * run + run * sway * 4, 0, 0, 1);
    glRotatef(-9 * run, 1, 0, 0);
    float axis = g == 2 ? .225f : g == 3 ? .165f : .203f;
    float pump = g == 3 ? .135f * sin(pi * clamp((.85f - me.cd) / .57f, 0.f, 1.f)) : 0;
    glTranslatef(.272f * hip, (-.262f + .009f * sin(me.stride)) * hip - axis * a - reload * .035f,
                 -.48f + a * (g == 2 ? .053f : -.035f) + recoil * .55f - hip * (g == 2 ? .215f : .044f));
    glRotatef(-reload * 42 - hip * min(1.f, me.slide > 0 ? me.crouch * me.slide * 5 : 0.f) * 14, 0, 0, 1);
    glRotatef(5 * hip + (rise.offset * 82 + recoil * 17) * (1 - .76f * a), 1, 0, 0);
    glRotatef(11 * hip + reload * 21 + run * 19 + drift.offset * 57, 0, 1, 0);
    if (preview)
    {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(-.91, .91, -.5, .5, -5, 5);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslatef(.315, -.035, 0);
        glRotatef(10, 1, 0, 0);
        glRotatef(67 + sin(displayTime) * 9, 0, 1, 0);
    }
    glBindTexture(GL_TEXTURE_2D, grain);
    glEnable(GL_TEXTURE_2D);
    GLfloat planeU[] = {1.5f, 0, .67f, 0}, planeV[] = {0, 1.6f, -.74f, 0};
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
    glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
    glTexGenfv(GL_S, GL_OBJECT_PLANE, planeU);
    glTexGenfv(GL_T, GL_OBJECT_PLANE, planeV);
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);
    Color steel = 0x475361, black = 0x1d252e;
    Color finishes[] = {0x5b6770, 0x957454, 0x596751, 0x554842, 0x337164, 0x526584, 0x726252, 0x784856};
    Color body = mod[3] ? 0xffffff : finishes[g];
    auto coating = [&](bool on) { glBindTexture(GL_TEXTURE_2D, on && mod[3] ? paint[mod[3]] : grain); };
    if (preview || g != 2 || ads < .85f)
    {
        if (!preview)
        {
            // Separate glove, jacket cuff and hard knuckle pads.
            glPushMatrix();
            float handZ = g == 7 ? -.082f : g == 4 ? -.238f : -.35f;
            glTranslatef(-.125f - .11f * dip + .044f * reach, -.103f - .077f * reach - .146f * dip,
                         handZ + pump + (-.131f - handZ) * reach);
            glRotatef(reach * 43, 0, 0, 1);
            glRotatef(-27, 0, 1, 0);
            glRotatef(32, 1, 0, 0);
            shell(0, -.02, .24, .151, .162, .411, cloth[kit.fabric], .45);
            for (int j = 0; j < 4; j++)
                shell(0, -.02, .158 + j * .044, .16, .166, .021, cloth[kit.fabric], .48);
            shell(0, -.01, .084, .156, .156, .078, 0x1a222a, .43);
            shell(0, 0, -.031, .147, .157, .21, 0x30383c, .48);
            for (int k = 0; k < 4; k++)
            {
                oval({-.064f, .034f, -.108f + k * .042f}, {.034, .054, .021}, 0x252b31);
                shell(-.088, .043, -.107 + k * .042, .018, .042, .029, 0x485154, .41);
            }
            oval({.003, .093, -.029}, {.04, .045, .082}, 0x353e43);
            shell(-.076, -.016, .082, .018, .074, .071, 0x161b23);
            box(-.087, -.016, .082, .008, .044, .046, c);
            glPopMatrix();
        }
        shell(0, -.142, .096, .089, .213, .115, black);
        if (mod[1])
            for (int j = 0; j < 4; j++)
                shell(0, -.109 - j * .032, .096, .098, .014, .12, mod[1] == 1 ? 0x45b693 : 0xd39655);
        glPushMatrix();
        glTranslatef(-.105f * dip, -.142f - .171f * dip, -.14f);
        glRotatef(21 * dip, 0, 0, 1);
        if (mod[2] == 2)
            glScalef(1, 1.42, 1);
        shell(0, 0, 0, g == 6 ? .176 : .085, g == 7 ? .113 : .208, .132, black);
        for (int k = 0; k < 4; k++)
            box(0, -.079 + k * .044, 0, g == 6 ? .18 : .09, .011, .134, steel);
        if (mod[2])
            shell(0, -.099, 0, g == 6 ? .19 : .099, .027, .147, mod[2] == 1 ? ice : gold);
        glPopMatrix();
        if (g == 7 || g == 4)
            glScalef(1, 1, g == 7 ? .49f : .71f);
        if (!preview)
            shell(.02, -.152, .10, .139, .205, .211, black, .4);
        shell(0, -.046, -.034, .154, .126, .56, black);
        coating(true);
        shell(0, .032, .007, .163, .129, .472, body, .25);
        coating(false);
        shell(0, .028, .247, .152, .107, .034, black);
        shell(0, .029, .265, .118, .076, .009, 0x343e47);
        for (int k : {-1, 1})
        {
            shell(k * .047, .03, .271, .015, .015, .006, 0x11181e, .5);
            box(k * .047, .03, .275, .009, .002, .003, steel);
        }
        shell(0, .032, .272, .058, .013, .006, c);
        for (int k = 0; k < 6; k++)
            box(-.082, .031, .036 + k * .026, .006, .048, .011, black);
        shell(-.083, -.027, .057, .016, .029, .088, steel);
        shell(-.084, .032, -.078, .009, .052, .159, black);
        box(-.09, .04, -.086, .007, .014, .11, 0x66717a);
        for (int k = 0; k < 3; k++)
            box(-.087, -.017, -.12 + k * .023, .005, .01, .015, c);
        shell(0, .099, -.095, .092, .021, .557, black);
        for (int j = 0; j < 14; j++)
            shell(0, .115, .166 - j * .038, .108, .016, .024, steel);
        for (int j = 0; j < (g == 1 ? 2 : 1); j++)
        {
            float x = g == 1 ? j * .08f - .04f : 0;
            float len = g == 2 ? .97f : g == 3 ? .87f : .64f;
            shell(x, .028, -.205f - len * .5f, .071, .073, len, 0x323b46, .49);
            shell(x, .028, -.2f - len, .089, .089, .123, black, .49);
        }
        if (g != 3 && g != 7)
        {
            coating(true);
            shell(0, .018, -.442, .162, .129, .41, body);
            coating(false);
            for (int k = 0; k < 7; k++)
            {
                shell(-.081, .033, -.288 - k * .048, .014, .042, .032, black);
                shell(0, .079, -.288 - k * .048, .085, .012, .022, black);
            }
            shell(0, .019, -.64, .169, .14, .026, steel);
        }
    }
    if (g == 2)
    {
        if (preview || ads < .85f)
        {
            shell(0, axis, .012, .16, .16, .32, black, .5);
            shell(0, axis, -.178, .2, .2, .103, steel, .5);
            shell(0, axis, .17, .187, .187, .071, black, .5);
            shell(0, axis, .212, .161, .161, .015, 0x224255, .5);
            shell(0, axis + .086, .053, .084, .047, .072, steel, .24);
            shell(-.084, axis, .053, .05, .072, .072, steel, .25);
            for (float z : {-.073f, .097f})
            {
                shell(0, axis, z, .178, .178, .033, steel, .48);
                shell(0, .142, z, .106, .064, .051, black);
            }
        }
        // Open sight housing. The rear rim surrounds the projected reticle.
        for (int j = 0; j < 64; j++)
        {
            glPushMatrix();
            glTranslatef(0, axis, .213f);
            glRotatef(j * 360.f / 64, 0, 0, 1);
            box(0, .09, 0, .01, .017, .038, 0x152232);
            box(0, .092, .021, .01, .004, .005, 0x647387);
            glPopMatrix();
        }
        box(0, .128, .19, .09, .03, .08, ink);
    }
    else if (g == 3)
    {
        shell(0, .023, -.79, .094, .095, .44, black, .49);
        shell(0, -.073, -.52, .102, .092, .71, steel, .48);
        for (int j = 0; j < 8; j++)
            shell(0, -.066, -.54f + j * .032f + pump, .163, .13, .029, j % 2 ? 0x604337 : 0x795340, .4);
        box(0, .113, -.91, .013, .094, .021, ink);
        box(0, axis, -.91, .012, .012, .017, c);
        for (int j : {-1, 1})
            box(.033 * j, .148, .09, .033, .048, .028, ink);
    }
    else if (g == 1 || g == 5)
    {
        for (int j = 0; j < 36; j++)
        {
            glPushMatrix();
            glTranslatef(0, axis, .033);
            glRotatef(j * 10, 0, 0, 1);
            box(0, .076, 0, .014, .016, .086, black);
            box(0, .077, .045, .014, .009, .008, steel);
            glPopMatrix();
        }
        shell(0, .132, .033, .109, .031, .082, steel);
        shell(.079, axis, .033, .039, .048, .05, black);
    }
    else if (g == 7 || g == 4)
    {
        shell(0, .153, -.482, .025, .095, .04, steel);
        shell(0, .197, -.482, .019, .015, .018, c);
        for (int j : {-1, 1})
        {
            shell(j * .04, .151, .073, .042, .078, .059, black);
            shell(j * .04, .175, .104, .014, .014, .006, c);
        }
    }
    else
    {
        for (int j : {-1, 1})
        {
            shell(.076 * j, axis, .04, .014, .15, .046, black);
            shell(.077 * j, axis - .045, .042, .025, .048, .049, steel);
            shell(.077 * j, axis - .045, .071, .013, .013, .011, ink, .5);
        }
        shell(0, axis + .075, .04, .164, .016, .045, steel);
        box(0, axis - .075, .04, .164, .014, .033, ink);
        shell(0, axis + .085, .04, .05, .006, .024, c);
    }
    if (g == 6)
    {
        coating(true);
        shell(0, .038, -.474, .211, .181, .31, body);
        coating(false);
        for (int j = 0; j < 6; j++)
            shell(0, .048, -.567 + j * .039, .219, .173, .013, black);
    }
    if (mod[0])
    {
        Color lens = mod[0] == 1 ? ice : 0xcc92ff;
        for (int j : {-1, 1})
            shell(j * .073, axis - .055, .049, .021, .032, .052, lens);
    }
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glDisable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, fontTex);
    if (recoil > .031 && (g != 2 || ads < .85f))
    {
        glBegin(GL_TRIANGLE_FAN);
        float tip = g == 2 ? -1.23f : g == 3 ? -1.13f : -.92f;
        color(white);
        glVertex3f(0, .025, tip);
        for (int j = 0; j <= 16; j++)
        {
            float r = j % 2 ? .07f : .184f;
            color(gold, 1, .08);
            glVertex3f(r * cos(pi * j / 8), .025f + r * sin(pi * j / 8), tip - r);
        }
        glEnd();
    }
}
void scene()
{
    auto &m = maps[arena];
    ortho();
    glBegin(GL_QUADS);
    color(arena == 2 ? 0x130f39 : 0x23699b);
    glVertex2f(0, 0);
    glVertex2f(uiW, 0);
    color(m.sky);
    glVertex2f(uiW, 720);
    glVertex2f(0, 720);
    glEnd();
    perspective(zoom());
    V eye =
        me.p + V{0, me.hp > 0 ? me.eyeHeight() + .022f * sin(me.stride) * (1 - me.crouch) * (1 - blend()) : .55f, 0};
    glRotatef(-cameraPitch() * 180 / pi, 1, 0, 0);
    glRotatef(cameraYaw() * 180 / pi, 0, 1, 0);
    glTranslatef(-eye.x, -eye.y, -eye.z);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, clouds);
    glBegin(GL_QUADS);
    color(m.sky, 1.25, .88);
    for (int j : {0, 1, 2, 3})
    {
        int x = j == 1 || j == 2 ? 1 : -1, z = j >= 2 ? 1 : -1;
        glTexCoord2f(x * 2 + elapsed * .0018f, z * 2);
        glVertex3f(eye.x + 105 * x, 21, eye.z + 105 * z);
    }
    glEnd();
    glDisable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, fontTex);
    GLfloat fog[] = {float(m.sky >> 16) / 255, float((m.sky >> 8) & 255) / 255, float(m.sky & 255) / 255, 1};
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, fog);
    glFogf(GL_FOG_START, 9);
    glFogf(GL_FOG_END, 69);
    if (!scenery[arena])
    {
        scenery[arena] = glGenLists(1);
        glNewList(scenery[arena], GL_COMPILE);
        buildArena();
        glEndList();
    }
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, grain);
    glCallList(scenery[arena]);
    glDisable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, fontTex);
    for (int i = 1; i < 8; i++)
        robot(i);
    glLineWidth(2);
    glBegin(GL_LINES);
    for (auto e : beams)
    {
        color(e.tint, 1, e.life * 11);
        vertex(e.a);
        vertex(e.c);
    }
    glEnd();
    glDisable(GL_FOG);
    viewModel();
    ortho();
}

void plan(int m, float x, float y, float s, bool live = false)
{
    rect(x, y, 17 * s, 17 * s, ink, .89);
    for (int j = 0; j < N; j++)
        for (int k = 0; k < N; k++)
            if (maps[m].rows[j][k] == '#')
                rect(x + k * s, y + j * s, s + .1, s + .1, maps[m].sky, .67);
    if (!live)
        return;
    for (int i = 7; i >= 0; i--)
        if (b[i].hp > 0 && (i < 4 || scan > 0 || visible(me.p, b[i].p)))
        {
            float X = x + b[i].p.x * s / 3, Y = y + b[i].p.z * s / 3;
            rect(X - 3, Y - 3, 6, 6, i ? team(i) : white);
            if (!i)
                for (int t = 4; t < 12; t++)
                {
                    V f = forward(me.yaw);
                    rect(X + f.x * t - 1, Y + f.z * t - 1, 2, 2, white);
                }
        }
}
void menu()
{
    bool vote = mode == Vote;
    float mid = uiW / 2;
    rect(0, 0, uiW, 720, ink);
    for (int i = 0; i < 80; i++)
        rect(i * 23, 0, 1, 720, ice, .038);
    rect(mid - 455, 59, 6, 93, ice);
    label(vote ? (score[0] == score[1]  ? "DRAW"
                  : score[0] > score[1] ? "VICTORY"
                                        : "DEFEAT")
               : "FLUX  /  ARENA",
          mid - 430, 42, 60);
    label(vote ? "BLUE   " + to_string(score[0]) + "     /     " + to_string(score[1]) +
                     "   RED      +      VOTE FOR THE NEXT ARENA"
               : "TEAM DEATHMATCH      /      4 V 4      /      FIRST TO 45      /      TAB   SWITCH TRIO",
          mid - 429, 127, 17, ice);
    if (!saved && !vote)
        label("SESSION ONLY", mid + 443, 69, 16, gold, 1);
    if (saved)
        label("LV " + to_string(level()) + "   /   " +
                  (vote                  ? "+" + to_string(roundXP) + " XP"
                   : level() == maxLevel ? string("MAX")
                                         : to_string(xp % 1000) + " / 1000 XP"),
              mid + 450, vote ? 119 : 69, 16, gold, 1);
    if (vote)
        label(to_string(int(ceil(voteTime))) + " S", mid + 450, 64, 42, gold, 1);
    for (int i = 0; i < 3; i++)
    {
        auto &m = maps[pool + i];
        float x = mid - 455 + 310 * i;
        bool chosen = (vote ? pick : arena - pool) == i;
        rect(x, 195, 290, 339, chosen ? 0x223750 : 0x122238);
        rect(x, 195, 290, 5, chosen ? ice : m.sky);
        label("0" + to_string(i + 1), x + 19, 211, 19, m.sky);
        label(vote ? to_string(votes[i]) + " VOTES" : m.theme, x + 270, 216, 13, chosen ? ice : white, 1);
        plan(pool + i, x + 51.5, 252, 11);
        label(m.name, x + 145, 450, 26, white, .5);
        label(chosen ? (vote ? "YOUR VOTE" : "SELECTED") : "[ " + to_string(i + 1) + " ]", x + 145, 494, 15,
              chosen ? ice : m.sky, .5);
    }
    label(vote ? "1 / 2 / 3    CHANGE VOTE           ENTER    FINISH VOTE"
               : "1 / 2 / 3    MAP         L    LOADOUT         ENTER    START",
          mid, 567, 22, ice, .5);
    label(vote ? "Seven bots have voted. Your choice breaks a tie for first place."
               : "WASD   Move      Shift   Sprint      Space   Jump      Mouse   Fire / ADS      R   Reload      1-4  "
                 " Guns",
          mid, 625, 17, white, .5);
    label("F11    FULLSCREEN        /        C    CROUCH OR SLIDE        /        ESC    QUIT", mid, 674, 13, 0xa6b5ce,
          .5);
}
void hud()
{
    float x = uiW / 2;
    if (me.gun == 2 && ads > .85f && me.hp > 0)
    {
        float opacity = clamp((blend() - .93925f) / .06075f, 0.f, 1.f);
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 128; j++)
        {
            float a = j * pi / 64, dx = cos(a), dy = sin(a);
            color(ink, 1, opacity * .88f);
            glVertex2f(x + dx * 216, 360 + dy * 216);
            glVertex2f(x + dx * uiW, 360 + dy * uiW);
        }
        glEnd();
    }
    if (rankTime > 0)
    {
        rect(x - 215, 164, 430, 39, ink, .93);
        label("LEVEL " + to_string(level()) + "    /    " + rewards[level()], x, 171, 19, gold, .5);
    }
    label("LV " + to_string(level()) + "    +" + to_string(roundXP) + " XP", 41, 585, 16, gold);
    if (me.hurt > 0)
        rect(0, 0, uiW, 720, fire, me.hurt * .85);
    plan(arena, 25, 25, 8, true);
    label(maps[arena].name, 25, 164, 15);
    rect(25, 192, 158, 30, ink, .84);
    label("STREAK   /   " + to_string(me.streak), 35, 196, 16, gold);
    if (scan > 0)
        label("RADAR   " + to_string(int(ceil(scan))) + "s", 25, 228, 16, ice);
    if (boost > 0)
        label("FAST RELOAD   " + to_string(int(ceil(boost))) + "s", 25, 252, 16, gold);
    if (noticeTime > 0)
    {
        rect(x - 150, 115, 300, 38, ink, .85);
        label(notice, x, 122, 18, gold, .5);
    }
    rect(x - 143, 20, 286, 66, ink, .86);
    rect(x - 143, 20, 72, 4, ice);
    rect(x + 71, 20, 72, 4, fire);
    label(to_string(score[0]), x - 107, 29, 35, ice, .5);
    label(to_string(score[1]), x + 107, 29, 35, fire, .5);
    char time[32];
    int t = int(matchTime);
    snprintf(time, sizeof(time), "%02d:%02d", t / 60, t % 60);
    label(time, x, 25, 25, white, .5);
    label("TDM   /   45", x, 59, 13, gold, .5);
    if (feedTime > 0)
    {
        rect(uiW - 303, 25, 278, 36, ink, .8);
        label(feed, uiW - 37, 32, 15, white, 1);
    }
    if (me.hp > 0)
    {
        Color c = hit > 0 ? gold : white;
        for (int j : {-1, 1})
        {
            rect(x + j * 11 - 4, 359, 8, 2, c, 1 - blend());
            rect(x - 1, 360 + j * 11 - 4, 2, 8, c, 1 - blend());
            if (hit > 0)
                for (int k : {-1, 1})
                    for (int r = 6; r < 13; r++)
                        rect(x + j * r, 360 + k * r, 2, 2, gold);
        }
        if (ads > .85f)
        {
            float opacity = (blend() - .93925f) / .06075f;
            if (me.gun == 2)
            {
                rect(x - 207, 359, 414, 2, ink, opacity);
                rect(x - 1, 153, 2, 414, ink, opacity);
                for (int j = -5; j <= 5; j++)
                    if (j)
                    {
                        rect(x + j * 30 - 1, 355, 2, 10, ink, opacity);
                        rect(x - 5, 359 + j * 30, 10, 2, ink, opacity);
                    }
            }
            int optic = kit.mod[me.gun][0];
            if (optic)
            {
                color(optic == 1 ? ice : 0xce94ff, 1, opacity);
                glBegin(GL_LINE_LOOP);
                int sides = optic == 1 ? 32 : 4;
                for (int j = 0; j < sides; j++)
                    glVertex2f(x + 11 * cos(2 * pi * j / sides), 360 + 11 * sin(2 * pi * j / sides));
                glEnd();
            }
            if (me.gun != 3 || optic)
            {
                rect(x - 3, 357, 6, 6, ink, opacity * .67f);
                rect(x - 2, 358, 4, 4, hit > 0 ? gold : 0xff503d, opacity);
            }
        }
        else
            rect(x - 1, 359, 2, 2, c);
        if (kill > 0)
            label("ELIMINATION   +100 XP", x, 415, 18, gold, .5);
        if (me.shield > 0)
            label("SPAWN SHIELD", x, 520, 15, gold, .5);
        auto &g = guns[me.gun];
        if (me.reload > 0)
        {
            label("RELOADING", x, 550, 16, white, .5);
            rect(x - 75, 580, 150, 4, ink);
            rect(x - 75, 580, 150 * (1 - me.reload / loadTime(kit, me.gun)), 4, g.tint);
        }
        rect(25, 614, 236, 80, ink, .88);
        label("+", 40, 617, 40, ice);
        label(to_string(int(ceil(me.hp))), 87, 614, 41);
        rect(42, 676, 200, 6, 0x334562);
        rect(42, 676, 2 * me.hp, 6, me.hp <= 30 ? fire : ice);
        rect(uiW - 261, 614, 236, 80, ink, .88);
        label(to_string(slotOf(kit, me.gun) + 1) + "   /   " + g.name, uiW - 244, 624, 17, g.tint);
        label(to_string(me.ammo[me.gun]) + "  /  " + to_string(capacity(kit, me.gun)), uiW - 42, 644, 30, white, 1);
        if (me.crouch > .15f)
            label(me.slide > 0 ? "SLIDING" : "CROUCHED", x, 618, 17, ice, .5);
        if (ads < .1f)
            label("TAB    STATS        ESC    PAUSE", x, 661, 14, white, .5);
    }
    else
    {
        rect(x - 178, 312, 356, 95, ink, .88);
        label("REBOOT IN  " + to_string(int(ceil(me.dead))), x, 335, 31, fire, .5);
    }
    if (!saved && mode == Pause)
        label("LOADOUT SAVED FOR THIS SESSION ONLY", x, 82, 15, gold, .5);
    if (keys[VK_TAB] || mode == Pause)
    {
        rect(x - 265, 117, 530, 480, ink, .96);
        label(mode == Pause ? "PAUSED" : "TEAM STATS", x, 133, 31, white, .5);
        label("KILLS       DEATHS", x + 208, 194, 15, white, 1);
        for (int i = 0; i < 8; i++)
        {
            float y = 220 + i * 31 + (i >= 4 ? 14 : 0);
            label(names[i], x - 202, y, 19, team(i));
            label(to_string(b[i].kills), x + 89, y, 19, white, .5);
            label(to_string(b[i].deaths), x + 181, y, 19, white, .5);
        }
        if (mode == Pause)
        {
            label("ESC   Resume      L   Loadout      V   Vote      Q   Lobby", x, 510, 16, ice, .5);
            label(muted ? "M   Sound off" : "M   Sound on", x, 546, 16, gold, .5);
        }
    }
}
void armory()
{
    float mid = uiW * .5f, x = mid - 452;
    int g = draft.slots[editSlot];
    auto &weapon = guns[g];
    Color accent = weapon.tint;
    rect(0, 0, uiW, 720, ink);
    rect(x, 46, 6, 77, accent);
    label(subpage == 1 ? "ATTACHMENTS" : subpage == 2 ? "PROGRESSION" : "LOADOUT", x + 24, 30, 43);
    label("LV " + to_string(level()) + "    /    " +
              (level() == maxLevel ? to_string(xp) + " XP" : to_string(xp % 1000) + " OF 1000 XP"),
          mid + 448, 43, 17, gold, 1);
    rect(mid + 245, 78, 203, 5, 0x27415b);
    rect(mid + 245, 78, 203 * (level() == maxLevel ? 1.f : (xp % 1000) / 1000.f), 5, gold);
    const char *pages[] = {"L   SLOTS", "G   ATTACHMENTS", "U   UNLOCKS"};
    for (int j = 0; j < 3; j++)
    {
        rect(x + 21 + j * 163, 94, 155, 36, j == subpage ? 0x225068 : 0x14253a);
        label(pages[j], x + 98 + j * 163, 101, 15, j == subpage ? ice : white, .5);
    }
    label("F   UNIFORM     " + string(fabrics[draft.fabric]), mid + 448, 101, 16, white, 1);
    if (subpage == 2)
    {
        for (int i = 1; i <= maxLevel; i++)
        {
            float lx = x + ((i - 1) / 6) * 458, ly = 159 + (i - 1) % 6 * 63;
            bool done = i <= level();
            rect(lx, ly, 446, 55, i == level() + 1 ? 0x293c52 : 0x142539);
            label("LV " + to_string(i), lx + 14, ly + 15, 17, done ? ice : gold);
            label(rewards[i], lx + 86, ly + 14, 18, white);
            label(done ? "EARNED" : to_string((i - 1) * 1000) + " XP", lx + 430, ly + 17, 14, done ? ice : 0xa7bfd4, 1);
        }
    }
    else
    {
        if (subpage == 1)
        {
            for (int j = 0; j < 4; j++)
            {
                int id = draft.mod[g][j];
                auto &opt = options[j][id];
                float y = 159 + j * 94;
                bool active = editMod == j;
                rect(x, y, 392, 82, active ? 0x263f55 : 0x132337);
                rect(x, y, 5, 82, active ? accent : 0x425268);
                label(categories[j], x + 16, y + 9, 13, accent);
                label(opt.name, x + 16, y + 28, 21, white);
                label(opt.effect, x + 16, y + 56, 14, 0xb3cadb);
                if (active)
                    label("<    >", x + 366, y + 22, 23, white, 1);
            }
        }
        else
            for (int i = 0; i < 4; i++)
            {
                float y = 159 + i * 94;
                auto &w = guns[draft.slots[i]];
                bool on = i == editSlot;
                rect(x, y, 392, 82, on ? 0x263f55 : 0x132337);
                rect(x, y, 5, 82, w.tint);
                label("0" + to_string(i + 1), x + 23, y + 20, 28, w.tint);
                label(w.name, x + 88, y + 9, 23);
                label(roles[draft.slots[i]], x + 89, y + 45, 14, w.tint);
                if (on)
                    label("<    >", x + 366, y + 23, 23, white, 1);
            }
        rect(x + 410, 159, 494, 365, 0x132337);
        for (int k = 0; k < 15; k++)
            rect(x + 435 + k * 31, 159, 1, 365, white, .045);
        for (int k = 0; k < 11; k++)
            rect(x + 410, 181 + k * 31, 494, 1, white, .045);
        label(subpage == 1 ? weapon.name : "0" + to_string(editSlot + 1) + "   /   YOU", x + 428, 175, 15, accent);
        label("0" + to_string(g + 1) + "   /   08", x + 884, 175, 15, white, 1);
        if (subpage == 1)
        {
            float px = H / 720.f;
            glViewport(int((x + 410) * px), int(225 * px), int(494 * px), int(280 * px));
            viewModel(true);
            glViewport(0, 0, W, H);
            ortho();
            int next = int(draft.mod[g][editMod]) + 1;
            const auto &list = options[editMod];
            string hint = next < int(list.size()) && list[next].level > level()
                              ? string("LV ") + to_string(list[next].level) + "   /   " + list[next].name
                              : "1 - 4   SELECT SLOT";
            label(hint, x + 657, 483, 16, gold, .5);
        }
        else
        {
            glEnable(GL_DEPTH_TEST);
            glClear(GL_DEPTH_BUFFER_BIT);
            glMatrixMode(GL_PROJECTION);
            glLoadIdentity();
            glOrtho(0, uiW, 720, 0, -800, 800);
            glMatrixMode(GL_MODELVIEW);
            glLoadIdentity();
            glTranslatef(x + 690, 506, 0);
            glScalef(173, -173, 173);
            glRotatef(123 + sin(displayTime * .68f) * 14, 0, 1, 0);
            Player mannequin;
            mannequin.gun = g;
            operatorModel(mannequin, ice, cloth[draft.fabric], displayTime, true);
            ortho();
        }
    }
    rect(x, 538, 904, 65, 0x17293c);
    if (subpage == 2)
        label("100 XP   ELIMINATION          500 XP   COMPLETE ROUND          250 XP   WIN BONUS", mid, 559, 17, gold,
              .5);
    else
    {
        label(weapon.name, x + 20, 551, 25, accent);
        char stats[128];
        snprintf(stats, sizeof stats, "%d   CAPACITY        %.2f s   RELOAD        %d   DAMAGE x %d",
                 capacity(draft, g), loadTime(draft, g), weapon.damage, weapon.count);
        label(stats, x + 882, 557, 17, white, 1);
    }
    label(subpage == 2   ? "L   SLOTS         G   ATTACHMENTS"
          : subpage == 1 ? "UP / DOWN   ROW       LEFT / RIGHT   CHANGE"
                         : "1-4   SLOT        LEFT / RIGHT   CHANGE GUN",
          x + 10, 627, 17, ice);
    rect(x + 524, 617, 192, 41, ice);
    label("ENTER   SAVE", x + 620, 626, 17, ink, .5);
    rect(x + 730, 617, 174, 41, 0x263f55);
    label("ESC   CANCEL", x + 817, 626, 17, white, .5);
    label(lockedTime > 0 ? "No other unlocked choices here. Press U to see rewards."
          : subpage == 2 ? "XP is saved automatically. Early votes do not earn round bonuses."
          : subpage == 1 ? "Attachments and camo stay with each gun."
                         : "TAB   Swap with next slot        /        Slot 1 starts each match.",
          mid, 669, 15, lockedTime > 0 ? gold : 0xa7bfd4, .5);
}
void draw()
{
    glViewport(0, 0, W, H);
    aspect = float(W) / H;
    uiW = 720 * aspect;
    glClearColor(.05, .08, .16, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (mode == Play || mode == Pause)
    {
        scene();
        hud();
    }
    else
    {
        ortho();
        if (mode == Armory)
            armory();
        else
            menu();
    }
}
bool fullscreen = false;
RECT savedWindow;
LONG_PTR savedStyle;
void confineMouse()
{
    RECT area;
    GetClientRect(window, &area);
    MapWindowPoints(window, nullptr, (POINT *)&area, 2);
    ClipCursor(&area);
}
void toggleFullscreen()
{
    MONITORINFO info = {sizeof(info)};
    if (!GetMonitorInfo(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &info))
        return;
    if (!fullscreen)
    {
        GetWindowRect(window, &savedWindow);
        savedStyle = GetWindowLongPtr(window, GWL_STYLE);
    }
    fullscreen = !fullscreen;
    RECT r = fullscreen ? info.rcMonitor : savedWindow;
    SetWindowLongPtr(window, GWL_STYLE, fullscreen ? ((savedStyle & ~WS_OVERLAPPEDWINDOW) | WS_POPUP) : savedStyle);
    SetWindowPos(window, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    if (!testing && mode == Play && focused)
        confineMouse();
}
void press(int key)
{
    if (key == VK_F11)
    {
        toggleFullscreen();
        return;
    }
    if (mode == Armory)
    {
        if (key == VK_ESCAPE)
        {
            mode = returnTo;
            return;
        }
        if (key == VK_RETURN)
        {
            if (returnTo == Pause)
            {
                int g = me.gun;
                me.reload *= loadTime(draft, g) / loadTime(kit, g);
                for (int j = 0; j < gunCount; j++)
                    me.ammo[j] = min(me.ammo[j], capacity(draft, j));
            }
            kit = draft;
            saved = testing || storeKit();
            if (returnTo == Pause && slotOf(kit, me.gun) == 4)
            {
                me.gun = kit.slots[0];
                me.reload = ads = 0;
            }
            mode = returnTo;
            return;
        }
        if (key == 'L' || key == 'G' || key == 'U')
        {
            subpage = key == 'L' ? 0 : key == 'G' ? 1 : 2;
            lockedTime = 0;
            return;
        }
        if (key == 'F')
            draft.fabric = (draft.fabric + 1) % 4;
        if (subpage == 2)
            return;
        if (key >= '1' && key <= '4')
            editSlot = key - '1';
        int &row = subpage == 1 ? editMod : editSlot;
        if (key == VK_UP || key == 'W')
            row = (row + 3) % 4;
        if (key == VK_DOWN || key == 'S')
            row = (row + 1) % 4;
        int dir = (key == VK_LEFT || key == 'A') ? -1 : (key == VK_RIGHT || key == 'D') ? 1 : 0;
        if (dir)
        {
            int g = draft.slots[editSlot];
            lockedTime = 0;
            if (subpage == 1)
            {
                int &n = draft.mod[g][editMod];
                int count = options[editMod].size(), old = n;
                do
                {
                    n = (n + count + dir) % count;
                } while (options[editMod][n].level > level());
                if (n == old)
                    lockedTime = 2;
            }
            else
            {
                for (int j = 0; j < gunCount; j++)
                {
                    g = (g + gunCount + dir) % gunCount;
                    if (unlocked(g) && slotOf(draft, g) == 4)
                    {
                        draft.slots[editSlot] = g;
                        return;
                    }
                }
                lockedTime = 2;
            }
        }
        if (key == VK_TAB && subpage == 0)
        {
            int next = (editSlot + 1) % 4;
            swap(draft.slots[editSlot], draft.slots[next]);
            editSlot = next;
        }
        return;
    }
    if (key == 'L' && (mode == Lobby || mode == Pause))
    {
        returnTo = mode;
        mode = Armory;
        draft = kit;
        editSlot = subpage = editMod = 0;
        lockedTime = 0;
        return;
    }
    if (key == VK_ESCAPE)
    {
        if (mode == Play)
            mode = Pause;
        else if (mode == Pause)
            mode = Play;
        else
            PostQuitMessage(0);
    }
    else if (key == 'M')
        muted = !muted;
    else if (mode == Pause)
    {
        if (key == 'Q')
            mode = Lobby;
        if (key == 'V')
            ballot();
    }
    else if (key == VK_RETURN)
    {
        if (mode == Lobby)
            start(arena);
        else if (mode == Vote)
            start(winner());
    }
    else if (mode == Lobby && key == VK_TAB)
    {
        pool = 3 - pool;
        arena = pool;
    }
    else if (key >= '1' && key <= (mode == Play ? '4' : '3'))
    {
        int i = key - '1';
        if (mode == Lobby)
            arena = pool + i;
        if (mode == Vote)
            choose(i);
        if (mode == Play && me.gun != kit.slots[i])
        {
            ads = 0;
            settle();
            me.gun = kit.slots[i];
            me.reload = 0;
        }
    }
}
LRESULT CALLBACK events(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    switch (msg)
    {
    case WM_CLOSE:
        PostQuitMessage(0);
        return 0;
    case WM_SIZE:
        W = max(1, int(LOWORD(l)));
        H = max(1, int(HIWORD(l)));
        return 0;
    case WM_SETFOCUS:
        focused = true;
        return 0;
    case WM_KILLFOCUS:
        focused = false;
        fill_n(keys, 256, false);
        if (mode == Play)
            mode = Pause;
        return 0;
    case WM_SYSKEYDOWN:
        if (w == VK_RETURN && (l & (1L << 29)))
        {
            if (!(l & (1L << 30)))
                toggleFullscreen();
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (w < 256)
        {
            if (!keys[w])
                press(w);
            keys[w] = true;
        }
        return 0;
    case WM_KEYUP:
        if (w < 256)
            keys[w] = false;
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
        if (mode == Armory && msg == WM_LBUTTONDOWN)
        {
            float x = short(LOWORD(l)) * 720.f / H - uiW * .5f + 452, y = short(HIWORD(l)) * 720.f / H;
            if (y >= 94 && y < 130 && x >= 21 && x < 510)
                press("LGU"[int((x - 21) / 163)]);
            else if (subpage != 2 && x > 0 && x < 392 && y >= 159 && y < 524)
            {
                (subpage == 1 ? editMod : editSlot) = int((y - 159) / 94);
                if (x > 302)
                    press(x < 345 ? VK_LEFT : VK_RIGHT);
            }
            else if (x > 630 && x < 904 && y > 57 && y < 123)
                press('F');
            else if (y >= 610 && y < 662 && x > 516 && x < 904)
                press(x < 724 ? VK_RETURN : VK_ESCAPE);
            return 0;
        }
        keys[VK_LBUTTON] = msg == WM_LBUTTONDOWN;
        return 0;
    case WM_MOUSEWHEEL:
        if (mode == Armory)
            press(GET_WHEEL_DELTA_WPARAM(w) > 0 ? VK_RIGHT : VK_LEFT);
        return 0;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
        keys[VK_RBUTTON] = msg == WM_RBUTTONDOWN;
        return 0;
    case WM_INPUT: {
        RAWINPUT data{};
        UINT n = sizeof(data);
        if (mode == Play && focused && me.hp > 0 &&
            GetRawInputData((HRAWINPUT)l, RID_INPUT, &data, &n, sizeof(RAWINPUTHEADER)) == n &&
            data.header.dwType == RIM_TYPEMOUSE)
        {
            float s = .0023f / zoom();
            me.yaw += data.data.mouse.lLastX * s;
            pitch = clamp(pitch - data.data.mouse.lLastY * s, -1.38f, 1.38f);
        }
        break;
    }
    }
    return DefWindowProc(h, msg, w, l);
}
void testGame()
{
    testing = true;
    Audio::generate();
    short mixed[Audio::frames * 2];
    for (int j = 0; j < 8; j++)
    {
        Audio::play(j, .7f, -.47f);
        Audio::mix(mixed);
        long long l = 0, r = 0;
        for (int k = 0; k < Audio::frames; k++)
        {
            l += abs(mixed[k * 2]);
            r += abs(mixed[k * 2 + 1]);
        }
        assert(l > r && r > 10000);
        Audio::voices.clear();
    }
    assert(level() == 1 && !unlocked(4));
    press('L');
    press(VK_RIGHT);
    assert(draft.slots[0] == 0);
    press('G');
    press(VK_RIGHT);
    assert(draft.mod[0][0] == 1);
    press(VK_DOWN);
    press(VK_RIGHT);
    assert(draft.mod[0][1] == 0);
    press(VK_ESCAPE);
    grantXP(999);
    assert(level() == 1);
    grantXP(1);
    assert(level() == 2 && unlocked(7));
    grantXP(10000);
    assert(level() == 12 && unlocked(6));
    press('L');
    assert(mode == Armory);
    press(VK_TAB);
    assert(draft.slots[0] == 1 && draft.slots[1] == 0);
    press(VK_ESCAPE);
    assert(mode == Lobby && kit.slots[0] == 0);
    press('L');
    press('F');
    for (int k = 0; k < 4; k++)
    {
        press('1' + k);
        for (int count = 0; count < gunCount && draft.slots[k] != 4 + k; count++)
            press(VK_RIGHT);
        assert(draft.slots[k] == 4 + k);
    }
    press('G');
    press('1');
    for (int i = 0; i < 4; i++)
    {
        press(VK_LEFT);
        press(VK_DOWN);
    }
    press(VK_RETURN);
    assert(valid(kit) && kit.fabric == 1);
    assert(kit.mod[4][3] == 5 && capacity(kit, 4) == 45);
    wchar_t dir[MAX_PATH], path[MAX_PATH];
    if (GetTempPathW(MAX_PATH, dir) && GetTempFileNameW(dir, L"Flx", 0, path))
    {
        bool ok = storeKit(path);
        Kit written = kit;
        kit = Kit{};
        xp = 0;
        restoreKit(path);
        assert(kit.mod == written.mod && level() == 12);
        FILE *old = _wfopen(path, L"w");
        assert(old);
        fprintf(old, "0 1 2 7 2");
        fclose(old);
        restoreKit(path);
        assert(level() == 1 && unlocked(7) && !unlocked(6));
        legacy = 0;
        xp = 11000;
        kit = written;
        DeleteFileW(path);
        assert(ok && kit.fabric == written.fabric && kit.slots == written.slots);
        printf("Loadout file round trip passed.\n");
    }
    start(0);
    assert(me.gun == 4);
    for (int k = 0; k < 4; k++)
    {
        press('1' + k);
        assert(me.gun == k + 4);
        me.cd = 0;
        shoot(0, forward(0));
        assert(me.ammo[k + 4] == capacity(kit, k + 4) - 1);
        assert(rise.speed > 0);
    }
    spawn(0);
    assert(me.gun == 7);
    start(1);
    assert(me.gun == 4);
    press(VK_ESCAPE);
    press('L');
    press(VK_RIGHT);
    press(VK_RETURN);
    assert(mode == Pause && valid(kit));
    kit = {};
    mode = Lobby;
    xp = 0;
    start(0);
    score[0] = limit;
    ballot();
    assert(xp == 750 && roundXP == 750);
    start(0);
    score[1] = limit;
    ballot();
    assert(xp == 1250 && roundXP == 500);
    start(0);
    ballot();
    assert(xp == 1250 && roundXP == 0);
    start(0);
    me.cd = 0;
    shoot(0, forward(0));
    float impulse = rise.speed;
    rise.step(.05f, 18);
    assert(rise.offset > 0);
    for (int j = 0; j < 100; j++)
        rise.step(.01f, 18);
    assert(abs(rise.offset) < .0001f);
    settle();
    kit.mod[0][1] = 1;
    me.cd = 0;
    shoot(0, forward(0));
    assert(rise.speed < impulse);
    kit = {};
    start(0);
    me.p = center(15 * N + 2);
    keys['C'] = true;
    for (int j = 0; j < 20; j++)
        movePlayer(me, {}, .016f);
    assert(me.height() < 1.3f && me.eyeHeight() < 1 && me.slide == 0);
    keys['C'] = false;
    keys[VK_SHIFT] = true;
    for (int j = 0; j < 20; j++)
        movePlayer(me, {1, 0, 0}, .016f);
    assert(me.run == 1);
    keys[VK_CONTROL] = true;
    movePlayer(me, {1, 0, 0}, .016f);
    assert(me.slide > 0);
    float x0 = me.p.x;
    for (int j = 0; j < 50; j++)
        movePlayer(me, {}, .016f);
    assert(me.slide <= 0 && me.p.x > x0 + 4 && me.crouch == 1 && me.run == 0);
    keys[VK_SHIFT] = keys[VK_CONTROL] = false;
    start(0);
    me.p = center(15 * N + 1);
    for (int j = 4; j < 8; j++)
        b[j].hp = 0;
    me.gun = 2;
    me.cd = 0;
    b[4].p = center(13 * N + 1);
    b[4].hp = 100;
    b[4].shield = 0;
    b[4].crouch = 1;
    shoot(0, forward(0));
    assert(b[4].hp == 100);
    me.crouch = 1;
    me.cd = 0;
    shoot(0, forward(0));
    assert(b[4].hp <= 0);
    start(0);
    press('4');
    assert(me.gun == 3);
    keys[VK_RBUTTON] = true;
    for (int k = 0; k < 20; k++)
        update(.016f);
    assert(ads == 1);
    keys[VK_RBUTTON] = false;
    for (int k = 0; k < 15; k++)
        update(.016f);
    assert(ads == 0);
    me.p = center(15 * N + 1);
    for (int j = 4; j < 8; j++)
        b[j].hp = 0;
    for (int count = 1; count <= 7; count++)
    {
        b[4].p = center(14 * N + 1);
        b[4].shield = 0;
        b[4].hp = 100;
        me.cd = 0;
        if (count == 5)
            me.hp = 25;
        shoot(0, forward(0));
        assert(me.streak == count);
        if (count == 3)
            assert(scan == 12);
        if (count == 5)
            assert(me.hp == 100);
        if (count == 7)
            assert(boost == 20);
    }
    assert(me.ammo[3] == 1 && roundXP == 700);
    start(0);
    assert(me.streak == 0 && boost == 0 && scan == 0);
    me.p = center(15 * N + 1);
    me.cd = 0;
    for (int i = 4; i < 8; i++)
        b[i].hp = 0;
    b[4].p = center(13 * N + 1);
    b[4].hp = 100;
    b[4].shield = 0;
    press('3');
    shoot(0, forward(0));
    assert(score[0] == 1 && me.kills == 1 && me.ammo[2] == 4);
    keys['R'] = true;
    update(.01f);
    keys['R'] = false;
    for (int j = 0; j < 120; j++)
        update(.01667f);
    assert(me.ammo[2] == 5);
    press(VK_ESCAPE);
    assert(mode == Pause);
    press('V');
    assert(mode == Vote);
    votes[0] = 3;
    votes[1] = 3;
    votes[2] = 1;
    choose(1);
    assert(winner() == 4);
    choose(2);
    assert(winner() != 5);
    for (int m = 0; m < 6; m++)
    {
        for (auto &row : maps[m].rows)
            assert(row.size() == N);
        for (int r = 0; r < 5; r++)
        {
            start(m);
            for (int k = 0; k < 36000 && mode == Play; k++)
                update(1.f / 60);
            printf("map %d: %d - %d, %.1f seconds\n", m, score[0], score[1], matchTime);
            assert(mode == Vote && max(score[0], score[1]) == 45 && pool == 3 - m / 3 * 3);
            for (auto &a : b)
                assert(clearAt(a.p));
            choose(0);
            choose(1);
            choose(2);
            assert(votes[0] + votes[1] + votes[2] == 8);
            update(13);
            assert(mode == Play && arena / 3 != m / 3);
        }
    }
}
int main(int argc, char **argv)
{
    if (argc > 1 && string(argv[1]) == "--test")
    {
        testGame();
        return 0;
    }
    testing = argc > 1 && string(argv[1]) == "--preview";
    SetProcessDPIAware();
    HINSTANCE app = GetModuleHandle(nullptr);
    WNDCLASSA wc = {};
    wc.style = CS_OWNDC;
    wc.hInstance = app;
    wc.lpfnWndProc = events;
    wc.lpszClassName = "FluxArena";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);
    if (!testing)
    {
        W = min(1440, min(GetSystemMetrics(SM_CXSCREEN) - 60, (GetSystemMetrics(SM_CYSCREEN) - 125) * 16 / 9));
        H = W * 9 / 16;
    }
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = {0, 0, W, H};
    AdjustWindowRect(&r, style, FALSE);
    window = CreateWindowA(wc.lpszClassName, "FLUX / ARENA", style, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left,
                           r.bottom - r.top, nullptr, nullptr, app, nullptr);
    if (!window)
        return 1;
    dc = GetDC(window);
    PIXELFORMATDESCRIPTOR pf = {};
    pf.nSize = sizeof(pf);
    pf.nVersion = 1;
    pf.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pf.cColorBits = 24;
    pf.cDepthBits = 24;
    int fmt = ChoosePixelFormat(dc, &pf);
    SetPixelFormat(dc, fmt, &pf);
    auto context = wglCreateContext(dc);
    if (!context || !wglMakeCurrent(dc, context))
    {
        if (!testing)
            MessageBoxA(window, "OpenGL initialization failed", "Flux", MB_OK);
        return 2;
    }
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    materials();
    makePaint();
    fontInit();
    Audio::generate();
    if (testing)
    {
        int oldW = W, oldH = H;
        press(VK_F11);
        MONITORINFO screen = {sizeof(screen)};
        if (!GetMonitorInfo(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &screen) || !fullscreen ||
            W != screen.rcMonitor.right - screen.rcMonitor.left || H != screen.rcMonitor.bottom - screen.rcMonitor.top)
            return 5;
        draw();
        press(VK_F11);
        if (fullscreen || W != oldW || H != oldH)
            return 6;
        for (int m = -1; m < 21; m++)
        {
            if (m >= 0)
            {
                start(m % 6);
                keys['W'] = true;
                for (int i = 0; i < 300; i++)
                    update(1.f / 60);
                keys['W'] = false;
                me.gun = m < 8 ? m % 4 : m % 8;
                me.hp = 100;
                ads = m < 4 ? 1 : 0;
                if (m >= 4)
                {
                    me.p = center(15 * N + 8);
                    me.yaw = -.42f;
                    pitch = -.05f;
                }
                for (int j = 4; j < 8 && m < 4; j++)
                    if (visible(me.p, b[j].p))
                    {
                        V d = b[j].p - me.p;
                        me.yaw = atan2(d.x, -d.z) + .08f;
                        break;
                    }
            }
            if (m >= 12 && m <= 15)
                kit.slots = {4, 5, 6, 7};
            if (m == 16)
                kit = Kit{};
            if (m == 8)
            {
                mode = Lobby;
                press('L');
            }
            if (m == 9)
            {
                me.gun = 0;
                me.run = 1;
                me.stride = 2.4f;
            }
            if (m == 10)
            {
                me.gun = 0;
                me.reload = .72f;
            }
            if (m == 11)
            {
                me.p = center(15 * N + 8);
                me.yaw = 0;
                b[4].hp = 100;
                b[4].p = me.p + V{0, 0, -2.55};
                b[4].yaw = pi - .38f;
            }
            if (m == 16)
            {
                xp = 2100;
                mode = Lobby;
                press('L');
                press(VK_LEFT);
                press('F');
            }
            if (m == 17)
            {
                mode = Lobby;
                press('L');
                press('U');
            }
            if (m == 18 || m == 19)
            {
                xp = m == 18 ? 11000 : 0;
                mode = Lobby;
                press('L');
                press('G');
                for (int j = 0; j < 4; j++)
                {
                    press(VK_LEFT);
                    press(VK_DOWN);
                }
                lockedTime = 0;
            }
            if (m == 20)
            {
                xp = 11000;
                me.gun = 0;
                kit.mod[0] = {2, 1, 2, 2};
            }
            draw();
            glFinish();
            vector<unsigned char> img(W * H * 3);
            glReadPixels(0, 0, W, H, GL_RGB, GL_UNSIGNED_BYTE, img.data());
            if (glGetError() != GL_NO_ERROR)
                return 3;
            FILE *f = fopen(("frame" + to_string(m) + ".ppm").c_str(), "wb");
            if (!f)
                return 4;
            fprintf(f, "P6\n%d %d\n255\n", W, H);
            for (int j = H - 1; j >= 0; j--)
                fwrite(img.data() + j * W * 3, 1, W * 3, f);
            fclose(f);
        }
        return 0;
    }
    Audio::open();
    restoreKit();
    rng.seed(GetTickCount());
    ShowWindow(window, SW_SHOW);
    RAWINPUTDEVICE device = {1, 2, 0, window};
    RegisterRawInputDevices(&device, 1, sizeof(device));
    LARGE_INTEGER freq, then, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&then);
    bool captured = false;
    for (;;)
    {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                ClipCursor(nullptr);
                if (captured)
                    ShowCursor(TRUE);
                Audio::close();
                return 0;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        bool capture = focused && mode == Play;
        if (capture != captured)
        {
            captured = capture;
            if (capture)
            {
                confineMouse();
                ShowCursor(FALSE);
            }
            else
            {
                ClipCursor(nullptr);
                ShowCursor(TRUE);
            }
        }
        QueryPerformanceCounter(&now);
        float dt = min(.1f, float(now.QuadPart - then.QuadPart) / freq.QuadPart);
        then = now;
        displayTime += dt;
        lockedTime -= dt;
        if (!focused)
        {
            Sleep(32);
            continue;
        }
        while (dt > 0)
        {
            float step = min(dt, .01667f);
            update(step);
            dt -= step;
        }
        Audio::pump();
        draw();
        SwapBuffers(dc);
        Sleep(mode == Play ? 1 : 16);
    }
}
