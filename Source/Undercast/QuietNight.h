#pragma once
#include "CastLines.h"

#include "Drainage.h"
#include "Progression.h"
#include "PumpRoom.h"
#include "SnowRescue.h"
#include <array>
#include <vector>

// Portable chapter rules. Positions use the same painted floor as SnowRescue.
struct QuietNight
{
    enum Place { Prologue, Escape, Home, Stairs, Tree, Collapse, Ash, Crossing, Station, End, Reception, Underworks, Landing };
    enum Action { None, Forecast, Clock, Tools, Window, Clothes, Door, Lamp, Scarf, Bench,
                  Fence, Return, Neighbor, Driver, Shelter, Bus, Tunnel, Pipe, Back, Motor, Panel, Lift,
                  Desk, Kiosk, Resident, Waterwheel, Passage };
    enum Speaker { Jack, Woman, Operator, Service, Radio, Registrar, Duchess, Keeper };
    enum CompanionStatus { Unregistered, Property, Contestant };
    enum Route { Unknown, Searching, Replied, Together, Alone };
    enum Mode { Walk, Decide, Echo, Balance, Inventory, ChoosePassage, Scouting, Returning,
                Recalling, PullRing, Wind, Release, RaisingByRing, RaisingByBrake };
    enum Solution { Blocked, Scouted, Bypassed };
    enum Cue { Silent, Cry, Latch, Low, High, Wrong, Chord, Impact };
    struct Line { Speaker Who; const char* Words; double Hold=0; const CastLine* Voice=nullptr; };
    struct Spot { Action Id; double X, Y; const char* Name; };
    struct SpotList
    {
        std::array<Spot, 6> Items{};
        int Count = 0;
        const Spot* begin() const { return Items.data(); }
        const Spot* end() const { return Items.data() + Count; }
    };
    struct Input { double X=0, Y=0; bool Use=false, Alt=false, Retry=false, Bag=false; };

