#include "NightExercise.h"
#include "PumpExercise.h"
#include <cassert>
#include <cstdio>
using Q=QuietNight;

static void dialogue()
{
    Q n;
    SnowRescue r;
    n.Go(r,Q::Tree,284,708);
    assert(!n.Dialogue(r));
    r.X=920; r.Y=550;
    assert(n.Dialogue(r)==&NightCast::Tree0);
    n.Advance(r,.04,{0,0,true});
    assert(n.Dialogue(r)==&NightCast::Tree1);
    n.Advance(r,1.8,{});
    assert(n.Dialogue(r)==&NightCast::Tree2);
    n.Say(Q::Jack,NightCast::Wake);
    n.Say(Q::Duchess,NightCast::Grate);
    assert(n.Dialogue(r)==&NightCast::Wake);
    n.Advance(r,.05,{0,0,true});
    assert(n.Dialogue(r)==&NightCast::Grate);
    n.Companion=Q::Contestant;
    n.Advance(r,.05,{0,0,false,true});
    assert(!n.Talking() && n.Dialogue(r)==&NightCast::Tree2);
    n.Go(r,Q::Underworks,0,0);
    n.Encounter=PumpRoom::FirstFloor();
    assert(n.Dialogue(r)==&NightCast::Mark);
    n.Encounter.State=PumpRoom::Playing;
    assert(!n.Dialogue(r));
    n.Encounter.State=PumpRoom::Lost;
    assert(n.Dialogue(r)==&NightCast::Retry);
    n.Encounter.State=PumpRoom::Won;
    assert(n.Dialogue(r)==&NightCast::Clear);
}

static void play(bool help,double dt,int expectedSteps)
{
    Q n;
    SnowRescue r;
    NightExercise test{help,!help};
    bool carried=false;
    int steps=0;
    for (double t=0;t<240;t+=dt)
    {
        ++steps;
        auto i=test.Next(n,r,dt);
        n.Advance(r,dt,i);
        if (r.Stage==SnowRescue::Beat::Safe) carried=true;
        if (n.Scene==Q::End)
        {
            assert(steps==expectedSteps);
            assert(carried && n.Dressed && n.Seen && n.Met && n.Found);
            assert(n.Choice==(help ? Q::Together : Q::Alone));
            assert(n.Tester==help && n.Powered!=help);
            printf("Chapter %s route: %.1fs\n",help?"help":"solo",t);
            n.Advance(r,dt,{0,0,false,false,true});
            assert(n.Scene==Q::Prologue && !n.Tester && !n.Found && n.Choice==Q::Unknown);
            return;
        }
    }
    fprintf(stderr,"Stuck in %d at %.1f %.1f (goal %d)\n",n.Scene,r.X,r.Y,n.Goal());
    assert(false);
}

static void courtyardWalk()
{
    Q n;
    SnowRescue r;
    n.Go(r,Q::Collapse,918,554);
    assert(!n.BehindBranches(r.Y));
    n.Advance(r,.05,{0,0,false,true});
    n.Advance(r,.05,{0,0,true});
    assert(n.Scene==Q::Ash && n.Clear(r.X,r.Y) && !n.BehindBranches(r.Y));
    // Walk from the landing spot under the low limb and out the other side.
    for (int i=0;i<10;++i) n.Advance(r,.05,{1,0});
    for (int i=0;i<38;++i) n.Advance(r,.05,{0,-1});
    assert(r.Y<390 && n.Clear(r.X,r.Y) && n.BehindBranches(r.Y));
    for (int i=0;i<10;++i) n.Advance(r,.05,{-1,0});
    assert(r.X<810);
    for (int i=0;i<38;++i) n.Advance(r,.05,{0,1});
    assert(r.Y>640 && !n.BehindBranches(r.Y));

    // Feet stop on the near side of each painted obstruction.
    for (auto [x,y,edge]:{std::array{1184,680,595}, {1490,490,350}, {544,450,344},
                         {270,468,403}, {200,688,611}})
    {
        r.X=x; r.Y=y;
        assert(n.Clear(r.X,r.Y));
        n.Advance(r,2,{0,-1});
        assert(r.Y>=edge && r.Y<edge+55 && n.Clear(r.X,r.Y));
    }
    assert(n.Clear(1460,500) && n.Clear(1180,665));
    assert(!n.Clear(1510,315) && !n.Clear(1170,462));
    n.Go(r,Q::Crossing,85,665);
    n.Found=true;
    n.Advance(r,.05,{0,0,true});
    assert(n.Scene==Q::Ash && n.Clear(r.X,r.Y) && n.Nearby(r)==Q::Fence);
    n.Advance(r,.75,{-1,0});
    assert(n.Carry() && n.BehindBranches(r.Y));
}

