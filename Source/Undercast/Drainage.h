#pragma once
#include "Equipment.h"
#include <bit>

// Durable chapter facts only. The low five bits award one shard per room.
struct Drainage
{
    enum Pump { Cold, Primed, Running } Stage=Cold;
    enum Crystal { Missing, Loose, Jacket, Oilskin } Gem=Missing;
    bool Learned=false;
    int Rooms=0, Badges=0;
    static constexpr const char* Honors[]={"Undertow","Spore Sport","Heavy Hitter","Perfect Balance","Borrowed Weight"};
    int Shards() const { return std::popcount(unsigned(Badges)); }
    bool operator==(const Drainage&) const = default;

    bool Active(const Equipment& Gear) const
    {
        return (Gem==Jacket && Gear.Equipped()) ||
               (Gem==Oilskin && Gear.Equipped(Equipment::Coat::Oilskin));
    }
};
