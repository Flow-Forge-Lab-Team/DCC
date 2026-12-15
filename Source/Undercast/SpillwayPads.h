#pragma once
#include <cstdint>
#include <utility>

// Keep the owners stable if macOS changes enumeration order on reconnect.
struct SpillwayPad
{
    enum Button { Menu=1, A=2, B=4, X=8, Y=16, Left=32, Right=64, ToggleHUD=128 };
    uintptr_t Device=0;
    double Horizontal=0, Vertical=0;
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