static void aftermath()
{
    Q n;
    SnowRescue r;
    n.Go(r,Q::Tree,820,554);
    assert(!n.ShowRuins());
    r.Stage=SnowRescue::Beat::Safe;
    r.Time=2.59;
    n.Advance(r,.04,{});
    assert(n.Scene==Q::Collapse && n.Sound==Q::Impact && n.CityFrame()==0);
    n.Advance(r,2.6,{});
    assert(n.Sound==Q::Silent && n.CityFrame()==62);
    auto skipped=n;
    auto copy=r;
    skipped.Advance(copy,.04,{0,0,false,true});
    assert(skipped.Scene==Q::Ash && skipped.CityFrame()==-1);
    n.Time=11.39;
    assert(n.CityFrame()==273);
    assert(!n.ShowRuins());
    do
    {
        n.Advance(r,.05,{});
        assert(n.ShowRuins() && n.CityFrame()==-1);
        if (n.Scene==Q::Collapse) assert(!n.BenchCatBehind(r.Y));
    } while (n.Scene==Q::Collapse);

    n.Advance(r,.05,{0,0,true}); // Dismiss the first line in the ruins.
    r.X=Q::BenchX;
    r.Y=695;
    assert(!n.BenchCatBehind(Q::BenchY-1));
    for (int i=0; i<40; ++i)
    {
        n.Advance(r,.05,{0,-1});
        assert(n.BenchCatBehind(r.Y));
    }
    assert(n.Nearby(r)==Q::Bench);
    for (int i=0; i<28; ++i) n.Advance(r,.05,{});
    n.Advance(r,.05,{0,0,true});
    assert(n.Reunion>0 && n.BenchCatBehind(r.Y));
    for (int i=0; i<8; ++i) n.Advance(r,.05,{});
    assert(n.Reunion>0 && !n.BenchCatBehind(r.Y));
    for (int i=0; i<8; ++i) n.Advance(r,.05,{});
    assert(n.Carry() && !n.Reunion && !n.BenchCatBehind(r.Y));
}

static bool starts(const char* text,const char* prefix)
{
    while (*prefix) if (*text++!=*prefix++) return false;
    return true;
}

// Both lift routes reach the same desk and keep the route through registration.
static void reception(bool help,double dt)
{
    Q n;
    SnowRescue r;
    NightExercise test{help,!help};
    bool threshold=false,entered=false,rule=false,prompted=false;
    for (double t=0;t<300 && !n.Halted();t+=dt)
    {
        auto i=test.Next(n,r,dt);
        if (n.Scene==Q::End) threshold=true;
        if (n.Scene==Q::Reception && !entered)
        {
            entered=true;
            assert(threshold && r.X==Q::ArriveX && r.Y==Q::ArriveY && !n.Scanning && !n.Registered);
        }
        if (n.Scene==Q::Reception && !n.Talking() && !n.Scanning && n.Nearby(r)==Q::Desk) prompted=true;
        // The scan only begins through an explicit action at the desk.
        if (n.Scene==Q::Reception && !n.Scanning && !n.Registered) assert(n.Scan==0);
        for (auto& line : n.Speech) rule|=line.Who==Q::Registrar && starts(line.Words,"Registration rule one");
        n.Advance(r,dt,i);
        assert(n.Scene!=Q::Reception || n.Choice==(help ? Q::Together : Q::Alone));
    }
    assert(entered && prompted && rule && n.Halted() && n.Misses==0);
    printf("Reception %s route at dt %.3f\n",help?"help":"solo",dt);
    // Nothing moves on past the stop.
    SnowRescue before=r;
    for (int k=0;k<40;++k) n.Advance(r,.05,{1,1,true,true});
    assert(n.Halted() && n.Scene==Q::Reception && r.X==before.X && r.Y==before.Y && n.Spots().Count==2);
    n.Advance(r,.05,{0,0,false,false,true});
    assert(n.Scene==Q::Prologue && n.Choice==Q::Unknown && !n.Registered);
}

static void scanRule()
{
    Q n;
    SnowRescue r;
    Q::Input use{0,0,true},reset{0,0,false,false,true};
    n.Choice=Q::Alone;
    n.Go(r,Q::End,1102,422,6);
    for (int i=0;i<200;++i) n.Advance(r,.05,{});
    assert(n.Scene==Q::End);
    n.Advance(r,.05,use);
    assert(n.Scene==Q::Reception && n.Choice==Q::Alone && n.Goal()==Q::Desk);
    r.X=Q::RingX;
    r.Y=Q::RingY-30;
    // Standing in the circle does nothing until the player begins the scan.
    for (int i=0;i<100;++i) n.Advance(r,.05,{});
    assert(n.InRing(r) && n.Nearby(r)==Q::Desk && !n.Scanning && n.Scan==0);
    n.Advance(r,.05,use);
    assert(n.Scanning && n.Talking() && n.Speech.front().Who==Q::Registrar);
    while (n.Talking()) n.Advance(r,.05,use);
    for (int i=0;i<20;++i) n.Advance(r,.05,{});
    assert(n.Scan>0 && !n.Registered);
    // Leaving the circle restarts the scan, with a spoken reminder of the rule.
    while (n.InRing(r)) n.Advance(r,.05,{0,1});
    assert(n.Scan==0 && n.Misses==1 && n.Talking() && n.Speech.back().Who==Q::Registrar);
    n.Advance(r,.05,reset);
    assert(n.Scene==Q::Reception && n.Choice==Q::Alone && !n.Scanning && !n.Talking());
    assert(r.X==Q::ArriveX && r.Y==Q::ArriveY);
    // Retry during the closing lines still restarts reception, not the chapter.
    r.X=Q::RingX;
    r.Y=Q::RingY;
    n.Advance(r,.05,use);
    while (n.Talking()) n.Advance(r,.05,use);
    // Asking on the closing tick must not register Jack and open a second scan.
    n.Scan=Q::ScanSeconds-.01;
    n.Advance(r,.05,use);
    assert(n.Scanning && !n.Registered && n.Speech.size()==1);
    while (!n.Registered) n.Advance(r,.05,{0,0,n.Talking()});
    assert(!n.Scanning);
    assert(n.Talking() && !n.Halted());
    n.Advance(r,.05,reset);
    assert(n.Scene==Q::Reception && n.Choice==Q::Alone && !n.Registered);
    n.Go(r,Q::Reception,1480,665);
    n.Advance(r,.05,use);
    assert(n.Talking() && n.Speech.front().Who==Q::Service && !n.Scanning);
}

