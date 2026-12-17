#pragma once

#include "QuietNight.h"
#include <algorithm>
#include <charconv>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>

// Offline, versioned checkpoints for the opening chapter. A record is text:
//
//   undercast-checkpoint=2
//   chapter=opening
//   place=ash
//   ...one key=value line per durable fact...
//   end
//
// Values are stable tokens, never enum ordinals or struct memory. Version 2
// adds the two-contestant record and the single jacket slot. The earlier
// in-memory format was never saved to disk.
// Times, positions, puzzle progress and queued lines are never recorded.
enum class CheckpointError { None, Malformed, Truncated, OutOfRange, Unsupported, Inconsistent };

struct ChapterCheckpoint
{
    using Q = QuietNight;
    Q::Place Place = Q::Home;
    Q::Route Route = Q::Unknown;
    bool Rescued = false, Seen = false, Dressed = false, Tester = false, Print = false;
    bool Found = false, Met = false, Diagram = false, Powered = false;
    bool Registered = false, Jacket = false;
    bool HeardRequest = false, InspectedWheel = false;
    Q::Solution PassageBy = Q::Blocked;
    enum class Oilskin { Pending, Declined, Stored, Worn };
    Oilskin Reward = Oilskin::Pending;
    Drainage Drain;
    bool operator==(const ChapterCheckpoint&) const = default;

    static constexpr int Version = 2;
    static constexpr std::size_t MaxBytes = 1024;
    static constexpr std::string_view Magic = "undercast-checkpoint=";
    static constexpr std::string_view Chapter = "opening";

    // Only the walkable hubs are stable: Stairs, Tree and Collapse are mid-rescue.
    struct PlaceName { Q::Place Id; std::string_view Name; };
    static constexpr PlaceName Places[] = {
        {Q::Home,"home"}, {Q::Ash,"ash"}, {Q::Crossing,"crossing"}, {Q::Station,"station"},
        {Q::Reception,"reception"}, {Q::Landing,"landing"}};
    struct RouteName { Q::Route Id; std::string_view Name; };
    static constexpr RouteName Routes[] = {
        {Q::Unknown,"unknown"}, {Q::Searching,"searching"}, {Q::Replied,"replied"},
        {Q::Together,"together"}, {Q::Alone,"alone"}};
    struct Flag { std::string_view Key; bool ChapterCheckpoint::* Field; };
    static constexpr Flag Flags[] = {
        {"seen",&ChapterCheckpoint::Seen}, {"dressed",&ChapterCheckpoint::Dressed},
        {"tester",&ChapterCheckpoint::Tester}, {"print",&ChapterCheckpoint::Print},
        {"found",&ChapterCheckpoint::Found}, {"met",&ChapterCheckpoint::Met},
        {"diagram",&ChapterCheckpoint::Diagram}, {"powered",&ChapterCheckpoint::Powered},
        {"registered",&ChapterCheckpoint::Registered}, {"opening.jacket",&ChapterCheckpoint::Jacket}};

    static std::optional<std::string_view> NameOf(Q::Place Id)
    {
        for (const auto& P : Places)
            if (P.Id == Id) return P.Name;
        return std::nullopt;
    }
    static std::optional<std::string_view> NameOf(Q::Route Id)
    {
        for (const auto& P : Routes)
            if (P.Id == Id) return P.Name;
        return std::nullopt;
    }

    // Each rule mirrors a gate in QuietNight: the door needs Seen and Dressed,
    // the fence needs Found, the tunnel needs a decision and Met, the panel
    // needs Diagram. Nothing past the tree can coexist with standing at home.
    bool Consistent() const
    {
        const bool AtHome = Place == Q::Home;
        const bool Decided = Route == Q::Together || Route == Q::Alone;
        if (!NameOf(Place) || !NameOf(Route) || Rescued == AtHome) return false;
        const bool PastLift = Place == Q::Reception || Place == Q::Landing;
        if ((Registered && !PastLift) || ((Jacket || Place == Q::Landing) && !Registered)) return false;
        if (PastLift && !(Met && Decided && (Powered || Route == Q::Together))) return false;
        if (Place != Q::Landing && (HeardRequest || InspectedWheel)) return false;
        if (PassageBy!=Q::Blocked && (!(HeardRequest && InspectedWheel)
            || (PassageBy!=Q::Scouted && PassageBy!=Q::Bypassed))) return false;
        if ((Reward!=Oilskin::Pending && PassageBy==Q::Blocked)
            || (Reward==Oilskin::Worn && Jacket)) return false;
        if (Drain.Rooms<0 || Drain.Rooms>4 || !Drain.ValidKit() ||
            (Drain.Rooms<4 && (Drain.Stage!=Drainage::Cold || Drain.Gem!=Drainage::Missing)) ||
            Drain.Badges<0 || Drain.Badges>=(1<<(Drain.Rooms+(Drain.Stage==Drainage::Running))) ||
            (PassageBy==Q::Blocked && Drain!=Drainage{}) ||
            (Drain.Gem==Drainage::Oilskin && Reward!=Oilskin::Stored && Reward!=Oilskin::Worn) ||
            (Drain.Learned && (Drain.Gem==Drainage::Missing || Drain.Stage==Drainage::Cold))) return false;
        if (AtHome) return Route == Q::Unknown && !Print && !Found && !Met && !Diagram && !Powered;
        if (!Seen || !Dressed) return false;
        if (!Found && (Place != Q::Ash || Route != Q::Unknown || Met)) return false;
        if ((Place == Q::Station || Diagram) && !(Decided && Met)) return false;
        return !Powered || Diagram;
    }