    Place Scene = Prologue;
    Mode Screen = Walk;
    Route Choice = Unknown;
    Cue Sound = Silent;
    double Reunion = 0, Time = 0, Idle = 0, Still = 0, Fade = 0, PuzzleTime = 0, Fright = 0, Scan = 0;
    bool Seen = false, Dressed = false, Tester = false, Found = false, Print = false;
    bool Met = false, Diagram = false, Powered = false;
    bool Scanning = false, Registered = false;
    bool HeardRequest = false, InspectedWheel = false;
    Solution PassageBy = Blocked;
    bool ArrivingAtGrate=false;
    bool ShowGain = false;
    enum class Page { Progress, Jacket, Oilskin };
    Page Viewing=Page::Progress;
    Equipment Gear;
    Drainage Drain;
    PumpRoom Encounter=PumpRoom::FirstFloor();
    CompanionStatus Companion = Unregistered;
    int EchoIndex = 0, Dial = 0, Misses = 0;
    std::array<int,3> Wheels{0,0,0};
    std::vector<Line> Speech;
    static constexpr int Pattern[] = {1,0,0,1};
    static constexpr int Targets[] = {2,1,3};
    static constexpr double Shock = 17;
    static constexpr double BenchX = 1521, BenchY = 354, LeapSeconds = .68;
    static constexpr double GateX = 1388, GateY = 260;
    // Reception: both lift routes arrive at the same doors. Rule one is the scan circle.
    static constexpr double ArriveX = 360, ArriveY = 480, RingX = 914, RingY = 571, RingRadius = 190, ScanSeconds = 3.2;
    bool InRing(const SnowRescue& R) const
    {
        const double DX = R.X-RingX, DY = (R.Y-RingY)/.766;
        return DX*DX+DY*DY < RingRadius*RingRadius;
    }
    bool Halted() const { return Scene==Reception && Registered && Companion==Contestant && !Talking(); }
    AudienceHistory Audiences() const
    {
        using Reaction=AudienceHistory::Reaction;
        AudienceHistory History;
        // Waiting to help earns sympathy for Jack but leaves Duchess in the cold.
        if (Choice==Together || Choice==Alone)
        {
            History.Jack.Crossing=Choice==Together ? Reaction::Sympathy : Reaction::Disapproval;
            History.Duchess.Crossing=Choice==Together ? Reaction::Concern : Reaction::Relief;
        }
        if (Powered) History.Jack.Lift=Reaction::Admiration;
        if (PassageBy==Scouted)
        {
            History.Jack.Passage=Reaction::Amusement;
            History.Duchess.Passage=Reaction::Delight;
        }
        else if (PassageBy==Bypassed) History.Jack.Passage=Reaction::Admiration;
        return History;
    }
    const char* Achievement() const { return PassageBy==Blocked ? nullptr : "Unpaid Overtime"; }
    const char* Announcement() const
    {
        // The crossing is saved immediately, even while the notice is visible.
        if (!ShowGain || !Achievement()) return nullptr;
        return PassageBy==Scouted ?
            "Duchess found the release. The grate is open. Your invoice has been deleted." :
            "Jack freed the brake. The grate is open. Your invoice has been deleted.";
    }
    Progression Progress() const
    {
        // Continuing to the landing commits story victory. Practice, the
        // victory card and intermediate puzzle screens never change either fact.
        if (Scene!=Landing) return {};
        auto XP=Progression::AfterFight(PassageBy==Scouted ? Progression::ScoutRelease :
            PassageBy==Bypassed ? Progression::BrakeBypass : Progression::Award{});
        if (Drain.Stage==Drainage::Running) XP.Jack.Pump=XP.Duchess.Pump=40;
        return XP;
    }
    bool CanInspect() const
    {
        return Halted() || (Scene==Landing && Registered && Companion==Contestant && !Talking()
            && (Screen==Walk || Screen==Inventory));
    }
    bool LeavingFloor(Input I) const
    {
        return Scene==Underworks && Encounter.IsStory() && Encounter.State==PumpRoom::Won
            && I.Use && !I.Retry;
    }
    bool Raising() const { return Screen==RaisingByRing || Screen==RaisingByBrake; }
    bool Away() const { return Screen==Scouting || Screen==Returning || Screen==Recalling; }
    static constexpr double ScoutSeconds = 1.55, RaiseSeconds = 1.45;
    void EnterLanding(SnowRescue& R,bool NewAward=false)
    {
        ShowGain=NewAward;
        PuzzleTime=0;
        if (PassageBy==Blocked) Go(R,Landing,323,655,0);
        else Go(R,Landing,836,641,6);
    }
    bool ShowRuins() const { return Scene==Ash || (Scene==Collapse && Time>=11.4); }
    bool BehindBranches(double FeetY) const
    {
        // Switch at the front lip, while the entire silhouette still clears
        // the lowest branch. The canopy's cutouts handle the overlap above it.
        return Scene==Ash && FeetY<618;
    }
    bool BenchCatBehind(double FeetY) const
    {
        // Sort on the ground until the leap crests, then land on the shoulder.
        return Scene==Ash && FeetY>=BenchY && (!Found || Reunion>LeapSeconds/2);
    }
    bool Talking() const { return !Speech.empty(); }
    bool Carry() const { return (Found && !Away()) || Scene==Collapse; }
    void Say(Speaker Who,const CastLine& Voice,double Hold=0) { Speech.push_back({Who,Voice.Words,Hold,&Voice}); }
    void Say(Speaker Who, const char* Words, double Hold=0) { Speech.push_back({Who,Words,Hold}); }
    void Go(SnowRescue& R, Place To, double X, double Y, int Direction=1)
    {
        Scene = To;
        Time = Idle = Still = Fright = Reunion = 0;
        Fade = .38;
        Screen = Walk;
        Speech.clear();
        Scan = 0;
        Scanning = false;
        R = {};
        R.Depth = .766;
        R.Opening = To==Stairs || To==Escape;
        R.X = X; R.Y = Y; R.Facing = Direction;
        if (To==Stairs) R.Time = R.Stairs;
        if (To==Ash && !Found) Say(Jack,NightCast::Wait);
    }

    // Each destination is also a checkpoint. Keep choices and collected items.
    void Retry(SnowRescue& R)
    {
        switch (Scene)
        {
        case Prologue: case Escape: case End: *this = {}; R = {}; break;
        case Home: Go(R,Home,665,520); break;
        case Stairs: Go(R,Stairs,284,708); break;
        case Tree: case Collapse: Go(R,Tree,284,708,7); break;
        case Ash: Go(R,Ash,800,650,7); break;
        case Crossing: Go(R,Crossing,145,665); break;
        case Station: Go(R,Station,164,649); break;
        case Landing: EnterLanding(R); break;
        case Underworks: Encounter=PumpRoom::FirstFloor(); break;
        case Reception:
            if (Halted()) { *this = {}; R = {}; break; }
            // Once she has a record, retry lands at the completed desk.
            if (Companion==Contestant) { Speech.clear(); break; }
            Registered = false;
            Companion = Unregistered;
            Go(R,Reception,ArriveX,ArriveY);
            break;
        }
    }