static void companion()
{
    Q n;
    SnowRescue r;
    Q::Input use{0,0,true}, skip{0,0,false,true}, retry{0,0,false,false,true};
    n.Choice=Q::Together;
    n.Tester=n.Found=true;
    n.Go(r,Q::Reception,Q::RingX,Q::RingY);
    auto scan=[&] {
        n.Advance(r,.05,use);
        assert(n.Scanning);
        for (int i=0;i<100 && n.Companion==Q::Unregistered;++i)
            n.Advance(r,.05,n.Talking() ? use : Q::Input{});
        assert(n.Registered && !n.Scanning && n.Companion==Q::Property);
        assert(n.Talking() && n.Speech.front().Who==Q::Service);
    };
    scan();
    n.Advance(r,.05,retry);
    assert(!n.Registered && n.Companion==Q::Unregistered && !n.Talking());
    assert(n.Choice==Q::Together && n.Tester && n.Found);
    r.X=Q::RingX; r.Y=Q::RingY;
    scan();
    auto complete=[&](Q state) {
        auto walker=r;
        assert(state.Halted() && state.Registered && state.Companion==Q::Contestant);
        assert(state.Choice==Q::Together && state.Tester && state.Found);
        state.Advance(walker,2,{1,1,true,true});
        assert(state.Halted() && state.Sound==Q::Silent);
        state.Advance(walker,.05,retry);
        assert(state.Scene==Q::Prologue && !state.Registered && state.Companion==Q::Unregistered);
    };
    Q fast=n;
    fast.Advance(r,1,skip);
    assert(fast.Sound==Q::Chord);
    complete(fast);
    n.Advance(r,.05,use);
    assert(n.Companion==Q::Contestant && n.Sound==Q::Chord);
    for (auto who : {Q::Duchess,Q::Jack})
    {
        assert(n.Talking() && n.Speech.front().Who==who);
        for (auto action : {skip,retry})
        {
            Q interrupted=n;
            interrupted.Advance(r,.05,action);
            assert(interrupted.Sound==Q::Silent);
            complete(interrupted);
        }
        // Rapid Next presses still leave time to see the speaker's reaction.
        for (int i=0;i<10;++i)
        {
            n.Advance(r,.08,use);
            assert(n.Talking() && n.Speech.front().Who==who && n.Sound==Q::Silent);
        }
        n.Advance(r,1,{});
        n.Advance(r,.05,use);
    }
    assert(n.Talking() && n.Speech.front().Who==Q::Duchess);
    n.Advance(r,.05,use);
    assert(n.Talking() && n.Speech.front().Who==Q::Service);
    n.Advance(r,.05,use);
    complete(n);
}

static void jacketOwnership()
{
    using Who=Equipment::Contestant;
    Equipment gear;
    const int base=Equipment::BaseConstitution, worn=base+Equipment::JacketBonus;
    gear.SetEquipped(Who::Duchess,true);
    assert(!gear.Equipped() && gear.Constitution()==base && gear.Constitution(true)==worn);
    for (int i=0;i<2;++i)
    {
        gear.SetEquipped(Who::Jack,true);
        gear.SetEquipped(Who::Jack,true);
        gear.SetEquipped(Who::Duchess,false);
        assert(gear.Equipped() && gear.Constitution()==worn && gear.Constitution(true)==base);
        gear.SetEquipped(Who::Jack,false);
        gear.SetEquipped(Who::Jack,false);
        assert(!gear.Equipped() && gear.Constitution()==base);
    }
}

