#pragma once

struct CastLine
{
    const char* Clip;
    const char* Words;
    const char* Role;
};

// A spoken line and its subtitle always travel together.
namespace NightCast
{
    inline constexpr CastLine Wake{"VCWake",
        "Duchess? What did you knock over this time?","Jack"};
    inline constexpr CastLine Lift{"VCLift",
        "That did it. Let's get into the lift.","Jack"};
    inline constexpr CastLine Grate{"VCGrate",
        "Jack. That gap under the grate. I can fit through there.","Duchess"};
    inline constexpr CastLine Chain{"VCChain",
        "A brass ring behind the bars! Pull the little chain by your feet.","Duchess"};
    inline constexpr CastLine Intake{"VCIntake",
        "See those valves, Jack? Let's give them a bath.","Duchess"};
    inline constexpr CastLine Practice{"VCPractice",
        "Welcome to the Spillway. Borrow the gear. The targets get right back up!","Announcer"};
    inline constexpr CastLine Sump{"VCSump",
        "Six waves in the Sump. Survive them all to claim the chest!","Announcer"};
    inline constexpr CastLine Water{"VCWater",
        "All that water and the wheel hasn't moved an inch.","Duchess"};
    inline constexpr CastLine Winch{"VCWinch",
        "Brake's carrying the whole gate. Turn the red wheel first, then trip the brake.","Jack"};
    inline constexpr CastLine Remark{"VCRemark",
        "I waited in that tree for ages. Were you knitting a ladder?","Duchess"};
    inline constexpr CastLine Reply{"VCReply",
        "Duchess? Did you just say that?","Jack"};
    inline constexpr CastLine Form{"VCForm",
        "I did. And I'll sign my own form.","Duchess"};
    inline constexpr CastLine Wait{"VCWait",
        "Duchess? I had you. You were right here.","Jack"};
    inline constexpr CastLine Wheel{"VCWheel",
        "Bearing's seized. See the smoke? The pump drive runs behind that grate.","Jack"};
    inline constexpr CastLine Pass{"VCPass",
        "The car's here. Better get in.","Jack"};
    inline constexpr CastLine Pump{"VCPump",
        "That pump just growled at me. I'm gonna take that as a no.","Jack"};
    inline constexpr CastLine Win{"VCWin",
        "Oh, brilliant! You drained the arena! The eels are going to be furious.","Dungeon intelligence"};
}
