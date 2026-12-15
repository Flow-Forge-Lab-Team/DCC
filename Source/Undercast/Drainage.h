#pragma once
#include "Equipment.h"

// Only latched machinery and the single crystal are durable. Pressure,
// distractions, charges and the players' positions belong to the live room.
struct Drainage
{
    enum Pump { Cold, Primed, Running } Stage=Cold;
    enum Crystal { Missing, Loose, Jacket, Oilskin } Gem=Missing;
    bool Learned=false;
    bool operator==(const Drainage&) const = default;

    bool Active(const Equipment& Gear) const
    {
        return (Gem==Jacket && Gear.Equipped()) ||
               (Gem==Oilskin && Gear.Equipped(Equipment::Coat::Oilskin));
    }
};