static void inventory()
{
    Q n;
    SnowRescue r;
    Q::Input bag{0,0,false,false,false,true}, retry{0,0,false,false,true};
    n.Dressed=true;
    n.Choice=Q::Alone;
    n.Go(r,Q::Reception,Q::RingX,Q::RingY);
    n.Advance(r,.05,{0,0,true});
    for (int i=0;i<200 && n.Companion!=Q::Property;++i)
    {
        n.Advance(r,.05,bag);
        assert(n.Screen==Q::Walk);
        if (n.Talking()) n.Advance(r,.05,{0,0,true});
    }
    assert(n.Companion==Q::Property);
    n.Advance(r,.05,bag);
    assert(n.Screen==Q::Walk && n.Talking());
    n.Advance(r,.05,{0,0,false,true}); // Skip straight to the clerk's card.
    assert(n.Halted());
    const auto* Clerk=n.Dialogue(r);
    assert(Clerk && Clerk->Words && !n.Gear.Equipped());
    const double time=n.Time;
    auto before=r;
    n.Advance(r,.5,bag);
    assert(n.Screen==Q::Inventory && !n.Gear.Equipped());
    n.Advance(r,3,{1,1,false,true,true});
    assert(n.Screen==Q::Inventory && !n.Gear.Equipped());
    n.Advance(r,1,{1,1,true});
    assert(n.Gear.Equipped());
    n.Advance(r,.5,bag);
    assert(n.Halted() && n.Screen==Q::Walk && n.Time==time && n.Choice==Q::Alone);
    assert(n.Dialogue(r) && n.Dialogue(r)!=Clerk);
    assert(r.X==before.X && r.Y==before.Y && r.Time==before.Time && r.Facing==before.Facing);
    n.Advance(r,.05,{});
    assert(n.Time>time);
    n.Advance(r,.05,bag);
    assert(n.Screen==Q::Inventory && n.Gear.Equipped());
    n.Advance(r,.05,bag);
    n.Advance(r,.05,retry);
    assert(n.Scene==Q::Prologue && !n.Gear.Equipped());
}

static void equipmentRoute(bool help)
{
    Q n;
    SnowRescue r;
    NightExercise route{help,!help};
    for (int i=0;i<6000 && route.Jacket!=NightExercise::Finished;++i)
        n.Advance(r,.05,route.Next(n,r,.05));
    assert(route.Jacket==NightExercise::Finished && route.StayedPaused);
    assert(n.Screen==Q::Walk && n.Halted() && n.Time>route.PausedAt && n.Gear.Equipped());
}

static void underworks(bool help)
{
    Q n;
    SnowRescue r;
    NightExercise route{help,!help};
    for (int i=0;i<6000 && n.Scene!=Q::Underworks;++i)
    {
        // The maintenance route leaves the jacket stowed at the desk.
        if (!help && n.Halted()) n.Advance(r,.08,{0,0,true});
        else n.Advance(r,.08,route.Next(n,r,.08));
    }
    auto entry=[&] {
        assert(n.Scene==Q::Underworks && n.Registered && n.Companion==Q::Contestant && !n.Talking());
        assert(n.Choice==(help ? Q::Together : Q::Alone) && n.Powered!=help && n.Tester==help);
        assert(n.Gear.Equipped()==help && n.Gear.Constitution()==(help ? 14 : 12));
        assert(n.Encounter.IsStory() && n.Encounter.State==PumpRoom::Arrival);
        assert(!n.Encounter.Time && n.Encounter.Health==PumpRoom::MaxHealth && n.Encounter.Alive()==2);
    };
    entry();
    n.Encounter.Advance(.08,{0,0,false,false,true});
    n.Encounter.Advance(90,{});
    assert(n.Encounter.State==PumpRoom::Lost);
    n.Advance(r,.08,{0,0,false,false,true});
    entry();
    printf("Underworks %s lift: two contestants, Constitution %d after retry\n",
        help ? "public" : "maintenance",n.Gear.Constitution());
}

static void landing(bool help)
{
    Q n;
    SnowRescue r;
    NightExercise route{help,!help};
    const Q::Input use{0,0,true}, retry{0,0,false,false,true};
    for (int tick=0; tick<6000 && n.Scene!=Q::Underworks; ++tick)
        n.Advance(r,.08,!help && n.Halted() ? use : route.Next(n,r,.08));
    assert(n.Scene==Q::Underworks);
    auto& room=n.Encounter;
    PumpExercise fight;
    bool lost=false;
    for (int tick=0; tick<1500 && room.State!=PumpRoom::Won; ++tick)
    {
        lost |= room.State==PumpRoom::Lost;
        n.Advance(r,.08,use);
        assert(n.Scene==Q::Underworks);
        room.Advance(.08,fight.Next(room,.08));
    }
    assert(lost && room.State==PumpRoom::Won);
    n.Advance(r,5,{1,1,false,true});
    assert(n.Scene==Q::Underworks);
    Q replay=n;
    replay.Advance(r,.08,retry);
    assert(replay.Scene==Q::Underworks && replay.Encounter.State==PumpRoom::Arrival);
    assert(replay.Gear.Equipped()==help && replay.Companion==Q::Contestant);
    Q practice=n;
    practice.Encounter=PumpRoom();
    practice.Encounter.State=PumpRoom::Won;
    practice.Advance(r,.08,use);
    assert(practice.Scene==Q::Underworks);

    n.Advance(r,.08,use);
    assert(n.Scene==Q::Landing && n.Clear(r.X,r.Y) && !r.Opening && !r.Distance);
    assert(n.Registered && n.Companion==Q::Contestant && n.Carry() && !n.Halted());
    assert(n.Choice==(help ? Q::Together : Q::Alone) && n.Powered!=help && !room.Scrap);
    assert(n.Gear.Equipped()==help && n.Gear.Constitution()==(help ? 14 : 12));
    const auto spawn=r;
    n.Advance(r,12,{1,-1});
    assert(r.X>1500 && r.Y<500 && n.Clear(r.X,r.Y) && !r.Moving);
    n.Advance(r,12,{-1,1});
    assert(r.X<160 && r.Y>730 && n.Clear(r.X,r.Y) && !r.Moving);
    n.Advance(r,.08,retry);
    assert(n.Scene==Q::Landing && r.X==spawn.X && r.Y==spawn.Y && !r.Distance);
    printf("Landing via %s, Constitution %d, both contestants and walk bounds passed\n",
        help ? "public gate" : "maintenance lift",n.Gear.Constitution());
}