    SpotList Spots() const
    {
        SpotList Out;
        switch (Scene)
        {
        case Home: Out = {{{{Forecast,331,452,"Listen to the forecast"}, {Clock,535,363,"Check the clock"},
            {Tools,321,691,Tester?"Toolbox":"Take the pocket tester"}, {Window,1155,383,"Look out the window"},
            {Clothes,1350,447,Dressed?"Check pockets":"Grab jacket and clogs"}, {Door,1498,485,"Go downstairs"}}}, 6}; break;
        case Ash: Out = {{{{Lamp,213,641,"Inspect the fallen lamp"}, {Scarf,1007,655,"Examine the scarf"},
            {Bench,1460,400,Found?"Look beneath the bench":"Call softly"}, {Fence,GateX,GateY,"Through the fence"},
            {Pipe,545,400,Choice==Searching?"Listen at the pipe":"Look at the foundation"}}}, 5}; break;
        case Crossing: Out = {{{{Return,85,665,"Back to the courtyard"},{Neighbor,526,510,"Talk to the woman"},
            {Shelter,212,548,"Inspect the shelter"}, {Bus,809,396,"Search the bus"},
            {Driver,1070,435,"Talk to the driver"}, {Tunnel,1470,348,"Follow the tracks"}}}, 6}; break;
        case Station: Out = {{{{Back,98,646,"Back to the bus"}, {Motor,484,636,"Inspect the winch"},
            {Panel,1356,586,"Open the control box"}, {Lift,1102,422,Powered ? "Enter the lift" : Choice==Together ? "Use staff pass" : "Call the lift"}}}, 4}; break;
        case Reception: Out = {{{{Desk,940,470,Scanning?"Ask about the circle":"Begin the scan"},
            {Kiosk,1480,665,"Read the terminal"}}}, 2}; break;
        case Landing:
            if (PassageBy!=Blocked) break;
            Out = {{{{Resident,1260,514,"Talk to the pump keeper"},
                {Waterwheel,225,501,"Inspect the waterwheel"},
                {Passage,783,525,HeardRequest && InspectedWheel ? "Inspect the gap" : "Check the grate"}}}, 3};
            break;
        default: break;
        }
        return Out;
    }
    Action Nearby(const SnowRescue& R) const
    {
        Action Id = None;
        double BestSq = 157.0 * 157.0;
        constexpr double InvSpotDepth = 1.0 / 0.72;
        for (const auto& P : Spots())
        {
            const double DX = R.X - P.X;
            const double DY = (R.Y - P.Y) * InvSpotDepth;
            const double DSq = DX * DX + DY * DY;
            if (DSq < BestSq) { BestSq = DSq; Id = P.Id; }
        }
        return Id;
    }
    Action Goal() const
    {
        switch (Scene)
        {
        case Home: return !Seen ? Window : !Dressed ? Clothes : Door;
        case Ash: return !Found ? (Print?Bench:Scarf) : Choice==Searching ? Pipe : Fence;
        case Crossing: return Choice==Unknown || Choice==Replied ? Neighbor :
            Choice==Searching ? Return : !Met ? Driver : Tunnel;
        case Station: return Powered || Choice==Together ? Lift : !Diagram ? Motor : Panel;
        case Reception: return Registered ? None : Desk;
        case Landing:
            if (PassageBy!=Blocked) return None;
            if (!HeardRequest && (Choice==Together || InspectedWheel)) return Resident;
            return InspectedWheel ? Passage : Waterwheel;
        default: return None;
        }
    }
    const char* Objective() const
    {
        if (Scene==Landing && PassageBy!=Blocked)
            return Drain.Stage==Drainage::Running ? "Lower houses drained" : "Inside the pump gallery";
        switch (Goal())
        {
        case Resident: return "Meet the pump keeper by the bridge";
        case Waterwheel: return "Inspect the smoking waterwheel";
        case Passage: return "Inspect the grate by the bridge";
        case Window: return "Find out where Duchess went";
        case Clothes: return "Get dressed by the door";
        case Door: return "Catch up with Duchess";
        case Scarf: return "Search the snow under the tree";
        case Bench: return "Follow the paw prints to the bench";
        case Fence: return "Find a way through the fence";
        case Neighbor: return Choice==Replied ? "Tell the woman what you heard" : "Check on the woman by the fire";
        case Driver: return "Speak to the driver";
        case Return: return "Go back through the gap on the left";
        case Pipe: return "Listen by the empty foundation";
        case Tunnel: return "Follow the blue light under the railway";
        case Motor: return "Read the old winch";
        case Panel: return "Balance the lift at the control box";
        case Lift: return Powered ? "Board the freight lift" : "Take your pass to the lift";
        case Desk: return Scanning ? "Stay inside the scan circle" : "Register at the desk";
        default: return "";
        }
    }
    void Interact(SnowRescue& R, Action Id)
    {
        switch (Id)
        {
        case Forecast:
            Say(Radio,"...final service on the river line is running twelve minutes late.");
            Say(Radio,"If you're already home, stay there. Temperatures are still falling.");
            Say(Jack,"Wish somebody would tell the cat."); break;
        case Clock:
            Say(Jack,"Two seventeen. That's what it said when I put the kettle on.");
            Say(Jack,"The second hand on my watch isn't moving either."); break;
        case Tools:
            if (!Tester)
            {
                Tester=true; Sound=Latch;
                Say(Jack,"Pocket tester. Only thing in this box I bought new.");
                Say(Jack,"Hold it over a live panel and it'll show you what each contact feeds.");
            }
            else Say(Jack,"There goes my plan to sleep in tomorrow.");
            break;
        case Window:
            Seen=true; Sound=Cry;
            Say(Jack,"Oh, perfect. You can make the jump out, but you can't make the jump back.");
            Say(Jack,"Stay where you are. I'll come around."); break;
        case Clothes:
            if (!Dressed)
            {
                Dressed=true; Sound=Latch;
                Say(Jack,"My boots are downstairs. Of course they are.");
                Say(Jack,"Two clogs. One sock. Good enough.");
            }
            else Say(Jack,"Keys. Loose change. A receipt for a bag of cat food.");
            break;
        case Door:
            if (!Seen) Say(Jack,"That came from the window.");
            else if (!Dressed) Say(Jack,"It's below zero. At least grab the jacket.");
            else { Sound=Latch; Go(R,Stairs,284,708); }
            break;
        case Lamp:
            Say(Jack,"The bulb's still hot. The wire ends halfway through the brick.");
            Say(Jack,"Looks like somebody sliced it with a razor."); break;
        case Pipe:
            if (Choice==Searching)
            {
                Screen=Echo; EchoIndex=0; PuzzleTime=0; Sound=High;
            }
            else
            {
                Say(Jack,"That corner was my living room. The neighbors downstairs had a piano.");
                Say(Jack,"There should be something left. A key. A string. Anything.");
            }
            break;
        case Scarf:
            Print=true; Sound=Cry;
            Say(Jack,"Little prints. One paw dragging a bit. They go around the planter."); break;
        case Bench:
            if (Found) Say(Jack,"You found the only dry spot on the block.");
            else if (Still < 1.25)
            {
                Sound=Cry; Print=true;
                Say(Jack,"She's shaking. I'll stay still and let her come to me.");
            }
            else
            {
                Found=true; Still=0; Reunion=LeapSeconds; Sound=Chord;
                Say(Jack,"Hey. You're all right. I've got you.");
                Say(Jack,"Don't look behind us, okay?");
                Say(Service,"Good morning. Your residential district has been retired.");
                Say(Service,"Local temperature is unsuitable for your current clothing. Please proceed underground.");
                Say(Service,"One unregistered companion detected.");
                Say(Jack,"Who the hell said that?");
            }
            break;
        case Fence:
            if (!Found) Say(Jack,"I'm not leaving without her.");
            else Go(R,Crossing,145,665);
            break;
        case Return: Go(R,Ash,GateX,GateY,3); break;
        case Shelter:
            Say(Jack,"Somebody scraped the frost off the timetable. Every stop is crossed out.");
            Say(Service,"Replacement transport has been arranged. Thank you for your patience."); break;
        case Bus:
            Say(Jack,"A paper cup still rolling up and down the aisle.");
            Say(Radio,"...any operator receiving this, leave your lights on. We're counting the lights.");
            Say(Jack,"The whole radio's gone dark."); break;
        case Neighbor:
            if (Choice==Unknown)
            {
                Say(Woman,"Did you hear the voice too? My brother was fixing a leak in the pump room.");
                Say(Woman,"I heard him tapping through the pipes. Nobody believes me.");
                Say(Jack,"The supply line comes up by my building. I can try there.");
                Say(Woman,"Tap his rhythm back. That's how we used to talk through the wall.");
                Screen=Decide;
            }
            else if (Choice==Searching)
            {
                Say(Woman,"It's coming from that pipe by the old foundation. Please hurry.");
                Screen=Decide;
            }
            else if (Choice==Replied)
            {
                Choice=Together;
                Say(Jack,"He's there. He answered me. I heard him moving toward the grate.");
                Say(Woman,"I knew it. The driver has a bar in the luggage bay. We can get him out.");
                Say(Woman,"Here, my staff pass. It'll get you through the public gate. Leave it open for us.");
            }
            else if (Choice==Alone) Say(Woman,"I'm staying. He'd stay for me.");
            else Say(Woman,"Go on. We'll follow the light.");
            break;
        case Driver:
            Met=true;
            Say(Operator,"Train was right above us. One second I could see people in the windows.");
            Say(Operator,"Then I could see the mountains through them.");
            Say(Jack,"The blue light in the tunnel. Was that there before?");
            Say(Operator,"No. But the rails used to run to a freight lift.");
            if (Choice==Together) Say(Operator,"I'll help her with the grate. Get the lift running.");
            else Say(Operator,"The woman by the fire won't go. I can't leave her alone here.");
            break;
        case Tunnel:
            if (Choice==Unknown || Choice==Replied) Say(Jack,"I should speak to the woman by the fire first.");
            else if (Choice==Searching) Say(Jack,"I promised I'd check the pipe. I can tell her if I've changed my mind.");
            else if (!Met) Say(Jack,"Maybe the driver knows where those tracks lead.");
            else Go(R,Station,164,649);
            break;
        case Back: Go(R,Crossing,1365,457,3); break;
        case Motor:
            Diagram=true;
            Say(Jack,"I serviced this winch in October. It used to go up to the loading dock.");
            Say(Jack,"That's my punch mark. Two on the left. One in the middle. Three on the right.");
            Say(Jack,"Something's pulling the cables down. Way down."); break;
        case Panel:
            if (Powered) Say(Jack,NightCast::Pass);
            else if (!Diagram) Say(Jack,"No wiring diagram. Check the punch marks on the winch.");
            else { Screen=Balance; Sound=Latch; }
            break;
        case Lift:
            if (Powered || Choice==Together)
            {
                Sound=Chord; Go(R,End,1102,422,6);
            }
            else Say(Jack,"Dead call button. I'll have to bring the car up myself.");
            break;
        case Resident:
            if (HeardRequest)
                Say(Keeper,"Please get the drain pump running. Our hands are raw from bailing.");
            else
            {
                HeardRequest=true;
                if (Choice==Together)
                    Say(Keeper,"The woman at desk nine sent word. Said you heard her brother through a pipe.");
                Say(Keeper,"Can you get our drain pump running? The lower houses are taking water.");
                Say(Jack,"How are you keeping them dry?");
                Say(Keeper,"Buckets. We pass them up the stairs all night. Look at my hands.");
            }
            break;
        case Waterwheel:
            if (InspectedWheel)
                Say(Jack,"Seized bearing. The pump drive is behind that service grate.");
            else
            {
                InspectedWheel=true;
                if (Choice==Alone)
                    Say(Jack,"Same scorched brass as the lift winch. Something's dragging.");
                Say(Duchess,NightCast::Water);
                Say(Jack,NightCast::Wheel);
            }
            break;
        case Passage:
            if (PassageBy!=Blocked) break;
            if (HeardRequest && InspectedWheel)
            {
                Screen=ChoosePassage;
                ArrivingAtGrate=true;
                Say(Duchess,NightCast::Grate);
            }
            else Say(Jack,"That grate's stuck. Water's still getting through.");
            break;
        case Kiosk:
            Say(Service,"Welcome, contestant. Merchandise unlocks after your first broadcast.");
            Say(Jack,"Contestant. Sure."); break;
        case Desk:
            if (Scanning) Say(Registrar,"Inside the circle until the light closes. Rule one.");
            else
            {
                Scanning=true; Sound=Latch;
                Say(Registrar,Choice==Together ? "Public gate. Your two friends are queued at desk nine."
                    : "Maintenance lift. Unusual. Your labor has been noted.");
                Say(Registrar,"Registration rule one: stay inside the circle.");
                Say(Registrar,"Step out before the light closes and we begin again.");
                Say(Jack,"And if I step out twice?");
                Say(Registrar,"Then you are processed differently. Please stand still.");
            }
            break;
        default: break;
        }
    }

