#pragma once
#include "Equipment.h"
#include <bit>

// Durable chapter facts only. The low five bits award one shard per room.
struct Drainage
{
    enum Pump { Cold, Primed, Running } Stage=Cold;
    enum Crystal { Missing, Loose, Jacket, Oilskin, Sword, Mace, Greatsword, Warhammer } Gem=Missing;
    bool Learned=false;
    int Rooms=0, Badges=0;
    int Weapon=0;
    enum Outcome { Pending, Diverted, Broken } Result=Pending;
    static constexpr const char* Weapons[]={"sword","mace","greatsword","warhammer"};
    int Count() const { return Rooms>=3 ? 4 : Rooms+1; }
    int Mounted() const { return Gem>=Sword ? Gem-Sword : -1; }
    bool ValidKit() const
    {
        return Weapon>=0 && Weapon<Count() && Mounted()<Count() &&
            (Result==Pending || (Stage==Running && (Result==Diverted || Result==Broken)));
    }
    static constexpr const char* Honors[]={"Undertow","Spore Sport","Heavy Hitter","Perfect Balance","Borrowed Weight"};
    int Shards() const { return std::popcount(unsigned(Badges)); }
    bool operator==(const Drainage&) const = default;

    bool Active(const Equipment& Gear) const
    {
        return (Gem==Jacket && Gear.Equipped()) ||
               (Gem==Oilskin && Gear.Equipped(Equipment::Coat::Oilskin));
    }
};