static void investigation()
{
    const Q::Input use{0,0,true}, skip{0,0,false,true}, retry{0,0,false,false,true};
    for (bool publicGate:{false,true}) for (bool keeperFirst:{false,true})
    {
        Q n;
        SnowRescue r;
        n.Choice=publicGate ? Q::Together : Q::Alone;
        n.Found=n.Registered=true;
        n.Companion=Q::Contestant;
        n.EnterLanding(r);
        auto approach=[&](Q::Action target) {
            for (auto spot:n.Spots()) if (spot.Id==target)
            {
                n.Advance(r,std::abs(spot.X-r.X)/Q::WalkSpeed,{spot.X>r.X?1.:-1.,0});
                n.Advance(r,std::abs(spot.Y-r.Y)/(Q::WalkSpeed*.766),{0,spot.Y>r.Y?1.:-1.});
            }
            assert(n.Nearby(r)==target && n.Clear(r.X,r.Y));
            n.Advance(r,.08,use);
            assert(n.Talking());
        };
        assert(n.Goal()==(publicGate ? Q::Resident : Q::Waterwheel));
        approach(Q::Passage);
        n.Advance(r,.08,skip);
        assert(!n.HeardRequest && !n.InspectedWheel);
        for (bool first:{true,false})
        {
            const bool keeper=first==keeperFirst;
            const auto target=keeper ? Q::Resident : Q::Waterwheel;
            approach(target);
            // Each history adds context to just one exchange. The essential
            // conversation still follows, including the change of speaker.
            if (keeper==publicGate)
            {
                assert(n.Speech.front().Who==(keeper ? Q::Keeper : Q::Jack));
                n.Advance(r,.08,use);
            }
            assert(n.Speech.front().Who==(keeper ? Q::Keeper : Q::Duchess));
            n.Advance(r,.08,use);
            assert(n.Speech.front().Who==Q::Jack);
            if (first) n.Advance(r,.08,skip);
            else while (n.Talking()) n.Advance(r,.08,use);
            assert(!n.Talking() && n.HeardRequest==(keeper || !first) && n.InspectedWheel==(!keeper || !first));
            const auto next=first ? (keeper ? Q::Waterwheel : Q::Resident) : Q::Passage;
            assert(n.Goal()==next);
            approach(target);
            assert(n.Speech.size()==1);
            n.Advance(r,.08,retry);
            assert(!n.Talking() && n.Scene==Q::Landing && n.Goal()==next);
        }
        approach(Q::Passage);
        n.Advance(r,.08,use);
        assert(!n.Talking() && n.Goal()==Q::Passage && n.Scene==Q::Landing);
    }
    printf("Settlement investigation passed (both orders, both histories, skip, repeat and retry)\n");
}