    bool Clear(double X, double Y) const
    {
        // Keep both feet on the quay, between the canal lip and the near pipes.
        if (Scene==Landing)
        {
            if (PassageBy!=Blocked) return X>=160 && X<=1512 && Y>=470 && Y<=762;
            if (Raising() && PuzzleTime>=RaiseSeconds && X>=852 && X<=910 && Y>=280 && Y<477) return true;
            return X>=115 && X<=1555 && Y>=477 && Y<=765;
        }
        if (Scene==Ash)
        {
            // Follow both corners of the foundation, including the stairwell.
            const double Wall=X<264 ? 216+.8*X : X<480 ? 427-.48*(X-264)
                : X<545 ? 323+.82*(X-480) : 376-.54*(X-545);
            if (Y<Wall) return false;
            // The fallen lamp lies west of its base. The bench runs diagonally
            // into the back wall, leaving the gap in the fence on its left.
            if (X>133 && X<434 && Y>477+.4*std::abs(X-260) && Y<641) return false;
            if (X>1417 && Y<std::min(406.,308+.89*(X-1417))) return false;
            // Only the planter occupies the ground. Leave a lane behind it.
            const double DX=(X-1184)/171, DY=(Y-490)/128;
            return DX*DX+DY*DY>=1;
        }
        if (Scene==Home) return X>134 && X<1555 && !(X<308 && Y>681) && !(X>1320 && Y>690)
            && Y>std::max(333.,std::abs(X-803)*.22+251);
        if (Scene==Reception)
        {
            // Lift doors and back wall, the curved counter, the terminal, both stairwells.
            if (X<120 || X>1600 || (X<300 && Y<490) || (X<560 && Y<330) || (X<850 && Y<280)) return false;
            if (X>=850 && X<1345 && Y<(X<1000 ? 417+(X-850)*.35 : 482)) return false;
            if ((X>=1345 && Y<430) || (X>1430 && Y<650)) return false;
            return !(X<380 && Y>620) && !(X>1590 && Y>600) && Y<790;
        }
        if (Scene==Crossing) return Y>319 && (X>436 || Y>540) && (X<799 || X>1028 || Y>382)
            && (X<1520 || Y<680);
        return Y>std::max(315.,.37*X-15) && (X>703 || Y>606) && (X>322 || Y<710)
            && (X<1368 || (Y>592 && Y<735)) && X<1520;
    }

