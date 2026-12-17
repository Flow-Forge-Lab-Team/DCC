#pragma once
#include <cmath>
#include <cstdint>
#include <utility>

// Keep the owners stable if macOS changes enumeration order on reconnect.
struct SpillwayPad
{
    enum Button { Menu=1, A=2, B=4, X=8, Y=16, Left=32, Right=64, ToggleHUD=128, Power=256, Sprint=512 };
    uintptr_t Device=0;
    double Horizontal=0, Vertical=0;
    // Remove drift by radius, keeping the bearing intact close to an axis.
    // Movement caps combined keyboard and stick speed on the ground plane.
    void FilterStick()
    {
        constexpr double Rest=.14;
        double R=std::sqrt(Horizontal*Horizontal+Vertical*Vertical);
        double Gain=R<=Rest ? 0. : R>=1. ? 1. : (R-Rest)/((1-Rest)*R);
        Horizontal*=Gain;
        Vertical*=Gain;
    }
    int Held=0, Pressed=0;
    bool PlayStation=false;
#if PLATFORM_MAC
    static bool CurrentPlayStation();
#else
    static bool CurrentPlayStation() { return false; }
#endif
};
// One XInput slot, kept free of Windows headers so the portable suite can drive it.
struct SpillwaySlot
{
    enum Bit { Down=0x2, Start=0x10, LeftThumb=0x40, LB=0x100, RB=0x200, A=0x1000, B=0x2000, X=0x4000, Y=0x8000 };
    static constexpr int TriggerRest=30;
    bool Connected=false;
    int Buttons=0, RightTrigger=0, LeftX=0, LeftY=0;
    SpillwayPad Map(int Index) const
    {
        using Pad=SpillwayPad;
        Pad P;
        P.Device=uintptr_t(Index)+1;
        // One scale for both signs and axes preserves the bearing.
        P.Horizontal=LeftX/32767.;
        P.Vertical=-LeftY/32767.;
        P.FilterStick();
        auto Take=[&](int From,int To) { if (Buttons&From) P.Held|=To; };
        Take(Start,Pad::Menu);
        Take(A,Pad::A);
        Take(B,Pad::B);
        Take(X,Pad::X);
        Take(Y,Pad::Y);
        Take(LB,Pad::Left);
        Take(RB,Pad::Right);
        Take(Down,Pad::ToggleHUD);
        Take(LeftThumb,Pad::Sprint);
        if (RightTrigger>TriggerRest) P.Held|=Pad::Power;
        return P;
    }
};
struct SpillwayPads
{
    SpillwayPad One, Two;
    bool Single() const { return bool(One.Device)!=bool(Two.Device); }
    // An empty first seat gives Jack just the keyboard. Move the complete
    // sample so a held button stays held across the handoff.
    void AssignSingle(bool ToDuchess)
    {
        if (Single() && bool(One.Device)==ToDuchess) std::swap(One,Two);
    }
    static constexpr int Slots=4;
    // Match the Mac seating. Owners stay put, newcomers take an empty seat and
    // a vacated seat reads empty once so the companion takes over.
    void Seat(const SpillwaySlot (&Found)[Slots])
    {
        SpillwayPad Next[2];
        const SpillwayPad Old[2]={One,Two};
        for (int I=0; I<Slots; ++I)
        {
            if (!Found[I].Connected) continue;
            SpillwayPad P=Found[I].Map(I);
            int To=P.Device==One.Device ? 0 : P.Device==Two.Device ? 1 :
                !One.Device && !Next[0].Device ? 0 : !Two.Device && !Next[1].Device ? 1 : -1;
            if (To<0) continue;
            P.Pressed=P.Held & ~Old[To].Held;
            Next[To]=P;
        }
        One=Next[0];
        Two=Next[1];
    }
#if PLATFORM_MAC || PLATFORM_WINDOWS
    void Read(int TestFrame);
#endif
};