    // Inspection at the desk or landing leaves the checkpoint stable. Never persist a
    // partial scan, property claim, dialogue, puzzle, leap or combat frame.
    static bool Safe(const Q& N)
    {
        return NameOf(N.Scene) && !N.Talking() && !N.Scanning && !(N.Reunion > 0)
            && (N.Screen == Q::Walk || (N.Screen == Q::Inventory && N.CanInspect()))
            && (N.Scene == Q::Landing ? N.Registered && N.Companion == Q::Contestant
                                      : N.Registered ? N.Halted() : N.Companion == Q::Unregistered);
    }

    static std::optional<ChapterCheckpoint> Capture(const Q& N)
    {
        if (!Safe(N)) return std::nullopt;
        ChapterCheckpoint C;
        C.Place = N.Scene; C.Route = N.Choice; C.Rescued = N.Scene != Q::Home;
        C.Seen = N.Seen; C.Dressed = N.Dressed; C.Tester = N.Tester; C.Print = N.Print;
        C.Found = N.Found; C.Met = N.Met; C.Diagram = N.Diagram; C.Powered = N.Powered;
        C.Registered = N.Registered; C.Jacket = N.Gear.Equipped();
        C.HeardRequest = N.HeardRequest; C.InspectedWheel = N.InspectedWheel;
        C.PassageBy = N.PassageBy;
        C.Drain=N.Drain;
        if (N.Gear.Decision()==Equipment::Offer::Declined) C.Reward=Oilskin::Declined;
        if (N.Gear.Decision()==Equipment::Offer::Accepted)
            C.Reward=N.Gear.Equipped(Equipment::Coat::Oilskin) ? Oilskin::Worn : Oilskin::Stored;
        if (!C.Consistent()) return std::nullopt;
        return C;
    }

    std::string Write() const
    {
        std::string Out(Magic);
        Out += std::to_string(Version);
        Out += "\nchapter="; Out += Chapter;
        Out += "\nplace="; Out += *NameOf(Place);
        Out += "\nrescue="; Out += Rescued ? "caught" : "pending";
        Out += "\nroute="; Out += *NameOf(Route);
        for (const auto& F : Flags)
        {
            Out += '\n'; Out += F.Key; Out += '='; Out += this->*F.Field ? "yes" : "no";
        }
        // Absence means no investigation yet, including earlier version 2 saves.
        if (HeardRequest || InspectedWheel)
        {
            Out += "\nlanding.clues=";
            Out += !HeardRequest ? "wheel" : !InspectedWheel ? "keeper" : "both";
        }
        if (PassageBy!=Q::Blocked)
            Out += PassageBy==Q::Scouted ? "\nlanding.passage=scouted" : "\nlanding.passage=bypassed";
        // Earlier gallery saves have no decision and can still open the offer.
        if (Reward!=Oilskin::Pending)
        {
            Out += "\nlanding.oilskin=";
            Out += Reward==Oilskin::Declined ? "declined" : Reward==Oilskin::Worn ? "worn" : "stored";
        }
        if (Drain.Rooms) Out += "\ngallery.rooms="+std::to_string(Drain.Rooms);
        if (Drain.Badges) Out += "\ngallery.badges="+std::to_string(Drain.Badges);
        if (Drain.Weapon) Out += std::string("\ngallery.weapon=")+Drainage::Weapons[Drain.Weapon];
        if (Drain.Stage!=Drainage::Cold)
            Out += Drain.Stage==Drainage::Primed ? "\ngallery.pump=primed" : "\ngallery.pump=running";
        if (Drain.Gem!=Drainage::Missing)
        {
            Out += "\ngallery.echo=";
            Out += Drain.Mounted()>=0 ? Drainage::Weapons[Drain.Mounted()] :
                Drain.Gem==Drainage::Loose ? "loose" : Drain.Gem==Drainage::Jacket ? "jacket" : "oilskin";
        }
        if (Drain.Learned) Out += "\ngallery.discovery=pressure";
        if (Drain.Result!=Drainage::Pending)
            Out += Drain.Result==Drainage::Diverted ? "\ngallery.outcome=diverted" : "\ngallery.outcome=broken";
        Out += "\nend\n";
        return Out;
    }

