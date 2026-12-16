// Property-based regression suite covering bugs fixed across FLO-5155..FLO-5181
// plus counterexamples discovered during formal invariant auditing (docs/invariants.md).
#include "Listening.h"
#include "NightExercise.h"
#include "PumpExercise.h"
#include "Rescue.h"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

namespace
{
struct Rng
{
    uint64_t S = 0x9e3779b97f4a7c15ULL;
    uint64_t Next() { uint64_t Z = (S += 0x9e3779b97f4a7c15ULL); Z = (Z ^ (Z >> 30)) * 0xbf58476d1ce4e5b9ULL; Z = (Z ^ (Z >> 27)) * 0x94d049bb133111ebULL; return Z ^ (Z >> 31); }
    double U(double Lo, double Hi) { return Lo + (Hi - Lo) * (double(Next() >> 11) * (1.0 / 9007199254740992.0)); }
    bool Coin(double P = 0.5) { return U(0, 1) < P; }
    int Int(int Lo, int Hi) { return Lo + int(Next() % uint64_t(Hi - Lo + 1)); }
};

// FLO-5155 + CE1: Rescue reach threshold, one-shot idempotence, reset, NaN/negative/Inf rejection.
void PropRescue()
{
    Rng rng{101}; Rescue r;
    const double sp[] = {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity(), -1e-4, -100, 0, Rescue::Reach, Rescue::Reach + 1e-9, Rescue::Reach - 1e-9};
    for (int i = 0; i < 10000; ++i)
    {
        if (rng.Coin(0.15)) { r.Reset(); assert(!r.Complete()); continue; }
        double d = rng.Coin(0.25) ? sp[rng.Int(0, 8)] : rng.U(-50, 400);
        bool was = r.Complete(), ok = r.Try(d), exp = !was && std::isfinite(d) && d >= 0 && d <= Rescue::Reach;
        assert(ok == exp && r.Complete() == (was || exp));
    }
}

// FLO-5165 / FLO-5170 + CE2: Breathing smoothness/bounds/periodicity (incl. negative t) and Listen ordering.
void PropListening()
{
    using namespace Apartment;
    Rng rng{202}; constexpr double P = 112.0 / 24.0;
    for (int i = 0; i < 10000; ++i)
    {
        double t = rng.U(-1000, 1000), v = Inhale(t);
        assert(std::isfinite(v) && v >= 0 && v <= 1 && std::abs(v - Inhale(t + P)) < 1e-9 && std::abs(v - Inhale(t - P)) < 1e-9);
        auto p = Listen(t), q = Listen(t + 19);
        assert(std::isfinite(p.Ear) && p.Ear >= 0 && p.Ear <= 1.28 + 1e-9 && p.Head >= 0 && p.Head <= 1);
        assert(p.Lid >= 0 && p.Lid <= 1 && std::abs(p.Breath) <= 1 && p.Gaze >= -1e-9);
        assert(std::abs(p.Ear - q.Ear) < 1e-9 && std::abs(p.Head - q.Head) < 1e-9 && std::abs(p.Lid - q.Lid) < 1e-9 && std::abs(p.Gaze - q.Gaze) < 1e-9);
    }
    for (int i = 0; i < 1000; ++i)
    {
        double f = rng.U(0, 111), d = Inhale((f + 1) / 24) - Inhale(f / 24);
        assert(std::abs(d) < 0.034 && (f + 1 > 46 || d > 0) && (f < 46 || d < 0));
    }
    for (int k = -5; k <= 5; ++k)
    {
        double b = k * 19.0;
        assert(Listen(b + 4.18).Ear > 0.9 && Listen(b + 4.18).Head == 0 && Listen(b + 4.62).Lid > 0.95 && Listen(b + 4.62).Head == 0 && Listen(b + 6).Head > 0.95);
    }
}

// FLO-5176 + CE10: Quantized stair descent, obstacle sliding, reach/coax gating, absorbing Safe, bad Dt safety.
void PropSnowRescue()
{
    Rng rng{303}; using Beat = SnowRescue::Beat;
    for (int ep = 0; ep < 200; ++ep)
    {
        SnowRescue r; int prev = r.EntryFrame();
        while (r.Opening)
        {
            r.Advance(rng.U(0.004, 0.08), 0, 0, rng.Coin(0.2), rng.Coin(0.2));
            int cur = r.EntryFrame(); auto pose = r.Descent();
            assert(cur >= prev && cur <= 128 && pose.Index >= 0 && pose.Index < 176);
            prev = cur;
        }
        assert(r.Distance == 0 && r.Stage == Beat::Search && r.Descent().X == r.X && r.Descent().Y == r.Y);
    }
    for (int ep = 0; ep < 200; ++ep)
    {
        SnowRescue r; r.Opening = false;
        for (int s = 0; s < 200; ++s)
        {
            auto b = r;
            double dt = rng.Coin(0.01) ? std::numeric_limits<double>::quiet_NaN() : (rng.Coin(0.05) ? rng.U(-1, 0) : rng.U(0.005, 0.08));
            double rx = rng.Coin(0.01) ? std::numeric_limits<double>::quiet_NaN() : rng.U(-1.5, 1.5);
            r.Advance(dt, rx, rng.U(-1.5, 1.5), rng.Coin(0.15), rng.Coin(0.15));
            assert(std::isfinite(r.X) && std::isfinite(r.Y) && r.X >= 170 && r.X <= 1500 && r.Y >= 420 && r.Y <= 818);
            assert(SnowRescue::Clear(r.X, r.Y) && r.Facing >= 0 && r.Facing < 8 && r.Distance >= b.Distance);
            if (!(dt > 0) || !std::isfinite(dt))
                assert(r.X == b.X && r.Y == b.Y && r.Time == b.Time && r.Distance == b.Distance && r.Stage == b.Stage && r.Facing == b.Facing);
            if (b.Stage == Beat::Safe) assert(r.Stage == Beat::Safe);
            if (b.Stage == Beat::Search && r.Stage == Beat::Calling) assert(!b.Called);
        }
    }
}

// FLO-5179 / FLO-5180 + CE7 / CE9: Story gates, ShowRuins, BenchCatBehind, Echo/Balance, Retry, no tunneling, jittered routes.
void PropQuietNight()
{
    Rng rng{404}; using Q = QuietNight;
    for (int ep = 0; ep < 50; ++ep) // FLO-5180
    {
        Q n; SnowRescue r; n.Go(r, Q::Collapse, 820, 554); bool saw = false;
        while (n.Scene == Q::Collapse)
        {
            n.Advance(r, rng.U(0.01, 0.08), {});
            if (n.Scene == Q::Collapse) assert(n.ShowRuins() == (n.Time >= 11.4) && !n.BenchCatBehind(r.Y));
            if (saw) assert(n.ShowRuins());
            saw |= n.ShowRuins();
        }
        assert(n.Scene == Q::Ash && n.ShowRuins());
        n.Advance(r, 0.05, {0, 0, true}); r.X = Q::BenchX; r.Y = 690;
        while (n.Nearby(r) != Q::Bench) { n.Advance(r, rng.U(0.01, 0.08), {0, -1}); assert(n.BenchCatBehind(r.Y)); }
        while (n.Still < 1.25) n.Advance(r, rng.U(0.01, 0.08), {});
        n.Advance(r, 0.02, {0, 0, true});
        assert(n.Found && n.Reunion > Q::LeapSeconds / 2 && n.BenchCatBehind(r.Y));
        while (n.Reunion > 0) { n.Advance(r, rng.U(0.005, 0.03), {}); assert(n.BenchCatBehind(r.Y) == (n.Reunion > Q::LeapSeconds / 2)); }
        assert(n.Carry() && !n.BenchCatBehind(r.Y));
    }
    for (int i = 0; i < 100; ++i) // CE9: no tunneling from the gate through the bench.
    {
        Q n; SnowRescue r; n.Go(r, Q::Ash, Q::GateX, rng.U(250, 305));
        n.Advance(r, 0.02, {0, 0, true}); n.Advance(r, rng.U(0.5, 5.0), {1, 0});
        assert(r.X <= 1417 && n.Clear(r.X, r.Y));
    }
    for (int i = 0; i < 50; ++i) // CE7: Echo replay & solve under large Dt
    {
        Q n; SnowRescue r; n.Found = true; n.Choice = Q::Searching; n.Go(r, Q::Ash, 545, 400);
        n.Advance(r, 0.02, {0, 0, true}); n.Advance(r, rng.U(2.8, 4.0), {});
        assert(n.Screen == Q::Echo && n.Note() >= 4);
        bool w = !Q::Pattern[0]; n.Advance(r, 0.05, {0, 0, w, !w});
        assert(n.Misses == 1 && n.EchoIndex == 0 && n.PuzzleTime < 0);
        n.Advance(r, 3.6, {});
        for (int k = 0; k < 4; ++k) { bool u = Q::Pattern[k] != 0; n.Advance(r, 0.05, {0, 0, u, !u}); }
        assert(n.Choice == Q::Replied && n.Screen == Q::Walk);
    }
    for (int a = 0; a < 4; ++a) for (int b = 0; b < 4; ++b) for (int c = 0; c < 4; ++c) // Balance 64-state
    {
        Q n; SnowRescue r; n.Screen = Q::Balance; n.Wheels = {a, b, c}; n.Advance(r, 0.05, {});
        bool ok = (a == 2 && b == 1 && c == 3); assert(n.Powered == ok && (n.Screen == Q::Walk) == ok);
    }
    for (int ep = 0; ep < 20; ++ep) for (bool help : {true, false}) // Jittered chapter routes
    {
        Q n; SnowRescue r; NightExercise ex{help, !help};
        for (double t = 0; t < 260 && n.Scene != Q::End;)
        {
            double dt = rng.U(1.0 / 120.0, 0.08); n.Advance(r, dt, ex.Next(n, r, dt)); t += dt;
            if (n.Scene >= Q::Stairs) assert(n.Seen && n.Dressed);
            if (n.Scene >= Q::Crossing) assert(n.Found);
            if (n.Scene >= Q::Station) assert((n.Choice == Q::Together || n.Choice == Q::Alone) && n.Met);
            if (n.Scene == Q::Home || n.Scene == Q::Ash || n.Scene == Q::Crossing || n.Scene == Q::Station) assert(n.Clear(r.X, r.Y));
        }
        assert(n.Scene == Q::End && n.Choice == (help ? Q::Together : Q::Alone) && n.Powered != help && n.Tester == help);
    }
    // Invalid Dt (<= 0, NaN, +/-Inf) is a strict no-op in QuietNight.
    for (double badDt : {0.0, -0.5, std::numeric_limits<double>::quiet_NaN(),
                         std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity()})
    {
        Q n; SnowRescue r; n.Go(r, Q::Home, 665, 520);
        Q nb = n; SnowRescue rb = r;
        n.Advance(r, badDt, {1, 1, true, true, false});
        assert(n.Scene == nb.Scene && n.Time == nb.Time && r.X == rb.X && r.Y == rb.Y && r.Distance == rb.Distance && r.Time == rb.Time);
    }
    for (int i = 0; i < 100; ++i) // Retry checkpoint durability
    {
        Q n; SnowRescue r;
        n.Seen = rng.Coin(); n.Dressed = rng.Coin(); n.Tester = rng.Coin(); n.Found = rng.Coin();
        n.Met = rng.Coin(); n.Diagram = rng.Coin(); n.Powered = rng.Coin();
        n.Choice = Q::Route(rng.Int(0, 4)); n.Scene = Q::Place(rng.Int(int(Q::Home), int(Q::Station)));
        n.Screen = Q::Mode(rng.Int(0, 3)); n.Say(Q::Jack,NightCast::Wake); Q snap = n;
        n.Advance(r, 0.05, {0, 0, false, false, true});
        assert(n.Screen == Q::Walk && n.Seen == snap.Seen && n.Dressed == snap.Dressed && n.Tester == snap.Tester);
        assert(n.Found == snap.Found && n.Met == snap.Met && n.Diagram == snap.Diagram && n.Powered == snap.Powered && n.Choice == snap.Choice);
    }
}

// FLO-5181 + CE4 / CE5 / CE6: Clearance, full-duration Dodge i-frames, no zero-length Maw charge, fuzz & jittered wins.
void PropPumpRoom()
{
    Rng rng{505}; using R = PumpRoom;
    for (int i = 0; i < 500; ++i) // CE4: full-duration Dodge i-frames
    {
        R room; room.Enemies[0].HP = 0; room.Jack = {270, 320}; auto& cap = room.Enemies[1];
        cap.Pos = {500, 320}; cap.Action = R::Warn; cap.Target = room.Jack; cap.Timer = rng.U(0.001, 0.26);
        double dt = rng.U(1.0 / 120.0, 0.08), el = dt; room.Advance(dt, {-1, -1, false, true});
        while (el < 0.28 && cap.Action == R::Warn) { double s = rng.U(1.0 / 120.0, 0.05); room.Advance(s, {-1, -1}); el += s; }
        assert(room.Health == R::MaxHealth);
    }
    for (int i = 0; i < 100; ++i) // CE5 / CE6: no zero-length Maw charge
    {
        R room; auto& maw = room.Enemies[0];
        if (i % 2 == 0) maw.Pos = room.Jack;
        else
        {
            double a = rng.U(0, 6.2831853);
            maw.Pos = R::Offset(R::Pumps[i % 3], {std::cos(a), std::sin(a)}, R::Clearance - 1e-9);
            room.Jack = R::Offset(maw.Pos, {-std::cos(a) * 0.1 - std::sin(a), -std::sin(a) * 0.1 + std::cos(a)}, 180);
        }
        maw.Timer = 0; room.Advance(1.0 / 60.0, {});
        if (maw.Action == R::Warn) assert(R::Gap(maw.Pos, maw.Target) > 1.0);
    }
    for (int ep = 0; ep < 100; ++ep) // Combat fuzzing (100 x 400 steps)
    {
        R room(ep);
        for (int s = 0; s < 400; ++s)
        {
            double dt = rng.Coin(0.005) ? std::numeric_limits<double>::quiet_NaN() : (rng.Coin(0.03) ? rng.U(-0.5, 0) : rng.U(0.005, 0.08));
            R::Input in{rng.Coin(0.005) ? std::numeric_limits<double>::quiet_NaN() : rng.U(-1.5, 1.5),
                rng.U(-1.5, 1.5), rng.Coin(0.35), rng.Coin(0.1), rng.Coin(0.1), rng.Coin(0.05), false};
            auto ps = room.State; int php = room.Health; double phurt = room.Hurt;
            double px = room.Jack.X, py = room.Jack.Y, pt = room.Time, pd = room.Distance;
            room.Advance(dt, in);
            if (!(dt > 0) || !std::isfinite(dt))
                assert(room.Jack.X == px && room.Jack.Y == py && room.Time == pt && room.Distance == pd && room.Health == php && room.State == ps);
            assert(room.Jack.X >= 270 && room.Jack.X <= 2130 && room.Jack.Y >= 320 && room.Jack.Y <= 1290);
            assert(room.Cat.X >= 270 && room.Cat.X <= 2130 && room.Cat.Y >= 320 && room.Cat.Y <= 1290);
            for (R::Point p : R::Pumps)
            {
                assert(R::Gap(room.Jack, p) >= R::Clearance - 1e-5 && R::Gap(room.Cat, p) >= R::Clearance - 1e-5);
                for (const auto& e : room.Enemies) if (e.HP) assert(R::Gap(e.Pos, p) >= R::Clearance - 1e-5);
            }
            assert(room.Health >= 0 && room.Health <= R::MaxHealth && (room.Health == 0) == (room.State == R::Lost));
            assert(room.Wave >= 1 && room.Wave <= R::Waves && room.Facing >= 0 && room.Facing < 8 && room.CatFacing >= 0 && room.CatFacing < 8);
            int dist = 0; for (const auto& e : room.Enemies) { assert(e.Facing >= 0 && e.Facing < 8); dist += (e.HP > 0 && e.Distracted); }
            assert(dist <= 1);
            if (phurt > 0.08 && dt > 0 && dt <= 0.08) assert(room.Health >= php);
            if (ps != R::Playing) assert(room.State == ps);
        }
    }
    for (int ep = 0; ep < 8; ++ep) // Jittered Sump wins + single-use chest
    {
        R room; PumpExercise route;
        for (double t = 0; t < 320 && room.State != R::Won;) { double dt = rng.U(1.0 / 120.0, 0.08); room.Advance(dt, route.Next(room, dt)); t += dt; }
        assert(room.State == R::Won && room.Scrap == 35 && room.Wave == R::Waves && !room.Alive());
        room.Advance(0.05, {0, 0, false, false, true}); assert(room.Scrap == 35 && room.State == R::Won);
    }
}
} // namespace

#ifndef UNDERCAST_COMBINED_TESTS
int main() { PropRescue(); PropListening(); PropSnowRescue(); PropQuietNight(); PropPumpRoom(); printf("All property tests passed\n"); }
#endif
