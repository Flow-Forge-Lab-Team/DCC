#pragma once
#include <cstdint>

// Keep the owners stable if macOS changes enumeration order on reconnect.
struct SpillwayPad
{
    enum Button { Menu=1, A=2, B=4, X=8, Y=16, Left=32, Right=64, ToggleHUD=128 };
    uintptr_t Device=0;
    double Horizontal=0, Vertical=0;
    int Held=0, Pressed=0;
};
struct SpillwayPads
{
    SpillwayPad One, Two;
#if PLATFORM_MAC
    void Read(int TestFrame);
#endif
};