static void servicePassage()
{
    const Q::Input use{0,0,true}, alt{0,0,false,true}, retry{0,0,false,false,true};
    for (bool help:{true,false}) for (bool mechanical:{true,false})
    {
        Q n;
        SnowRescue r;
        n.Choice=help ? Q::Together : Q::Alone;
        n.Found=n.Registered=n.HeardRequest=n.InspectedWheel=true;
        n.Companion=Q::Contestant;
        n.EnterLanding(r);
        auto inspect=[&]() {
            NightExercise walk;
            for (int i=0;i<200 && !n.Talking();++i) n.Advance(r,.08,walk.Next(n,r,.08));
            assert(n.Talking() && n.Nearby(r)==Q::Passage && n.Speech.front().Voice==&NightCast::Grate);
            // Dismissing the line while still holding the approach direction
            // must leave both choices available. A fresh move cancels below.
            n.Advance(r,.08,{.9,.08,false,true});
            n.Advance(r,.08,{.9,.08});
            assert(n.Screen==Q::ChoosePassage && !n.Clear(881,380));
        };
        inspect();
        n.Advance(r,.8,use);
        assert(n.Away() && !n.Carry() && n.PuzzleTime>0);
        n.Advance(r,1,alt);
        assert(n.Carry() && n.Screen==Q::ChoosePassage && !n.Talking());
        n.Advance(r,.08,alt);
        assert(n.Talking() && n.Speech.front().Who==Q::Jack);
        n.Advance(r,.08,use);
        n.Advance(r,.08,use);
        assert(n.Screen==Q::Release);
        n.Advance(r,1.5,{0,1});
        assert(n.Screen==Q::Walk && n.Nearby(r)==Q::None && n.Carry());
        inspect();
        if (mechanical)
        {
            // Walking away recalls her even before the first leap lands.
            n.Advance(r,.4,use);
            n.Advance(r,2,{0,1});
            assert(n.Carry() && n.Screen==Q::Walk && n.Nearby(r)==Q::None);
            inspect();
            // A finished scout can still be abandoned at the chain.
            n.Advance(r,2,use);
            n.Advance(r,2,alt);
            assert(n.Screen==Q::PullRing && n.Carry());
            n.Advance(r,.08,alt);
            n.Advance(r,.08,alt);
            n.Advance(r,.08,use);
            assert(n.Screen==Q::Release);
            n.Advance(r,.08,alt);
        }
        else
        {
            n.Advance(r,2,use);
            assert(n.Away() && n.Talking() && n.Speech.front().Voice==&NightCast::Chain);
            n.Advance(r,1,use);
            assert(n.Away() && n.Screen==Q::Returning);
            n.Advance(r,3,{});
            assert(n.Carry() && n.Screen==Q::PullRing && n.PassageBy==Q::Blocked);
            n.Advance(r,.08,use);
        }
        assert(n.Raising() && !n.Clear(881,380));
        n.Advance(r,2,{});
        assert(n.Clear(881,380) && n.Talking() && n.Speech.front().Who==Q::Keeper);
        n.Advance(r,.08,use);
        for (int i=0;i<40 && r.Y>=477 && n.Raising();++i) n.Advance(r,.08,{});
        assert(n.Raising() && n.Carry() && n.Clear(r.X,r.Y));
        auto interrupted=n; auto feet=r;
        interrupted.Advance(feet,.08,retry);
        assert(interrupted.Carry() && interrupted.Screen==Q::Walk && interrupted.Goal()==Q::Passage);
        assert(!interrupted.Clear(881,380) && interrupted.Clear(feet.X,feet.Y));
        n.Advance(r,2,{});
        assert(n.PassageBy==(mechanical ? Q::Bypassed : Q::Scouted) && n.Carry());
        assert(n.Goal()==Q::None && !n.Nearby(r) && n.Choice==(help ? Q::Together : Q::Alone));
        const auto arrival=r;
        n.Advance(r,.5,{1,0,true});
        assert(r.Moving && !n.Talking() && !n.Encounter.Scrap);
        n.Advance(r,.08,retry);
        assert(r.X==arrival.X && r.Y==arrival.Y && n.Goal()==Q::None && n.Carry());
    }
    printf("Service passage passed (both lifts, recall, walk away, both solutions, interrupted crossing)\n");
}

static void independentProgress()
{
    const Q::Input use{0,0,true}, alt{0,0,false,true}, retry{0,0,false,false,true}, bag{0,0,false,false,false,true};
    const Progression fight{{60,0},{40,0}};
    for (int xp:{99,100,101})
    {
        const Progression::Record record{60,xp-60};
        assert(record.Level()==(xp<100 ? 1 : 2) && record.Next()==(xp<100 ? 100 : 200));
        assert(record.GainedLevel()==(xp>=100));
    }
    for (bool mechanical:{true,false})
    {
        Q n;
        SnowRescue r;
        n.Scene=Q::Underworks;
        n.Registered=n.Found=true;
        n.Companion=Q::Contestant;
        n.Encounter=PumpRoom();
        n.Encounter.State=PumpRoom::Won;
        n.Advance(r,.08,use);
        assert(n.Progress()==Progression{} && n.Scene==Q::Underworks);
        n.Advance(r,.08,retry);
        n.Encounter.State=PumpRoom::Won;
        assert(n.Progress()==Progression{});
        n.Advance(r,.08,use);
        assert(n.ShowGain && n.Progress()==fight);
        n.Advance(r,.01,alt);
        assert(!n.ShowGain && n.Progress()==fight);
        n.Advance(r,.08,bag);
        const auto time=n.Time;
        n.Advance(r,2,{1,0,false,false,true});
        assert(n.Screen==Q::Inventory && n.Time==time && n.Progress()==fight);
        n.Advance(r,1,use);
        assert(n.Screen==Q::Walk && !n.Gear.Equipped());

        NightExercise route;
        route.Mechanical=mechanical;
        bool recalled=false, interrupted=false;
        for (int tick=0;tick<1500 && n.PassageBy==Q::Blocked;++tick)
        {
            assert(n.Progress()==fight);
            auto input=route.Next(n,r,.08);
            if (!recalled && n.Screen==Q::ChoosePassage && !n.Talking()) input=use;
            if (!recalled && n.Away() && n.PuzzleTime>.4)
            {
                n.Advance(r,.08,bag);
                assert(n.Screen==Q::Scouting);
                input=alt;
                recalled=true;
            }
            if (!interrupted && n.Raising() && r.Y<410)
            {
                input=retry;
                interrupted=true;
            }
            n.Advance(r,.08,input);
        }
        const Progression earned=mechanical ? Progression{{60,40},{40,0}} : Progression{{60,20},{40,60}};
        assert(recalled && interrupted && n.ShowGain && n.Progress()==earned);
        assert(n.Progress().Jack.GainedLevel()==mechanical && n.Progress().Duchess.GainedLevel()!=mechanical);
        n.Advance(r,.01,use);
        assert(!n.ShowGain);
        for (auto input:{use,bag,alt,use,retry,use})
        {
            n.Advance(r,.08,input);
            assert(n.Progress()==earned && !n.ShowGain && !n.Gear.Equipped());
        }
    }
    printf("Independent progress passed (threshold, practice, recall, crossing retry, skip, both solutions)\n");
}

