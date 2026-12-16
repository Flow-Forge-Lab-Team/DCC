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
#if PLATFORM_MAC
    void Read(int TestFrame);
#endif
};
