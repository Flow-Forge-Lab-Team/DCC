#pragma once
#include "QuietNight.h"

// Drive the same input stream in the packaged smoke test and portable regressions.
// Every location change, including the return trip, goes through player controls.
struct NightExercise
{
    bool Help=true, Skip=false;
    double Held=0;
    using Q=QuietNight;
    Q::Input Next(const Q& N,const SnowRescue& R,double Dt)
    {
        Held+=Dt;
        auto Tap=[&](bool Alt=false,double Delay=.54) {
            if (Held<Delay) return Q::Input{};
            Held=0;
            return Q::Input{0,0,!Alt,Alt};
        };
        auto Walk=[](double DX,double DY) {
            if (std::abs(DX)>12) return Q::Input{DX>0?1.:-1.,0};
            if (std::abs(DY)>9) return Q::Input{0,DY>0?1.:-1.};
            return Q::Input{};
        };
        if (N.Talking()) return Tap(false,1.85);
        if (N.Screen==Q::Decide) return Tap(!Help,2);
        if (N.Screen==Q::Echo) return N.Note()<4 ? Q::Input{} : Tap(!Q::Pattern[N.EchoIndex]);
        if (N.Screen==Q::Balance) return Tap(N.Wheels[N.Dial]==Q::Targets[N.Dial]);
        if (N.Scene==Q::Prologue) return Tap(false,2.8);
        if (N.Scene==Q::Stairs) return {0,1};
        if (N.Scene==Q::Collapse && Skip) return Tap(true);
        if (N.Scene==Q::Tree)
        {
            if (!R.Free() || R.Stage==SnowRescue::Beat::Safe) return {};
            auto Move=Walk((Help ? 820 : 918)-R.X,554-R.Y);
            if (Move.X || Move.Y) { Held=0; return Move; }
            return Tap(!Help,1.5);
        }
        // Continue past the threshold card, then stand in the scan circle until it closes.
        if (N.Scene==Q::End) return N.Time>1.8 ? Tap(false,5.5) : Q::Input{};
        if (N.Scene==Q::Reception && N.Scanning)
        {
            Held=0; // Give the clerk's closing line a full read after the timed scan.
            auto Move=Walk(Q::RingX-R.X,Q::RingY-R.Y);
            return N.Scan==0 ? Move : Q::Input{};
        }
        auto Target=N.Goal();
        if (Help && N.Scene==Q::Home && !N.Tester) Target=Q::Tools;
        for (auto P:N.Spots())
        {
            if (P.Id!=Target) continue;
            // Round the planter on the south side, pass east of the bench.
            if (N.Scene==Q::Ash)
            {
                if (P.Id==Q::Bench) P.X=Q::BenchX; // Walk directly in front of Duchess.
                if (P.Id==Q::Fence && R.X<540) return {1,0};
                if (P.Id==Q::Pipe && R.X>1360 && R.Y<590)
                {
                    if (R.X<1575) return {1,0};
                    return {0,1};
                }
                if (P.Id==Q::Fence && R.X>1360 && R.Y>395)
                {
                    if (R.X<1575) return {1,0};
                    return {0,-1};
                }
                if (P.Id==Q::Pipe && R.X<=688)
                {
                    if (R.Y>475) return {0,-1};
                }
                else if (std::abs(P.X-R.X)>20 && R.Y<738 && R.X<=1360) return {0,1};
                else if (P.Id==Q::Pipe && R.X>688)
                {
                    if (R.Y<738) return {0,1};
                    return {-1,0};
                }
            }
            if (N.Scene==Q::Crossing && P.Id==Q::Return && R.Y<630) return {0,1};
            if (N.Scene==Q::Home && P.Id==Q::Door && R.Y<452) return {0,1};
            auto Move=Walk(P.X-R.X,P.Y-R.Y);
            if (Move.X || Move.Y) { Held=0; return Move; }
            return Tap(false,P.Id==Q::Bench ? 1.6 : .84);
        }
        return {};
    }
};
