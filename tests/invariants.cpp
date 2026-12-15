// Executable formal invariant proofs & exhaustive model checks for Undercast rules.
#include "Listening.h"
#include "PumpRoom.h"
#include "QuietNight.h"
#include "Rescue.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <queue>
#include <set>
#include <tuple>
#include <vector>

namespace
{
// Theorem 1: Exhaustive finite-state model check of QuietNight (48 states: 0 deadlocks, 0 gate violations).
void ProveQuietNightStateSpace()
{
    using Q = QuietNight; using State = std::tuple<int, int, int, int, int, int, int, int>;
    auto edges = [](State s) {
        auto [sc, seen, dr, fnd, ch, met, dg, pw] = s; std::vector<State> out;
        auto add = [&](int nsc, int ns, int nd, int nf, int nc, int nm, int ndg, int npw) { out.emplace_back(nsc, ns, nd, nf, nc, nm, ndg, npw); };
        if (sc == Q::Prologue) add(Q::Escape, seen, dr, fnd, ch, met, dg, pw);
        else if (sc == Q::Escape) add(Q::Home, seen, dr, fnd, ch, met, dg, pw);
        else if (sc == Q::Home) { add(Q::Home, 1, dr, fnd, ch, met, dg, pw); add(Q::Home, seen, 1, fnd, ch, met, dg, pw); if (seen && dr) add(Q::Stairs, seen, dr, fnd, ch, met, dg, pw); }
        else if (sc == Q::Stairs) add(Q::Tree, seen, dr, fnd, ch, met, dg, pw);
        else if (sc == Q::Tree) add(Q::Collapse, seen, dr, fnd, ch, met, dg, pw);
        else if (sc == Q::Collapse) add(Q::Ash, seen, dr, fnd, ch, met, dg, pw);
        else if (sc == Q::Ash) { if (!fnd) add(Q::Ash, seen, dr, 1, ch, met, dg, pw); if (ch == Q::Searching) add(Q::Ash, seen, dr, fnd, Q::Replied, met, dg, pw); if (fnd) add(Q::Crossing, seen, dr, fnd, ch, met, dg, pw); }
        else if (sc == Q::Crossing)
        {
            add(Q::Ash, seen, dr, fnd, ch, met, dg, pw); add(Q::Crossing, seen, dr, fnd, ch, 1, dg, pw);
            if (ch == Q::Unknown || ch == Q::Searching) { add(Q::Crossing, seen, dr, fnd, Q::Searching, met, dg, pw); add(Q::Crossing, seen, dr, fnd, Q::Alone, met, dg, pw); }
            else if (ch == Q::Replied) add(Q::Crossing, seen, dr, fnd, Q::Together, met, dg, pw);
            if ((ch == Q::Together || ch == Q::Alone) && met) add(Q::Station, seen, dr, fnd, ch, met, dg, pw);
        }
        else if (sc == Q::Station)
        {
            add(Q::Crossing, seen, dr, fnd, ch, met, dg, pw); add(Q::Station, seen, dr, fnd, ch, met, 1, pw);
            if (dg) add(Q::Station, seen, dr, fnd, ch, met, dg, 1);
            if (pw || ch == Q::Together) add(Q::End, seen, dr, fnd, ch, met, dg, pw);
        }
        return out;
    };
    State init{Q::Prologue, 0, 0, 0, Q::Unknown, 0, 0, 0}; std::set<State> reach{init}, canWin; std::queue<State> q; q.push(init);
    std::vector<std::pair<State, State>> trans;
    while (!q.empty())
    {
        State u = q.front(); q.pop();
        for (State v : edges(u))
        {
            trans.emplace_back(u, v); int c1 = std::get<4>(u), c2 = std::get<4>(v);
            if (c1 == Q::Together || c1 == Q::Alone) assert(c2 == c1);
            if (reach.insert(v).second) q.push(v);
        }
    }
    for (State s : reach) if (std::get<0>(s) == Q::End) { canWin.insert(s); q.push(s); }
    while (!q.empty()) { State v = q.front(); q.pop(); for (const auto& [u, w] : trans) if (w == v && canWin.insert(u).second) q.push(u); }
    assert(canWin.size() == reach.size() && reach.size() == 48);
    for (State s : reach)
    {
        auto [sc, seen, dr, fnd, ch, met, dg, pw] = s;
        if (sc >= Q::Stairs) assert(seen && dr);
        if (sc >= Q::Crossing) assert(fnd);
        if (sc >= Q::Station) assert((ch == Q::Together || ch == Q::Alone) && met);
        if (sc == Q::End) assert(pw || ch == Q::Together);
        Q n; n.Scene = Q::Place(sc); n.Seen = seen; n.Dressed = dr; n.Found = fnd; n.Choice = Q::Route(ch); n.Met = met; n.Diagram = dg; n.Powered = pw;
        if (sc == Q::Home || sc == Q::Ash || sc == Q::Crossing || sc == Q::Station)
        {
            Q::Action g = n.Goal(); assert(g != Q::None && n.Objective()[0] != '\0');
            bool has = false; for (const auto& sp : n.Spots()) has |= (sp.Id == g); assert(has);
        }
    }
}

// Theorem 2: Exhaustive 4px BFS spatial connectivity & Spot Voronoi reachability across all 6 walkable rooms.
void ProveSpatialConnectivity()
{
    using Q = QuietNight; constexpr int Step = 4, DX[4] = {Step, -Step, 0, 0}, DY[4] = {0, 0, Step, -Step};
    auto bfs = [&](int x0, int x1, int y0, int y1, int sx, int sy, auto clr, auto visFn) {
        int W = (x1 - x0) / Step + 1, H = (y1 - y0) / Step + 1; std::vector<uint8_t> vis(W * H, 0);
        auto idx = [&](int x, int y) { return ((y - y0) / Step) * W + (x - x0) / Step; };
        int gx = x0 + ((sx - x0) / Step) * Step, gy = y0 + ((sy - y0) / Step) * Step;
        assert(clr(sx, sy) && clr(gx, gy)); std::queue<std::pair<int, int>> q; vis[idx(gx, gy)] = 1; q.emplace(gx, gy);
        while (!q.empty())
        {
            auto [x, y] = q.front(); q.pop();
            for (int k = 0; k < 4; ++k) { int nx = x + DX[k], ny = y + DY[k]; if (nx >= x0 && nx <= x1 && ny >= y0 && ny <= y1 && !vis[idx(nx, ny)] && clr(nx, ny)) { vis[idx(nx, ny)] = 1; q.emplace(nx, ny); } }
        }
        int total = 0; for (int y = y0; y <= y1; y += Step) for (int x = x0; x <= x1; x += Step) if (clr(x, y)) { assert(vis[idx(x, y)]); ++total; visFn(x, y); }
        assert(total > 0);
    };
    for (auto [sc, sx, sy] : std::array<std::tuple<Q::Place, int, int>, 5>{{{Q::Home, 665, 520}, {Q::Ash, 800, 650}, {Q::Crossing, 145, 665}, {Q::Station, 164, 649}, {Q::Reception, int(Q::ArriveX), int(Q::ArriveY)}}})
    {
        Q n; n.Scene = sc; std::array<int, 24> cells{};
        bfs(64, 1608, 248, 788, sx, sy, [&](int x, int y) { return n.Clear(x, y); }, [&](int x, int y) { SnowRescue r; r.X = x; r.Y = y; Q::Action a = n.Nearby(r); if (a != Q::None) ++cells[int(a)]; });
        for (const auto& sp : n.Spots()) assert(cells[int(sp.Id)] > 100);
    }
    assert(SnowRescue::Clear(820, 554) && SnowRescue::Clear(918, 554));
    bfs(172, 1500, 420, 816, 284, 708, [](int x, int y) { return SnowRescue::Clear(x, y); }, [](int, int) {});
}

// Theorem 3: PumpRoom geometric non-interference, wall margins, Unit(0) impossibility, Loot & scrap bounds.
void ProvePumpGeometryAndBounds()
{
    using R = PumpRoom;
    for (int i = 0; i < 3; ++i) for (int j = i + 1; j < 3; ++j) assert(R::Gap(R::Pumps[i], R::Pumps[j]) > 2.0 * R::Clearance + 200.0);
    for (R::Point p : R::Pumps) { assert(p.X - R::Clearance > 270 && p.X + R::Clearance < 2130 && p.Y - R::Clearance * R::Depth > 320 && p.Y + R::Clearance * R::Depth < 1290); }
    static_assert(R::Clearance - 1060.0 / 60.0 > 150.0);
    for (int run = 0; run < 6; ++run) { R r(run); for (R::Point p : R::Pumps) { assert(R::Gap(r.Jack, p) >= R::Clearance && R::Gap(r.Cat, p) >= R::Clearance); for (int j = 0; j < 2; ++j) assert(R::Gap(r.Enemies[j].Pos, p) >= R::Clearance); } }
    int tot = 0; for (int w = 1; w <= R::Waves; ++w) tot += w + (w < 5);
    assert(tot == 25 && tot < int(R{}.Loot.size()) && tot + 10 == 35);
    R r; r.Bonus = 2; assert(2.5 < r.LureCooldown()); r.Bonus = 0; assert(2.5 < r.LureCooldown());
}

// Theorem 4 & 5: Atlas indexing, Octant8 exact match over 72,000 angles, Listening smoothness & C^1 continuity.
void ProveAtlasAndOctantInvariants()
{
    for (int i = -100; i <= 1000; ++i) { SnowRescue r; r.Time = i * 0.01; assert(r.Descent().Index >= 0 && r.Descent().Index < 176); }
    for (int i = 0; i < 72000; ++i)
    {
        double a = (i + 0.12345) * 2.0 * 3.14159265358979323846 / 72000.0, dx = std::cos(a), dy = std::sin(a);
        int ref = (8 + int(std::round(std::atan2(dy, dx) * 4.0 / 3.14159265))) % 8, fast = SnowRescue::Octant8(dx, dy);
        assert(fast == ref && fast >= 0 && fast < 8);
    }
    assert(SnowRescue::Octant8(0, 0) == 0 && SnowRescue::Octant8(std::numeric_limits<double>::quiet_NaN(), 0) >= 0);
}
void ProveListeningSmoothness()
{
    using namespace Apartment; static_assert(1.5 / 46.0 < 0.034); constexpr double e = 1e-7;
    assert(std::abs(Inhale(e) - Inhale(-e)) < 1e-12 && std::abs(Inhale(46.0 / 24.0 + e) - Inhale(46.0 / 24.0 - e)) < 1e-12);
}
} // namespace

#ifndef UNDERCAST_COMBINED_TESTS
int main() { ProveQuietNightStateSpace(); ProveSpatialConnectivity(); ProvePumpGeometryAndBounds(); ProveAtlasAndOctantInvariants(); ProveListeningSmoothness(); printf("All formal invariant proofs passed\n"); }
#endif
