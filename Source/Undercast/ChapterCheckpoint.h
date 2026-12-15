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
//   undercast-checkpoint=1
//   chapter=opening
//   place=ash
//   ...one key=value line per durable fact...
//   end
//
// Values are stable tokens, never enum ordinals or struct memory. Version 1
// rejects unknown keys; later state (such as registration) arrives as new
// keys under a higher version, which this reader refuses as unsupported.
// Times, positions, puzzle progress and queued lines are never recorded.
enum class CheckpointError { None, Malformed, Truncated, OutOfRange, Unsupported, Inconsistent };

struct ChapterCheckpoint
{
    using Q = QuietNight;
    Q::Place Place = Q::Home;
    Q::Route Route = Q::Unknown;
    bool Rescued = false, Seen = false, Dressed = false, Tester = false, Print = false;
    bool Found = false, Met = false, Diagram = false, Powered = false;
    bool operator==(const ChapterCheckpoint&) const = default;

    static constexpr int Version = 1;
    static constexpr std::size_t MaxBytes = 1024;
    static constexpr std::string_view Magic = "undercast-checkpoint=";
    static constexpr std::string_view Chapter = "opening";

    // Only the walkable hubs are stable: Stairs, Tree and Collapse are mid-rescue.
    struct PlaceName { Q::Place Id; std::string_view Name; };
    static constexpr PlaceName Places[] = {
        {Q::Home,"home"}, {Q::Ash,"ash"}, {Q::Crossing,"crossing"}, {Q::Station,"station"}};
    struct RouteName { Q::Route Id; std::string_view Name; };
    static constexpr RouteName Routes[] = {
        {Q::Unknown,"unknown"}, {Q::Searching,"searching"}, {Q::Replied,"replied"},
        {Q::Together,"together"}, {Q::Alone,"alone"}};
    struct Flag { std::string_view Key; bool ChapterCheckpoint::* Field; };
    static constexpr Flag Flags[] = {
        {"seen",&ChapterCheckpoint::Seen}, {"dressed",&ChapterCheckpoint::Dressed},
        {"tester",&ChapterCheckpoint::Tester}, {"print",&ChapterCheckpoint::Print},
        {"found",&ChapterCheckpoint::Found}, {"met",&ChapterCheckpoint::Met},
        {"diagram",&ChapterCheckpoint::Diagram}, {"powered",&ChapterCheckpoint::Powered}};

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
        if (AtHome) return Route == Q::Unknown && !Print && !Found && !Met && !Diagram && !Powered;
        if (!Seen || !Dressed) return false;
        if (!Found && (Place != Q::Ash || Route != Q::Unknown || Met)) return false;
        if ((Place == Q::Station || Diagram) && !(Decided && Met)) return false;
        return !Powered || Diagram;
    }

    // A checkpoint is taken only while Jack walks freely: no dialogue, choice,
    // puzzle or reunion leap is pending.
    static bool Safe(const Q& N)
    {
        return NameOf(N.Scene) && N.Screen == Q::Walk && !N.Talking() && !(N.Reunion > 0);
    }

    static std::optional<ChapterCheckpoint> Capture(const Q& N)
    {
        if (!Safe(N)) return std::nullopt;
        ChapterCheckpoint C;
        C.Place = N.Scene; C.Route = N.Choice; C.Rescued = N.Scene != Q::Home;
        C.Seen = N.Seen; C.Dressed = N.Dressed; C.Tester = N.Tester; C.Print = N.Print;
        C.Found = N.Found; C.Met = N.Met; C.Diagram = N.Diagram; C.Powered = N.Powered;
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
        enum : unsigned { KChapter = 1u << 8, KPlace = 1u << 9, KRescue = 1u << 10, KRoute = 1u << 11 };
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
        if (Keys != All) return E::Malformed;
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
        if (N.Powered) std::copy(std::begin(Q::Targets), std::end(Q::Targets), N.Wheels.begin());
        N.Retry(R);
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