    // Parses and validates a whole record. Out is written only on success.
    static CheckpointError Read(std::string_view Text, ChapterCheckpoint& Out)
    {
        using E = CheckpointError;
        if (Text.size() > MaxBytes) return E::Malformed;
        const std::size_t HeadEnd = Text.find('\n');
        if (HeadEnd == std::string_view::npos) return E::Truncated;
        const std::string_view Head = Text.substr(0, HeadEnd);
        if (!Head.starts_with(Magic)) return E::Malformed;
        const std::string_view Number = Head.substr(Magic.size());
        if (Number.empty() || (Number.size() > 1 && Number[0] == '0')) return E::Malformed;
        int Got = 0;
        const auto [Ptr, Err] = std::from_chars(Number.data(), Number.data() + Number.size(), Got);
        if (Err == std::errc::result_out_of_range) return E::Unsupported;
        if (Err != std::errc() || Ptr != Number.data() + Number.size()) return E::Malformed;
        if (Got > Version) return E::Unsupported;
        if (Got != Version) return E::OutOfRange;
        constexpr std::string_view Trailer = "\nend\n";
        if (Text.size() < HeadEnd + Trailer.size() || !Text.ends_with(Trailer)) return E::Truncated;

        ChapterCheckpoint C;
        enum : unsigned { KChapter = 1u << std::size(Flags), KPlace = KChapter << 1,
                          KRescue = KPlace << 1, KRoute = KRescue << 1, KClues = KRoute << 1, KPassage = KClues << 1,
                          KOilskin = KPassage << 1, KPump = KOilskin << 1,
                          KGem = KPump << 1, KDiscovery = KGem << 1,
                          KRooms = KDiscovery << 1, KBadges = KRooms << 1,
                          KWeapon = KBadges << 1, KOutcome = KWeapon << 1 };
        constexpr unsigned All = KChapter | KPlace | KRescue | KRoute | ((1u << std::size(Flags)) - 1);
        unsigned Keys = 0;
        std::string_view Body = Text.substr(HeadEnd + 1, Text.size() - HeadEnd - Trailer.size());
        while (!Body.empty())
        {
            const std::size_t Eol = Body.find('\n');
            const std::string_view Line = Body.substr(0, Eol);
            Body = Eol == std::string_view::npos ? std::string_view() : Body.substr(Eol + 1);
            const std::size_t Eq = Line.find('=');
            if (Eq == std::string_view::npos || Eq == 0) return E::Malformed;
            const std::string_view Key = Line.substr(0, Eq), Value = Line.substr(Eq + 1);
            unsigned Bit = 0;
            std::optional<E> Bad;
            if (Key == "chapter")
            {
                Bit = KChapter;
                if (Value != Chapter) Bad = E::Unsupported;
            }
            else if (Key == "place")
            {
                Bit = KPlace; Bad = E::OutOfRange;
                for (const auto& P : Places)
                    if (P.Name == Value) { C.Place = P.Id; Bad.reset(); }
            }
            else if (Key == "rescue")
            {
                Bit = KRescue; C.Rescued = Value == "caught";
                if (!C.Rescued && Value != "pending") Bad = E::OutOfRange;
            }
            else if (Key == "landing.clues")
            {
                Bit = KClues;
                C.HeardRequest = Value == "keeper" || Value == "both";
                C.InspectedWheel = Value == "wheel" || Value == "both";
                if (!C.HeardRequest && !C.InspectedWheel) Bad = E::OutOfRange;
            }
            else if (Key == "landing.passage")
            {
                Bit = KPassage;
                if (Value == "scouted") C.PassageBy = Q::Scouted;
                else if (Value == "bypassed") C.PassageBy = Q::Bypassed;
                else Bad = E::OutOfRange;
            }
            else if (Key == "landing.oilskin")
            {
                Bit = KOilskin;
                if (Value == "declined") C.Reward=Oilskin::Declined;
                else if (Value == "stored") C.Reward=Oilskin::Stored;
                else if (Value == "worn") C.Reward=Oilskin::Worn;
                else Bad = E::OutOfRange;
            }
            else if (Key=="gallery.rooms" || Key=="gallery.badges")
            {
                Bit=Key=="gallery.rooms" ? KRooms : KBadges;
                int& Field=Bit==KRooms ? C.Drain.Rooms : C.Drain.Badges;
                auto [End,Error]=std::from_chars(Value.data(),Value.data()+Value.size(),Field);
                if (Error!=std::errc() || End!=Value.data()+Value.size() || Field<=0 || Value.front()=='0')
                    Bad=E::OutOfRange;
            }
            else if (Key == "gallery.pump")
            {
                Bit = KPump;
                if (Value=="primed") C.Drain.Stage=Drainage::Primed;
                else if (Value=="running") C.Drain.Stage=Drainage::Running;
                else Bad=E::OutOfRange;
            }
            else if (Key=="gallery.outcome")
            {
                Bit=KOutcome;
                if (Value=="diverted") C.Drain.Result=Drainage::Diverted;
                else if (Value=="broken") C.Drain.Result=Drainage::Broken;
                else Bad=E::OutOfRange;
            }
            else if (Key == "gallery.echo" || Key == "gallery.weapon")
            {
                Bit = Key=="gallery.echo" ? KGem : KWeapon;
                int W=0;
                while (W<4 && Value!=Drainage::Weapons[W]) ++W;
                if (Bit==KWeapon)
                {
                    if (W==4) Bad=E::OutOfRange;
                    else C.Drain.Weapon=W;
                }
                else if (W<4) C.Drain.Gem=Drainage::Crystal(Drainage::Sword+W);
                else if (Value=="loose") C.Drain.Gem=Drainage::Loose;
                else if (Value=="jacket") C.Drain.Gem=Drainage::Jacket;
                else if (Value=="oilskin") C.Drain.Gem=Drainage::Oilskin;
                else Bad=E::OutOfRange;
            }
            else if (Key == "gallery.discovery")
            {
                Bit = KDiscovery;
                C.Drain.Learned=Value=="pressure";
                if (!C.Drain.Learned) Bad=E::OutOfRange;
            }
            else if (Key == "route")
            {
                Bit = KRoute; Bad = E::OutOfRange;
                for (const auto& P : Routes)
                    if (P.Name == Value) { C.Route = P.Id; Bad.reset(); }
            }
            else
            {
                for (std::size_t I = 0; I < std::size(Flags); ++I)
                {
                    if (Flags[I].Key != Key) continue;
                    Bit = 1u << I;
                    C.*Flags[I].Field = Value == "yes";
                    if (Value != "yes" && Value != "no") Bad = E::OutOfRange;
                }
            }
            if (!Bit || (Keys & Bit)) return E::Malformed;
            if (Bad) return *Bad;
            Keys |= Bit;
        }
        if ((Keys & All) != All) return E::Malformed;
        if ((Keys & KWeapon) && C.PassageBy==Q::Blocked) return E::Inconsistent;
        // Earlier v2 saves reached the gallery directly. A pump or workshop
        // fact is proof they got there, even without an approach record.
        if (!(Keys & (KRooms|KBadges)) && (Keys & (KPump|KGem))) C.Drain.Rooms=4;
        if (!C.Consistent()) return E::Inconsistent;
        Out = C;
        return E::None;
    }

