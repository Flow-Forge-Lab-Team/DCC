#pragma once

// Private story history. Each checkpoint event has one slot per contestant.
// These reactions have no numerical value or connection to the finale totals.
struct AudienceHistory
{
    enum class Reaction { None, Sympathy, Disapproval, Concern, Relief, Admiration, Amusement, Delight };
    struct Record
    {
        Reaction Crossing=Reaction::None, Lift=Reaction::None, Passage=Reaction::None;
        bool operator==(const Record&) const = default;
    };
    Record Jack, Duchess;
    bool operator==(const AudienceHistory&) const = default;
};

// Each award is keyed by an existing version 2 checkpoint fact. A passage
// has one outcome, even if the player tried both mechanisms.
struct Progression
{
    struct Award { int Jack, Duchess; };
    static constexpr Award StoryFight{60,40};     // place=landing
    static constexpr Award ScoutRelease{20,60};   // landing.passage=scouted
    static constexpr Award BrakeBypass{40,0};     // landing.passage=bypassed
    static constexpr int LevelStep=100;

    struct Record
    {
        int Fight=0, Passage=0, Pump=0;
        int Total() const { return Fight+Passage+Pump; }
        int Level() const { return 1+Total()/LevelStep; }
        int Next() const { return Level()*LevelStep; }
        bool GainedLevel() const { return Total()/LevelStep > Fight/LevelStep; }
        bool operator==(const Record&) const = default;
    };
    Record Jack, Duchess;
    bool operator==(const Progression&) const = default;

    static Progression AfterFight(Award Passage)
    {
        return {{StoryFight.Jack,Passage.Jack},{StoryFight.Duchess,Passage.Duchess}};
    }
};
