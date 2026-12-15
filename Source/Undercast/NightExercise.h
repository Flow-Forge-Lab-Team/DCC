#pragma once
#include "QuietNight.h"

// Drive the same input stream in the packaged smoke test and portable regressions.
// Every location change, including the return trip, goes through player controls.
struct NightExercise
{
    bool Help=true, Skip=false;
    double Held=0;
    using Q=QuietNight;
    enum Step { Open, Equip, Remove, Reequip, Close, Finished };
    Step Jacket=Open;
    double PausedAt=0, DeskX=0, DeskY=0;
    bool StayedPaused=true;
    bool Mechanical=false;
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
        if (N.Scene==Q::Landing)
        {
            if (N.Time<1) { Held=0; return {}; }
            if (N.PassageBy!=Q::Blocked)
            {
                if (N.Announcement()) return Tap(false,.54);
                if (N.Screen!=Q::Inventory)
                    return {0,0,false,false,false,N.Gear.Decision()==Equipment::Offer::Pending};
                if (N.Viewing==Q::Page::Progress) return Tap(true,1.5);
                // Exercise both answers, including a separate press to put it on.
                if (N.Gear.Decision()==Equipment::Offer::Pending) return Tap(Mechanical,1.5);
                if (!Mechanical && !N.Gear.Equipped(Equipment::Coat::Oilskin)) return Tap(false,1.5);
                return {0,0,false,false,false,Tap(false,1.5).Use};
            }
            if (N.Away() || N.Raising()) { Held=0; return {}; }
            if (N.Screen!=Q::Walk)
                return Tap((N.Screen==Q::ChoosePassage && Mechanical) || N.Screen==Q::Release,1.1);
        }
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
        if (N.Halted() && Jacket!=Finished)
        {
            if (N.Screen==Q::Inventory)
            {
                if (Jacket==Open)
                {
                    Jacket=Equip;
                    PausedAt=N.Time; DeskX=R.X; DeskY=R.Y;
                }
                StayedPaused &= N.Time==PausedAt && R.X==DeskX && R.Y==DeskY;
                if (Jacket==Equip && N.Gear.Equipped()) Jacket=Remove;
                else if (Jacket==Remove && !N.Gear.Equipped()) Jacket=Reequip;
                else if (Jacket==Reequip && N.Gear.Equipped()) Jacket=Close;
                if (Jacket!=Close)
                {
                    auto I=Tap(false,1.4);
                    I.X=1; // Keep trying to walk while the inventory is open.
                    return I;
                }
            }
            else if (Jacket==Close)
            {
                StayedPaused &= N.Time==PausedAt && R.X==DeskX && R.Y==DeskY;
                Jacket=Finished;
                return {};
            }
            Q::Input I;
            I.Bag=Tap(false,1.4).Use;
            return I;
        }
        if (N.Halted()) return Tap(false,2);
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