    // Rebuilds the chapter from durable facts alone and swaps it in last, so a
    // rejected record leaves live progress untouched. Jack starts at the
    // place's retry spawn with no queued lines, sound, fade or puzzle state.
    static CheckpointError Restore(std::string_view Text, Q& Live, SnowRescue& LiveRescue)
    {
        ChapterCheckpoint C;
        if (const auto Err = Read(Text, C); Err != CheckpointError::None) return Err;
        Q N;
        SnowRescue R;
        N.Scene = C.Place; N.Choice = C.Route;
        N.Seen = C.Seen; N.Dressed = C.Dressed; N.Tester = C.Tester; N.Print = C.Print;
        N.Found = C.Found; N.Met = C.Met; N.Diagram = C.Diagram; N.Powered = C.Powered;
        N.HeardRequest = C.HeardRequest; N.InspectedWheel = C.InspectedWheel;
        N.PassageBy = C.PassageBy;
        N.Drain=C.Drain;
        if (N.Powered) std::copy(std::begin(Q::Targets), std::end(Q::Targets), N.Wheels.begin());
        // Retry on a completed desk would replay the chapter. Spawn first,
        // then restore both contestants without triggering the clerk again.
        N.Retry(R);
        if (C.Registered)
        {
            if (C.Place == Q::Reception) { R.X = Q::RingX; R.Y = Q::RingY; }
            N.Registered = true;
            N.Companion = Q::Contestant;
            N.Gear.SetEquipped(Equipment::Owner, C.Jacket);
            if (C.Reward!=Oilskin::Pending) N.Gear.Decide(C.Reward!=Oilskin::Declined);
            if (C.Reward==Oilskin::Worn) N.Gear.SetEquipped(Equipment::Owner,true,Equipment::Coat::Oilskin);
        }
        N.Speech.clear();
        N.Fade = 0;
        N.Sound = Q::Silent;
        Live = std::move(N);
        LiveRescue = R;
        return CheckpointError::None;
    }

    static std::optional<std::string> Snapshot(const Q& N)
    {
        const auto C = Capture(N);
        if (!C) return std::nullopt;
        return C->Write();
    }
};