static void galleryEquipment()
{
    using Offer=Equipment::Offer;
    constexpr auto oil=Equipment::Coat::Oilskin;
    const Q::Input use{0,0,true}, alt{0,0,false,true}, bag{0,0,false,false,false,true};
    for (auto solution:{Q::Scouted,Q::Bypassed})
    {
        Q n;
        SnowRescue r;
        n.Found=n.Registered=true;
        n.Companion=Q::Contestant;
        n.EnterLanding(r);
        auto press=[&](Q::Input i){ n.Advance(r,.25,i); };
        press(bag); press(alt);
        assert(n.Screen==Q::Walk && n.Gear.Decision()==Offer::Pending);
        n.Gear.SetEquipped(Equipment::Owner,true,oil);
        assert(n.Gear.Constitution()==12);
        const bool jacket=solution==Q::Scouted;
        n.Gear.SetEquipped(Equipment::Owner,jacket);
        n.PassageBy=solution;
        n.EnterLanding(r,true);
        auto xp=n.Progress();
        press(alt); // Dismiss the award, then put off the decision.
        const auto time=n.Time;
        press(bag); press(alt);
        assert(n.Viewing==Q::Page::Oilskin && n.Gear.Constitution(true,oil)==16);
        press({1,0,true,true}); press(bag);
        assert(n.Time==time && n.Screen==Q::Walk && n.Gear.Decision()==Offer::Pending);
        press(bag); press(alt);
        Q refused=n;
        refused.Advance(r,.25,alt);
        refused.Gear.Decide(true);
        refused.Gear.SetEquipped(Equipment::Owner,true,oil);
        assert(refused.Gear.Decision()==Offer::Declined && refused.Viewing==Q::Page::Jacket);
        assert(refused.Gear.Constitution()==(jacket ? 14 : 12) && refused.Progress()==xp);
        press(use);
        assert(n.Gear.Decision()==Offer::Accepted && n.Gear.Equipped()==jacket && !n.Gear.Equipped(oil));
        n.Gear.SetEquipped(Equipment::Contestant::Duchess,true,oil);
        assert(!n.Gear.Equipped(oil));
        for (int i=0;i<2;++i)
        {
            press(use);
            n.Gear.SetEquipped(Equipment::Owner,true,oil);
            n.Gear.SetEquipped(Equipment::Contestant::Duchess,false,oil);
            assert(!n.Gear.Equipped() && n.Gear.Equipped(oil) && n.Gear.Constitution()==16);
            assert(n.Gear.Constitution(true,oil)==12 && n.Gear.Constitution(true)==14);
            press(alt); press(use);
            assert(n.Gear.Equipped() && !n.Gear.Equipped(oil) && n.Gear.Constitution()==14);
            press(alt); press(use); press(use);
            assert(n.Gear.Constitution()==12 && n.Progress()==xp && !n.Encounter.Scrap);
        }
        press(use); press(bag); press({0,0,false,false,true});
        assert(n.Gear.Equipped(oil) && n.Gear.Constitution()==16 && n.Progress()==xp);
    }
    printf("Gallery equipment passed (defer, decline, accept, ownership, swap, retry)\n");
}

static void privateReactions()
{
    using Reaction=AudienceHistory::Reaction;
    const Q::Input use{0,0,true}, skip{0,0,false,true}, retry{0,0,false,false,true};
    for (bool help:{true,false})
    {
        Q opening;
        SnowRescue feet;
        NightExercise route{help,!help};
        for (int tick=0;tick<6000 && opening.Scene!=Q::Underworks;++tick)
            opening.Advance(feet,.08,route.Next(opening,feet,.08));
        assert(opening.Scene==Q::Underworks && !opening.Achievement());
        const auto before=opening.Audiences();
        assert(before.Jack.Crossing==(help ? Reaction::Sympathy : Reaction::Disapproval));
        assert(before.Duchess.Crossing==(help ? Reaction::Concern : Reaction::Relief));
        assert(before.Jack.Lift==(help ? Reaction::None : Reaction::Admiration));
        assert(before.Duchess.Lift==Reaction::None);
        assert(before.Jack.Passage==Reaction::None && before.Duchess.Passage==Reaction::None);
        auto practice=opening;
        practice.Encounter=PumpRoom();
        practice.Encounter.State=PumpRoom::Won;
        practice.Advance(feet,.08,use);
        assert(practice.Audiences()==before && !practice.Achievement() && !practice.Announcement());

        for (bool mechanical:{true,false})
        {
            auto n=opening;
            auto r=feet;
            n.Encounter.State=PumpRoom::Won;
            n.Advance(r,.08,use);
            NightExercise passage;
            passage.Mechanical=mechanical;
            for (int tick=0;tick<1200 && n.PassageBy==Q::Blocked;++tick)
            {
                assert(n.Audiences()==before && !n.Achievement() && !n.Announcement());
                n.Advance(r,.08,passage.Next(n,r,.08));
            }
            auto earned=before;
            earned.Jack.Passage=mechanical ? Reaction::Admiration : Reaction::Amusement;
            if (!mechanical) earned.Duchess.Passage=Reaction::Delight;
            assert(n.Audiences()==earned && n.Achievement() && n.Announcement());
            assert(n.Dialogue(r)==(mechanical ? &NightCast::BrakeAward : &NightCast::ScoutAward));
            for (auto dismiss:{use,skip,retry,Q::Input{}})
            {
                auto again=n;
                auto spawn=r;
                again.Advance(spawn,.08,dismiss);
                if (!dismiss.Use && !dismiss.Alt && !dismiss.Retry) again.Advance(spawn,6,{});
                assert(!again.Announcement());
                for (auto input:{use,retry,skip,use})
                {
                    again.Advance(spawn,.08,input);
                    assert(again.Achievement() && !again.Announcement() && again.Audiences()==earned);
                }
            }
        }
    }
    printf("Private reactions passed (both openings, both passages, practice, skip, timeout and retry)\n");
}