    int Note() const { return int(std::floor(PuzzleTime*(1.0/.68))); }
    void Advance(SnowRescue& R, double Dt, Input I)
    {
        Sound=Silent;
        // Consume the whole frame, including on open and close. No substep
        // may advance the chapter or replay it from behind the inventory.
        if (Screen==Inventory || (I.Bag && CanInspect()))
        {
            if (!(Dt > 0.0) || !std::isfinite(Dt)) return;
            ShowGain=false;
            if (I.Bag)
            {
                Screen=Screen==Inventory ? Walk : Inventory;
                Viewing=Scene==Landing ? Page::Progress : Page::Jacket;
            }
            else if (Viewing==Page::Progress)
            {
                if (I.Alt && !I.Use && PassageBy!=Blocked)
                    Viewing=Gear.Decision()==Equipment::Offer::Declined ? Page::Jacket : Page::Oilskin;
                else if (I.Use || I.Alt) Screen=Walk;
            }
            else if (Viewing==Page::Oilskin && Gear.Decision()==Equipment::Offer::Pending)
            {
                if (I.Use!=I.Alt)
                {
                    Gear.Decide(I.Use);
                    if (I.Alt) Viewing=Page::Jacket;
                    Sound=I.Use ? Chord : Latch;
                }
            }
            else if (I.Alt && Gear.Decision()==Equipment::Offer::Accepted)
                Viewing=Viewing==Page::Oilskin ? Page::Jacket : Page::Oilskin;
            else if (I.Use)
            {
                const auto Item=Viewing==Page::Oilskin ? Equipment::Coat::Oilskin : Equipment::Coat::Jacket;
                Gear.SetEquipped(Equipment::Owner,!Gear.Equipped(Item),Item);
                Sound=Latch;
            }
            return;
        }
        if (I.Retry) { Retry(R); return; }
        if (!(Dt > 0.0) || !std::isfinite(Dt)) return;
        // Leave the desk on a fresh Continue, never on a dialogue skip or
        // an inventory action. Combat has its own input stream and clock.
        if (Halted() && I.Use && !I.Alt)
        {
            Scene=Underworks;
            Sound=Latch;
            return;
        }
        if (Scene==Underworks)
        {
            if (LeavingFloor(I)) EnterLanding(R,true);
            return;
        }
        if (!std::isfinite(I.X)) I.X = 0.0;
        if (!std::isfinite(I.Y)) I.Y = 0.0;
        // Substep large frames so movement cannot tunnel through obstacles and Echo notes cannot be skipped.
        double Rem = Dt;
        while (Rem > 1.e-12)
        {
            const double H = std::min(Rem, 0.08);
            Rem -= H;
            AdvanceStep(R, H, I);
            I.Use = I.Alt = false;
        }
    }
private:
    void AdvancePassage(SnowRescue& R,double Dt,Input I)
    {
        // Let the player finish their approach with the stick held. Walking
        // away deliberately after releasing it still cancels the interaction.
        const bool Leave=!ArrivingAtGrate && I.X*I.X+I.Y*I.Y>.04;
        if (Away())
        {
            if (I.Alt || Leave) Screen=Recalling;
            if (Screen==Scouting)
            {
                PuzzleTime=std::min(ScoutSeconds,PuzzleTime+Dt);
                if (PuzzleTime==ScoutSeconds)
                {
                    Screen=Returning;
                    Sound=High;
                    Say(Duchess,NightCast::Chain);
                }
            }
            else
            {
                PuzzleTime=std::max(0.,PuzzleTime-Dt);
                if (!PuzzleTime) Screen=Screen==Returning ? PullRing : ChoosePassage;
            }
            return;
        }
        if (Raising())
        {
            // Extend the footbridge, then walk onto it together. Only arrival
            // in the gallery commits the route and moves the retry point.
            if (PuzzleTime<RaiseSeconds)
            {
                PuzzleTime=std::min(RaiseSeconds,PuzzleTime+Dt);
                if (PuzzleTime==RaiseSeconds)
                    Say(Keeper,Screen==RaisingByRing ? "She found the old release! Mind the wet boards."
                        : "You took the weight off the brake! We thought that winch was dead.");
                return;
            }
            const double DX=std::clamp(881-R.X,-185*Dt,185*Dt);
            const double DY=DX ? 0 : -std::min(R.Y-280,185*.766*Dt);
            R.X+=DX; R.Y+=DY;
            R.Moving=true; R.Distance+=std::abs(DX)+std::abs(DY)/.766;
            R.Facing=SnowRescue::Octant8(DX,DY);
            if (R.Y<=280)
            {
                PassageBy=Screen==RaisingByRing ? Scouted : Bypassed;
                EnterLanding(R,true);
                Sound=Chord;
            }
            return;
        }
        if (Leave) { Screen=Walk; return; }
        if (I.Use && Screen==ChoosePassage)
        {
            Screen=Scouting; PuzzleTime=0; Sound=Cry;
        }
        else if (I.Alt && (Screen==ChoosePassage || Screen==PullRing))
        {
            Screen=Wind;
            Say(Jack,NightCast::Winch);
        }
        else if (Screen==Wind && I.Use) { Screen=Release; Sound=Low; }
        else if ((Screen==PullRing && I.Use) || (Screen==Release && I.Alt))
        {
            Screen=Screen==PullRing ? RaisingByRing : RaisingByBrake;
            PuzzleTime=0; Sound=Latch;
        }
        else if (Screen==Wind && I.Alt) Screen=ChoosePassage;
    }
    void AdvanceStep(SnowRescue& R, double Dt, Input I)
    {
        if (ArrivingAtGrate && I.X*I.X+I.Y*I.Y<=.04) ArrivingAtGrate=false;
        double Previous=Time;
        Time+=Dt;
        if (ShowGain && (Time>=6 || I.X || I.Y || I.Use || I.Alt)) ShowGain=false;
        Fade=std::max(0.,Fade-Dt);
        Reunion=std::max(0.,Reunion-Dt);
        R.Moving=false;
        if (Talking())
        {
            auto& Hold=Speech.front().Hold;
            Hold=std::max(0.,Hold-Dt);
            const bool Skip=I.Alt && Companion!=Unregistered;
            if (Skip) Speech.clear();
            else if (I.Use && !Reunion && !Hold) Speech.erase(Speech.begin());
            if (Scene==Reception && Registered && !Talking()) AdvanceCompanion(Skip);
            return;
        }
        if (Scene==Landing && Screen!=Walk)
        {
            AdvancePassage(R,Dt,I);
            return;
        }
        if (Screen==Decide)
        {
            if (I.Use || I.Alt)
            {
                Choice=I.Use ? Searching : Alone;
                Screen=Walk;
                Say(Jack,I.Use ? "Keep the fire going. I'll be back." : "I'm sorry. I've got to get her out of the cold.");
            }
            return;
        }
        if (Screen==Echo)
        {
            int Last=Note();
            PuzzleTime+=Dt;
            if (Last<4)
            {
                const int Now=Note();
                if (Last!=Now && Now>=0 && Now<4) Sound=Pattern[Now]?High:Low;
            }
            else if (I.Use || I.Alt)
            {
                if (int(I.Use)!=Pattern[EchoIndex])
                {
                    Sound=Wrong; ++Misses; EchoIndex=0; PuzzleTime=-.65;
                }
                else
                {
                    Sound=I.Use?High:Low;
                    if (++EchoIndex==4)
                    {
                        Choice=Replied; Screen=Walk;
                        Say(Jack,"There. Four back. Then three more, farther down the line.");
                        Say(Jack,"He's moving. I need to tell her.");
                    }
                }
            }
            return;
        }
        if (Screen==Balance)
        {
            if (I.Alt) Dial=(Dial+1)%3;
            if (I.Use) Wheels[Dial]=(Wheels[Dial]+1)%4;
            if (I.Use || I.Alt) Sound=Low;
            Powered=std::equal(Wheels.begin(),Wheels.end(),Targets);
            if (Powered)
            {
                Screen=Walk; Sound=Chord;
                Say(Jack,NightCast::Lift);
                Say(Service,"Thank you for restoring public access. Your labor has been recorded.");
            }
            return;
        }
        switch (Scene)
        {
        case Prologue:
            if (I.Use) { Go(R,Escape,284,708); Sound=Cry; }
            return;
        case Escape:
            R.Time=Time;
            if (Time>=1.72)
            {
                Go(R,Home,665,520);
                Say(Jack,NightCast::Wake);
            }
            return;
        case Stairs:
            if (I.Y>.15)
            {
                R.Advance(Dt,0,0,false,false);
                if (!R.Opening) Go(R,Tree,284,708,7);
            }
            return;
        case Tree:
        {
            using Beat = SnowRescue::Beat;
            bool Rush=R.Stage==Beat::Search && R.CanCatch() && (I.X*I.X+I.Y*I.Y)>.75*.75;
            if (Rush && !Fright) Sound=Cry;
            Fright=Rush ? 1.05 : std::max(0.,Fright-Dt);
            auto Before=R.Stage;
            R.Advance(Dt,I.X,I.Y,I.Use,I.Alt && !Fright);
            if (Before==Beat::Search && R.Stage==Beat::Calling) { Sound=Cry; Fright=0; }
            if (R.Stage==Beat::Safe && R.Time>=2.6) Go(R,Collapse,R.X,R.Y,R.Facing);
            return;
        }
        case Collapse:
            if (I.Alt || Time>=Shock) Go(R,Ash,800,650,7);
            else if (Previous<2.5 && Time>=2.5) Sound=Impact;
            return;
        case End:
            if (I.Use && Time>1.8) { Sound=Latch; Go(R,Reception,ArriveX,ArriveY); }
            return;
        case Reception:
            if (Registered) return;
            break;
        default: break;
        }
        constexpr double InvDepth = 1.0 / 0.766;
        const double MagSq = I.X*I.X + I.Y*I.Y;
        const double Speed = 185.0 * Dt / (MagSq > 1.0 ? std::sqrt(MagSq) : 1.0);
        const double X=R.X, Y=R.Y;
        const double TX=std::clamp(X+I.X*Speed,64.,1608.);
        const double TY=std::clamp(Y+I.Y*Speed*.766,246.,789.);
        if (Clear(TX,Y)) R.X=TX;
        if (Clear(R.X,TY)) R.Y=TY;
        const double DX=R.X-X, DY=(R.Y-Y)*InvDepth;
        R.Time+=Dt;
        R.Moving=DX!=0 || DY!=0;
        if (R.Moving)
        {
            R.Distance+=std::sqrt(DX*DX+DY*DY);
            R.Facing=SnowRescue::Octant8(DX,DY);
        }
        Action Id=Nearby(R);
        Still=Id==Bench && !R.Moving ? Still+Dt : 0;
        Idle=I.Use || R.Moving ? 0 : Idle+Dt;
        if (I.Use && Id!=None) { R.Moving=false; Interact(R,Id); }
        else if (Scanning) Measure(R,Dt);
    }
    void Measure(const SnowRescue& R,double Dt)
    {
        if (!InRing(R))
        {
            if (Scan>0) { Scan=0; Sound=Wrong; ++Misses; Say(Registrar,"Outside the circle. We begin again."); }
            return;
        }
        Scan+=Dt;
        if (Scan<ScanSeconds) return;
        Scanning=false; Registered=true; Sound=Chord;
        Say(Registrar,"Jack Mercer. Recorded. Thank you for standing still.");
        Say(Jack,"Who's watching all this?");
        Say(Registrar,"Audience figures are not available at your tier.");
        Say(Registrar,"Next, the companion. Hold her still.");
    }
    void AdvanceCompanion(bool Skip)
    {
        if (Companion==Unregistered)
        {
            Companion=Property;
            Sound=Latch;
            Say(Service,"One domestic animal. Recording as personal property of...");
        }
        else if (Companion==Property)
        {
            Companion=Contestant;
            Sound=Chord;
            if (Skip) return;
            Say(Duchess,NightCast::Remark,1.2);
            Say(Jack,NightCast::Reply,1.1);
            Say(Duchess,NightCast::Form);
            Say(Service,"Property entry cancelled. Duchess registered independently.");
        }
    }
};