int main()
{
    privateReactions();
    galleryEquipment();
    independentProgress();
    servicePassage();
    investigation();
    landing(true);
    landing(false);
    underworks(true);
    underworks(false);
    dialogue();
    jacketOwnership();
    inventory();
    equipmentRoute(true);
    equipmentRoute(false);
    companion();
    courtyardWalk();
    aftermath();
    struct Case { double dt; int help, solo; };
    for (auto c : {Case{.08, 1928, 1426}, Case{1./24, 3653, 2694}, Case{1./60, 9070, 6689}})
    {
        play(true,c.dt,c.help);
        play(false,c.dt,c.solo);
    }
    Q n;
    SnowRescue r;
    Q::Input use{0,0,true},alt{0,0,false,true},reset{0,0,false,false,true};
    n.Go(r,Q::Home,1536,522);
    n.Advance(r,.05,use);
    assert(n.Scene==Q::Home && n.Talking());
    n.Seen=true;
    n.Advance(r,.05,use);
    n.Advance(r,.05,use);
    assert(n.Scene==Q::Home && !n.Dressed);
    n.Go(r,Q::Stairs,284,708);
    for(int i=0;i<200;++i) n.Advance(r,.05,{});
    assert(r.EntryFrame()==0 && n.Scene==Q::Stairs);
    n.Go(r,Q::Tree,915,554);
    for(int i=0;i<800;++i) n.Advance(r,.05,{});
    assert(n.Scene==Q::Tree);
    n.Advance(r,.05,{1,0,false,true});
    assert(n.Fright && r.Stage==SnowRescue::Beat::Search);
    n.Go(r,Q::Collapse,918,554);
    n.Advance(r,.05,reset);
    assert(n.Scene==Q::Tree && !n.Carry());
    n.Go(r,Q::Ash,1388,262);
    n.Advance(r,.05,use);
    n.Advance(r,.05,use);
    assert(!n.Found && n.Scene==Q::Ash && n.Talking());
    n.Found=true;
    n.Choice=Q::Searching;
    n.Go(r,Q::Ash,545,395);
    n.Advance(r,.05,use);
    for(int i=0;i<60;++i) n.Advance(r,.05,{});
    n.Advance(r,.05,alt);
    assert(n.Misses==1 && n.EchoIndex==0 && n.Choice==Q::Searching);
    n.Advance(r,.05,reset);
    assert(n.Screen==Q::Walk && n.Found && n.Goal()==Q::Pipe);
    n.Go(r,Q::Crossing,1470,348);
    n.Advance(r,.05,use);
    assert(n.Scene==Q::Crossing);
    n.Choice=Q::Alone;
    n.Go(r,Q::Station,1102,422);
    n.Advance(r,.05,use);
    assert(n.Scene==Q::Station && !n.Powered && n.Goal()==Q::Motor);
    for (bool pass:{true,false})
    {
        Q station;
        station.Choice=pass ? Q::Together : Q::Alone;
        station.Diagram=true;
        station.Go(r,Q::Station,1356,586);
        if (!pass)
        {
            station.Advance(r,.05,use);
            assert(station.Screen==Q::Balance);
            for (int i=0;i<3;++i)
            {
                if (i) station.Advance(r,.05,alt);
                for (int j=0;j<Q::Targets[i];++j) station.Advance(r,.05,use);
            }
            assert(station.Powered && station.Speech.front().Voice==&NightCast::Lift);
            station.Advance(r,.05,use);
            assert(station.Talking() && station.Speech.front().Voice && station.Speech.front().Who==Q::Service);
            station.Advance(r,.05,use);
        }
        assert(station.Goal()==Q::Lift && station.Nearby(r)==Q::Panel);
        for(int j=0;j<30 && station.Nearby(r)!=Q::Lift;++j)
            station.Advance(r,.08,{-1,-.78});
        station.Advance(r,.05,use);
        assert(station.Scene==Q::End);
    }
    scanRule();
    for (double dt : {.08,1./24,1./60}) { reception(true,dt); reception(false,dt); }
    return 0;
}
