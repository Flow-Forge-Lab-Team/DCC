#include "UnderworksDriver.h"

static void TestPawContact()
{
    using Sound=Spillway::PawSound;
    for (bool Pair:{false,true})
    {
        PumpGallery G;
        for (auto& E:G.Mobs) E.Life=0;
        auto& A=G.Mobs[2];
        auto& B=G.Mobs[3];
        A={{805,444},.8};
        B={{804,453},.8};
        for (int Hit=1; Hit<=3; ++Hit)
        {
            G.Cat.At={695,444};
            A.Pulse=B.Pulse=.8;
            int Before=A.Life;
            bool Bonus=Pair && Hit==3;
            auto Expected=Bonus ? Sound::Accent : Hit==2 ? Sound::Swipe : Sound::Tap;
            for (int I=0; I<11; ++I)
            {
                // A third hunter pulses behind her as she lands the last swipe.
                if (I==3 && Hit==3) G.Mobs[4]={{642,444},.01};
                G.Advance(.05,{},{{1,0},I==0},Pair);
                assert(G.Paw==(I==3 ? Expected : Sound::Silent));
                if (I==3 && Hit==3)
                {
                    assert(G.Cat.Hurt && !G.Cat.Streak);
                    G.Defeated=true;
                    Equipment Bag;
                    G.Play(.05,{},{},Pair,false,false,Bag);
                    assert(G.Paw==Sound::Silent);
                    break;
                }
            }
            assert(A.Life==Before-1-int(Bonus) && B.Life==A.Life);
        }
    }
    Spillway Miss;
    Miss.Cat.Streak=2;
    for (auto& E:Miss.Mobs) E.Life=0;
    for (int I=0; I<12; ++I)
    {
        Miss.Advance(.05,{},{{1,0},I==0},true);
        assert(Miss.Paw==Sound::Silent);
    }
    assert(!Miss.Cat.Streak);
}

static void TestIntakeJet()
{
    PumpGallery R;
    Equipment Bag;
    R.Enter(false,{});
    R.Live=true;
    R.Jack.At=R.Valve(false);
    R.Cat.At=R.Valve(true);
    for (auto& E:R.Mobs) E.Life=0;
    auto& Near=R.Mobs[1];
    auto& Far=R.Mobs[2];
    Near={{1150,638},4};
    Far={{500,638},4};
    R.Mobs[3]={{760,R.Jet(760)-65},4};
    // Player two releases the right valve. Capture the visible positions
    // before pursuit moves the hunters on the same tick.
    assert(R.Caught()==2 && !R.InJet(R.Mobs[3].At));
    R.Play(.05,{}, {},true,false,true,Bag);
    assert(R.InJet(R.Mobs[3].At)); // Walked in one tick too late.
    assert(R.Interval && R.Clever==1 && R.FromRight && R.Swept(1) && R.Swept(2) && !R.Swept(3));
    assert(R.Pickup[1].X==1150 && R.Pickup[2].X==500 && R.JetAge(1150)<0);
    // Both hunters stay grounded until the arc lands on the tile.
    for (int I=0; I<3; ++I) R.Play(.05,{}, {},true,false,false,Bag);
    assert(R.JetFrame()==4 && R.CurrentFrame()==-1);
    assert(R.Crest()<0 && R.JetAge(1400)<0);
    R.Play(.05,{}, {},true,false,false,Bag);
    assert(R.CurrentFrame()==0);
    for (int I=0; I<4; ++I) R.Play(.05,{}, {},true,false,false,Bag);
    assert(R.Carried(1).Feet.X<1150 && R.Carried(1).Height>0 && !R.Carried(2).Phase);
    for (int I=0; I<27; ++I) R.Play(.05,{}, {},true,false,false,Bag);
    assert(R.Live && R.Seal==1 && !R.Spray && !R.Swept(2));
    // A weak release followed by a combat clear is still a miss.
    R.Enter(false,{});
    R.Live=true;
    R.Jack.At=R.Valve(false);
    for (auto& E:R.Mobs) E.Life=0;
    Near={{530,638},4};
    R.Play(.05,{}, {},false,true,false,Bag);
    assert(R.Spray && !R.FromRight && R.Live && Near.Life && !R.Swept(1));
    auto Weak=R;
    Weak.Spray=Weak.Refill-Weak.Flight;
    assert(Weak.CurrentFrame()==39);
    Weak.Spray=.001;
    assert(Weak.CurrentFrame()==77);
    Near.Life=0;
    R.Play(.05,{}, {},false,false,false,Bag);
    assert(R.Interval && !R.Clever && !R.Swept(1));

    // On the last seal the exit can be used before the rush subsides.
    R.Enter(false,{});
    R.Seal=2;
    R.Populate();
    R.Jack.At=R.Valve(false);
    R.Cat.At=R.Arch;
    Near.At={623,585};
    Far.At={614,627};
    R.Play(.05,{}, {},true,true,false,Bag);
    assert(R.Cleared && R.Swept(1) && !R.FromRight && R.Progress.Badges==1);
    for (int I=0; I<12; ++I) R.Play(.05,{}, {},true,false,false,Bag);
    auto A=R.Carried(1), B=R.Carried(2);
    assert(A.Feet.X>623 && B.Feet.X>614 && B.Feet.Y-B.Height>A.Feet.Y-A.Height+40);
    R.Play(.05,{}, {},true,false,true,Bag);
    assert(R.Zone==R.Nursery && !R.Spray && !R.Swept(1));
}

static void TestPuffball()
{
    using G=PumpGallery;
    Equipment Bag;
    for (bool Pair:{false,true}) for (int Hz:{30,60,120})
    {
        G R;
        R.Enter(false,{Drainage::Cold,Drainage::Missing,false,1});
        auto& Cap=R.Mobs[5];
        // Rolling 250 ms before release used to lose credit by six units.
        for (int J=0; J<Hz*5 && !R.Spores; ++J)
        {
            bool Use;
            auto I=DriveUnderworks(R,Use);
            if (Cap.Pulse<=.251) I={{0,1},false,!R.Jack.Rest};
            R.Play(1./Hz,I,{},Pair,false,false,Bag);
        }
        assert(R.Jack.Dodge && R.Gap(R.Jack.At,Cap.At)>236 && R.Clever==1 && R.Scattered);
        for (int I=1; I<10; ++I) if (R.Scattered&(1<<I))
        {
            assert(R.Gap(Cap.At,R.Pickup[I])<=R.Radius(5));
            auto Later=R;
            Later.Play(.32,{},{},Pair,false,false,Bag);
            auto Toss=Later.Tossed(I);
            assert(Toss.Height>0 && R.Floor(Toss.Feet) && R.Gap(Cap.At,Toss.Feet)>R.Gap(Cap.At,R.Pickup[I]));
        }
    }
    // Only a human Duchess can set the lure. It belongs to this hunter
    // and this windup, even if somebody interrupts the cap and tries again.
    enum Scenario { Human, Companion, Escape, Dead, Reset, Empty };
    for (auto Case:{Human,Companion,Escape,Dead,Reset,Empty})
    {
        G R;
        R.Enter(false,{Drainage::Cold,Drainage::Missing,false,1});
        R.Live=true;
        auto& Cap=R.Mobs[5];
        Cap.Pulse=.14;
        R.Cat.At=R.Mobs[1].At=Cap.At;
        R.Play(.02,{},{},Case!=Companion,false,false,Bag);
        assert(bool(R.Baited)==(Case!=Companion));
        R.Cat.At={1304,635};
        if (Case==Escape) R.Mobs[1].At=R.Cat.At;
        if (Case==Dead) R.Mobs[1].Life=0;
        if (Case==Empty) for (int I=1; I<10; ++I) if (I!=5) R.Mobs[I].Life=0;
        if (Case==Reset) { Cap.Interrupt(2); R.Play(.02,{},{},true,false,false,Bag); }
        Cap.Pulse=.01;
        R.Play(.02,{},{},true,false,false,Bag);
        assert(!R.Baited && R.Scattered==(Case==Human ? 1<<1 : 0) && R.Clever==int(Case==Human));
        if (Case==Empty)
        {
            for (int I=0; I<240 && R.Live; ++I)
            {
                bool Use;
                R.Play(1./60,DriveUnderworks(R,Use),{},false,false,false,Bag);
            }
            assert(!Cap.Life && R.Interval && !R.Clever);
        }
    }
    // A linked hit interrupts the whole pack, including a runner that
    // already picked a landing spot out of reach of either attack.
    G R;
    R.Enter(false,{Drainage::Cold,Drainage::Missing,false,1});
    R.Live=true;
    R.Hunters=R.Runners;
    R.Jack.At={670,550};
    R.Cat.At={859,550};
    R.Mobs[1]={{754,550},3};
    auto& Runner=R.Mobs[2];
    Runner={{870,391},.65};
    R.Play(.05,{{1,0},true},{{-1,0},true},true,false,false,Bag);
    assert(Runner.Landing.X);
    for (int I=0; I<4; ++I) R.Play(.05,{},{},true,false,false,Bag);
    assert(R.Links && !Runner.Landing.X && Runner.Pulse>1.7);
}

static void TestCounterweights()
{
    using G=PumpGallery;
    Equipment Bag;
    Drainage Start;
    Start.Rooms=2;
    // Winning at the stairs must not let a second player go through a moving gate.
    G Fight;
    Fight.Enter(false,Start,true);
    Fight.Seal=2;
    Fight.Populate();
    for (auto& E:Fight.Mobs) E.Life=0;
    Fight.Resolve(1./60,true,false);
    assert(Fight.Cleared && Fight.Available(G::Arch,true)==G::None);
    assert(!Fight.SealStrike && Fight.GateLift()==2 && !Fight.Progress.Badges);
    Fight.Jack.At=Fight.Cat.At=G::Arch;
    Fight.Play(G::Tension,{},{},true,true,true,Bag);
    assert(Fight.GateLift()==2 && Fight.Zone==G::Scales);
    Fight.Play(G::Descent/2,{},{},true,false,true,Bag);
    assert(std::abs(Fight.GateLift()-2.5)<.001 && !Fight.DoorOpen());
    Fight.Kit=true;
    Fight.Play(2,{},{},true,true,true,Bag);
    Fight.Kit=false;
    assert(!Fight.DoorOpen());
    Fight.Play(G::Descent/2+.01,{},{},true,false,false,Bag);
    assert(Fight.GateLift()==3 && Fight.DoorOpen());
    for (bool Cat:{false,true})
    {
        G Exit=Fight;
        Exit.Play(.01,{},{},true,!Cat,Cat,Bag);
        assert(Exit.Zone==G::Confluence && Exit.Progress.Rooms==3);
    }
    // The last two units of a short charge used to count only at high FPS.
    // The lane stops short in the other case, even though its bearing is good.
    for (double Dt:{1./120,1./60,1./30,.08,.51}) for (int X:{728,732})
    {
        G R;
        R.Enter(false,Start,true);
        R.Live=true;
        R.Jack.At={double(X),491};
        R.Mobs[0].Pulse=.01;
        R.Aim(false);
        for (double T=0; T<1; T+=Dt) R.Play(Dt,{},{},false,false,false,Bag);
        assert(R.Clever==(X==728) && bool(R.Interval)==(X==728));
        if (R.Clever) assert(std::abs(R.Gap(R.Mark(),R.Mobs[0].At)-G::SealRadius)<.001);
    }

    G Switch;
    Switch.Enter(false,Start,true);
    assert(!Switch.DrawnByCat(true)); // Equal distance.
    Switch.Play(.18,{},{{0,-1}},true,false,false,Bag);
    assert(Switch.DrawnByCat(true) && !Switch.DrawnByCat(false));
    assert(Switch.Gap(Switch.ChargeTarget(true),Switch.Cat.At)==0);
    assert(Switch.Gap(Switch.ChargeTarget(false),Switch.Jack.At)==0);
    for (int I=0; I<80 && Switch.Rush==G::Idle; ++I) Switch.Play(.05,{},{},true,false,false,Bag);
    auto Fixed=Switch.End;
    assert(Switch.Lane.X>0 && Switch.Mobs[0].Pulse>.94);
    for (int I=0; I<9; ++I) Switch.Play(.05,{{0,-1}},{},false,false,false,Bag);
    assert(Switch.Rush==G::Aiming && Switch.Gap(Fixed,Switch.End)==0);

    // Trade the bait on each seal, with either player taking the moving one.
    for (bool CatFirst:{false,true})
    {
        G R;
        R.Enter(false,Start,true);
        int Locks=0;
        double Lift=0;
        for (int I=0; I<1500 && !R.Cleared; ++I)
        {
            bool Cat=CatFirst!=(R.Seal==1);
            auto& Lead=Cat ? R.Cat : R.Jack;
            auto& Other=Cat ? R.Jack : R.Cat;
            auto Move=[&](const G::Player& P,G::Point To) {
                return R.Gap(P.At,To)>15 ? PumpRoom::Unit(R.To(P.At,To)) : G::Point{};
            };
            G::Input Bait{Move(Lead,R.Mark())}, Back{Move(Other,{836,730})};
            if (R.Rush==G::Aiming || R.Rush==G::Charging)
                Bait={{R.Lane.Y,-R.Lane.X},false,R.Mobs[0].Pulse<.62 && !Lead.Rest};
            bool Idle=R.Rush==G::Idle;
            auto Mark=R.Mark();
            R.Play(1./60,Cat ? Back : Bait,Cat ? Bait : Back,true,false,false,Bag);
            assert(R.GateLift()>=Lift && R.GateLift()<=Locks);
            if (R.Hoist) assert(R.SealStrike);
            else if (R.Live) assert(R.GateLift()==R.Seal);
            Lift=R.GateLift();
            if (Idle && R.Rush==G::Aiming)
            {
                ++Locks;
                assert(R.DrawnByCat(true)==Cat && R.ReachesSeal(R.Mark(),R.End));
                if (R.Seal==1) assert(R.Hunters==G::Brutes && R.HunterMask(false)==6);
                if (R.Seal==2) assert(R.Mark().X>836);
            }
            if (!Idle) assert(R.Gap(Mark,R.Mark())==0);
        }
        assert(R.Cleared && R.Clever==3 && Locks==3);
        assert(R.GateLift()==2 && !R.DoorOpen());
        assert(R.Progress.Badges==(1<<G::Scales) && R.Unlocked==4);
    }
    // Missing the sliding seal leaves it in play. The brake releases when
    // the Cindermaw gets back to its post, without resetting the carriage.
    G Miss;
    Miss.Enter(false,Start,true);
    Miss.Seal=2;
    Miss.Populate();
    Miss.Jack.At={509,430};
    for (int I=0; I<80 && Miss.Rush==G::Idle; ++I) Miss.Play(.05,{},{},false,false,false,Bag);
    assert(Miss.Rush==G::Aiming);
    auto Stopped=Miss.Mark();
    for (int I=0; I<80 && Miss.Rush!=G::Idle; ++I)
    {
        Miss.Play(.05,{},{},false,false,false,Bag);
        assert(Miss.Gap(Stopped,Miss.Mark())==0);
        assert(!Miss.Hoist && Miss.GateLift()==2);
    }
    Miss.Play(.05,{},{},false,false,false,Bag);
    assert(!Miss.Clever && !Miss.Cleared && Miss.Gap(Stopped,Miss.Mark())>1);
    Miss.Defeated=true;
    Miss.Play(.05,{},{},false,true,false,Bag);
    assert(Miss.Zone==G::Scales && Miss.GateLift()==0 && !Miss.Live);
}

static void TestUnderworksRun()
{
    TestCounterweights();
    using G=PumpGallery;
    using D=Drainage;
    for (int Route:{0,1,2})
    {
        bool Combat=Route==1, Pair=Route==2;
        Equipment Bag;
        G R;
        R.Enter(false,{});
        int Passed=0;
        for (int Frame=0; Frame<60*240 && R.Zone!=G::Gallery; ++Frame)
        {
            bool Use=false;
            auto I=DriveUnderworks(R,Use,Combat);
            G::Input Partner;
            bool Assist=false;
            if (Pair && R.Choosing())
            {
                I={};
                Use=false;
                Partner.Stick=PumpRoom::Unit(R.To(R.Cat.At,R.Bed(true)));
                Assist=R.Available(R.Cat.At,true)==R.WakeRunners;
            }
            if (Pair && R.Zone==G::Confluence && R.Gap(R.Cat.At,R.Mark(1))>20)
                Partner.Stick=PumpRoom::Unit(R.To(R.Cat.At,R.Mark(1)));
            R.Play(1./60,I,Partner,Pair,Use,Assist,Bag);
            assert(!R.Defeated && R.Floor(R.Jack.At) && R.Floor(R.Cat.At));
            for (auto& E:R.Mobs) assert(!E.Life || R.Floor(E.At));
            if (R.Progress.Rooms==Passed) continue;
            assert(R.Cleared && R.Seal==(R.Zone==R.Nursery ? 1 : 2) && R.Progress.Rooms==Passed+1);
            if (R.Zone==R.Nursery) assert(R.Hunters==(Pair ? R.Runners : R.Brutes));
            ++Passed;
            G Resume;
            Resume.Enter(false,R.Progress);
            assert(int(Resume.Zone)==Passed && Resume.Guard()==6+R.Progress.Shards());
            assert(Resume.Progress==R.Progress);
        }
        assert(Passed==4 && R.Zone==G::Gallery && !R.Live && !R.Scout);
        assert(R.Progress.Shards()==(Combat ? 0 : 4));
        // No gem, no lure. Prime from the wheel and physically fight to
        // the plate using just the starter gear and ordinary controls.
        if (Combat || Pair)
        {
            for (int Frame=0; Frame<60*90 && R.Progress.Stage!=D::Running; ++Frame)
            {
                bool Use=false;
                G::Input I;
                if (!R.Live)
                {
                    I.Stick=PumpRoom::Unit(R.To(R.Jack.At,R.Wheel));
                    Use=R.Available(R.Jack.At,false)==G::Wind;
                }
                else if (R.Mobs[5].Life || R.Mobs[6].Life) I=DriveUnderworks(R,Use,true);
                else if (R.Gap(R.Jack.At,R.Plate)>25) I.Stick=PumpRoom::Unit(R.To(R.Jack.At,R.Plate));
                G::Input Partner;
                if (R.Gap(R.Cat.At,R.Plate)>22) Partner.Stick=PumpRoom::Unit(R.To(R.Cat.At,R.Plate));
                else Partner.Attack=true;
                R.Play(1./60,I,Partner,Pair,Use,false,Bag);
                assert(!R.Defeated);
            }
            assert(R.Progress.Stage==D::Running && R.Progress.Badges==(Pair ? 15 : 0));
        }
    }
    G R;
    Equipment Bag;
    R.Enter(true,{});
    R.Play(.05,{{-1,0}},{{1,0}},true,false,false,Bag);
    auto Jack=R.Gap(R.Jack.At,R.Mobs[1].At), Cat=R.Gap(R.Cat.At,R.Mobs[2].At);
    for (int I=0; I<18; ++I) R.Play(.05,{}, {},true,false,false,Bag);
    assert(R.Gap(R.Jack.At,R.Mobs[1].At)<Jack && R.Gap(R.Cat.At,R.Mobs[2].At)<Cat);
    auto& Pursuer=R.Mobs[1];
    Pursuer.Pulse=.8;
    auto At=Pursuer.At;
    R.Play(.05,{{1,0}},{},true,false,false,Bag);
    assert(!R.Gap(Pursuer.At,At));
    R.Jack.At=At;
    Pursuer.Pulse=.01;
    R.Play(.05,{{1,0},false,true},{},true,false,false,Bag);
    assert(!R.Damage);
    // A hit on the companion cannot spend the player's guard. With a
    // human in that same seat, a burst matters but stacked pulses count once.
    for (bool Pair:{false,true})
    {
        R.Enter(true,{});
        R.Cat.At={420,490};
        R.Jack.Streak=2;
        R.Mobs[2].At=R.Mobs[4].At=R.Cat.At;
        R.Mobs[2].Pulse=R.Mobs[4].Pulse=.01;
        R.Play(.02,{{1,0}},{},Pair,false,false,Bag);
        assert(R.Cat.Hurt && R.Damage==int(Pair) && R.Jack.Streak==2);
    }
    // Interrupt a committed attack on hit three and drive the hunter
    // back without moving it outside the playable floor.
    R.Enter(true,{});
    R.Jack.Streak=2;
    R.Mobs[1].At={862,716};
    R.Mobs[1].Pulse=.3;
    for (int J=0; J<12; ++J) R.Play(1./60,{{1,0},true},{},true,false,false,Bag);
    assert(R.Mobs[1].Life==4 && R.Mobs[1].Pulse>1 && R.Mobs[1].At.X>960 && R.Jack.Streak==3);
    R.Enter(true,{D::Cold,D::Missing,false,3,5});
    R.Play(.05,{{0,-1}}, {},true,false,false,Bag);
    for (int I=0; I<1200 && !R.Defeated; ++I) R.Play(.05,{}, {},true,false,false,Bag);
    assert(R.Defeated && R.Guard()==0);
    R.Play(.05,{}, {},true,false,true,Bag);
    assert(!R.Defeated && R.Zone==G::Confluence && R.Guard()==8 && R.Progress.Badges==5);
    R.Jack.At=R.Mark();
    R.Cat.At=R.Mark(1);
    for (int I=0; I<24; ++I) R.Play(.05,{{},I==0},{},true,false,false,Bag);
    assert(R.Clever==1 && R.Plates==3 && !R.Live);
    R.Play(.05,{}, {},false,false,false,Bag);
    assert(R.Clever==1 && R.Progress.Badges==5);
    puts("Underworks passed (five rooms, pursuit, dodge, team plates, retry, both routes)");
}

static void TestGallery()
{
    using G=PumpGallery;
    using D=Drainage;
    using CP=ChapterCheckpoint;
    QuietNight N;
    N.Scene=QuietNight::Landing;
    N.Seen=N.Dressed=N.Found=N.Met=N.Registered=N.HeardRequest=N.InspectedWheel=true;
    N.Companion=QuietNight::Contestant;
    N.Choice=QuietNight::Together;
    N.PassageBy=QuietNight::Scouted;
    N.Gear.SetEquipped(Equipment::Owner,true);
    auto Original=CP::Snapshot(N).value();
    auto Record=[&](std::string Facts) {return Original.substr(0,Original.size()-4)+Facts+"end\n";};
    SnowRescue Rescue;
    for (auto Facts:{"gallery.pump=running\n","gallery.pump=primed\n","gallery.echo=loose\n"})
    {
        assert(CP::Restore(Record(Facts),N,Rescue)==CheckpointError::None);
        assert(N.Drain.Rooms==4 && N.Drain.Badges==0);
    }
    auto Partial=Record("gallery.rooms=3\ngallery.badges=5\n");
    assert(CP::Restore(Partial,N,Rescue)==CheckpointError::None && CP::Snapshot(N).value()==Partial);
    for (auto Facts:{"gallery.rooms=05\n","gallery.rooms=5\n","gallery.rooms=2\ngallery.pump=running\n",
         "gallery.rooms=1\ngallery.badges=2\n","gallery.badges=1\n","gallery.rooms=4\ngallery.badges=16\n"})
    {
        assert(CP::Restore(Record(Facts),N,Rescue)!=CheckpointError::None);
        assert(CP::Snapshot(N).value()==Partial);
    }
    assert(CP::Restore(Original,N,Rescue)==CheckpointError::None);
    G R;
    const D Finale{D::Cold,D::Missing,false,4};
    R.Enter(true,Finale);
    auto Tick=[&](bool Use=false,G::Input Jack={},bool Pair=true,bool CatUse=false){
        R.Play(1./60,Jack,{},Pair,Use,CatUse,N.Gear);
    };
    R.Cat.At=G::Chain;
    Tick(false,{},true,true);
    assert(R.Progress.Stage==D::Primed);
    N.Drain=R.Progress;
    SnowRescue S;
    auto Primed=CP::Snapshot(N).value();
    N.Drain={};
    assert(CP::Restore(Primed,N,S)==CheckpointError::None && N.Drain.Stage==D::Primed);
    R.Enter(true,N.Drain);
    assert(R.Live && R.Pressure==0 && N.Progress().Jack.Pump==0);
    // From downstage, the charge crosses the plate as the Puffball fires.
    R.Jack.At={866,542};
    for (int I=0; I<240; ++I) Tick(false,{{I==120 ? -1. : 0.,0},false,I==120},false);
    assert(R.Tricks==1 && R.Progress.Stage==D::Running);
    assert(R.Mobs[0].Life && R.Progress.Gem==D::Missing);
    N.Drain=R.Progress;
    auto Saved=CP::Snapshot(N).value();
    assert(CP::Restore(Saved,N,S)==CheckpointError::None);
    assert(N.Drain==R.Progress && N.Progress().Jack.Total()==120 && N.Progress().Duchess.Total()==140);
    assert(CP::Snapshot(N).value()==Saved);
    assert(CP::Restore(Original,N,S)==CheckpointError::None && N.Drain==D{});
    auto Invalid=Original.substr(0,Original.size()-4)+"gallery.echo=oilskin\nend\n";
    assert(CP::Restore(Invalid,N,S)==CheckpointError::Inconsistent && N.Drain==D{});

    R.Enter(false,Finale);
    R.Jack.At=G::Wheel;
    Tick(true);
    assert(R.Progress.Stage==D::Primed);
    R.Jack.At=G::Bench;
    Tick(true);
    assert(R.Progress.Gem==D::Loose);
    R.Jack.At=G::Plate;
    Tick(true);
    assert(R.Progress.Gem==D::Jacket);
    Tick(false,{{0,1},false,true});
    for(int I=0; I<80; ++I) Tick();
    assert(R.Gap(R.Jack.At,G::Plate)>90 && R.Decoy>0);
    assert(R.Rush==G::Aiming && R.Gap(R.End,G::Plate)<105);
    for(int I=0; I<110; ++I) Tick(false,{},false);
    assert(R.Progress.Stage==D::Running && R.Progress.Learned);
    Tick(true);
    assert(R.Progress.Gem==D::Jacket);
    R.Jack.At=G::Bench;
    Tick(true);
    assert(R.Progress.Gem==D::Loose);
    N.Gear.Decide(true);
    N.Gear.SetEquipped(Equipment::Owner,true,Equipment::Coat::Oilskin);
    Tick(true);
    assert(R.Progress.Gem==D::Oilskin);
    N.Drain=R.Progress;
    assert(CP::Restore(CP::Snapshot(N).value(),N,S)==CheckpointError::None && N.Drain==R.Progress);

    N.Gear.SetEquipped(Equipment::Owner,true);
    assert(CP::Restore(CP::Snapshot(N).value(),N,S)==CheckpointError::None);
    assert(N.Drain.Gem==D::Oilskin && !N.Drain.Active(N.Gear));
    N.Gear.SetEquipped(Equipment::Owner,true,Equipment::Coat::Oilskin);
    assert(N.Drain.Active(N.Gear));

    // Leave the plate to a human Duchess. Taking the pad away gives
    // control back to the companion and keeps the primed line latched.
    R.Enter(true,{D::Primed,D::Missing,false,4});
    R.Mobs[5].Life=R.Mobs[6].Life=0;
    R.Cat.At=G::Plate;
    for (int I=0; I<30; ++I) Tick();
    assert(R.Pressure>0);
    Tick(false,{},false);
    assert(R.Pressure==0 && R.Progress.Stage==D::Primed);
    R.Cat.At=G::Plate;
    for (int I=0; I<360; ++I) Tick();
    assert(R.Progress.Stage==D::Running);
    R.Enter(false,{D::Primed,D::Oilskin,false,4});
    R.Jack.At=G::Plate;
    for (auto& M:R.Mobs) M.Life=0;
    Tick(false,{{-1,0},false,true});
    for (int I=0; I<100; ++I) Tick();
    assert(R.Progress.Learned && R.Progress.Stage==D::Running && !R.Tricks);

    R.Enter(true,Finale);
    auto Walk=[&](G::Point Goal) {
        for (int I=0; I<500 && G::Gap(R.Jack.At,Goal)>5; ++I)
        {
            Tick(false,{PumpRoom::Unit(G::To(R.Jack.At,Goal))},false);
            assert(G::Deck(R.Jack.At) && G::Deck(R.Cat.At));
        }
        assert(G::Gap(R.Jack.At,Goal)<=5);
    };
    for (auto P:{G::Point{1357,439},G::Point{1450,228},G::Bench,G::Chain}) Walk(P);
    for (int I=0; I<60; ++I) Tick(false,{},false);
    assert(G::Gap(R.Cat.At,G::Chain)<105);
    for (int I=0; I<90; ++I) Tick(false,{{-1,-1}},false);
    assert(R.Jack.At.Y>=157 && G::Deck(R.Jack.At));
    for (int I=0; I<100; ++I) Tick(false,{{0,1},false,I==5},false);
    assert(R.Jack.At.Y<228);
    for (auto P:{G::Point{1450,228},G::Point{1357,439},G::Plate}) Walk(P);
    assert(G::Gap(R.Cat.At,G::Plate)<140);

    R.Enter(true,Finale);
    R.Jack.At=G::Chain;
    Tick(true,{},false);
    assert(R.Progress.Stage==D::Primed);
    R.Jack.At=G::Plate;
    for (int I=0; I<240; ++I) Tick();
    assert(R.Progress.Stage==D::Primed);
    for (auto& E:R.Mobs) E.Life=0;
    R.Rush=G::Idle;
    for (int I=0; I<124; ++I) Tick();
    assert(R.Progress.Stage==D::Running);
    R.Enter(false,R.Progress);
    assert(R.Progress.Stage==D::Running);
    puts("Gallery passed (chain, bypass, charge, plate, field fitting, workshop, restart)");
}

#include "Spillway.h"
#include "SpillwayPads.h"

static void WindowsPads()
{
    using P=SpillwayPad;
    using S=SpillwaySlot;
    const std::pair<int,int> Buttons[]={{S::Start,P::Menu},{S::A,P::A},{S::B,P::B},{S::X,P::X},{S::Y,P::Y},
        {S::LB,P::Left},{S::RB,P::Right},{S::Down,P::ToggleHUD},{S::LeftThumb,P::Sprint}};
    auto Sample=[](int Held,int Trigger=0,int X=0,int Y=0) {
        S Slot;
        Slot.Connected=true;
        Slot.Buttons=Held;
        Slot.RightTrigger=Trigger;
        Slot.LeftX=X;
        Slot.LeftY=Y;
        return Slot;
    };
    for (auto [From,To]:Buttons) assert(Sample(From).Map(0).Held==To);
    assert(!Sample(0,S::TriggerRest).Map(0).Held && Sample(0,S::TriggerRest+1).Map(0).Held==P::Power);

    // Shallow angles survive in every quadrant, with up mapped to screen north.
    for (int X:{-32768,-9000,9000,32767}) for (int Y:{-3000,3000})
    {
        P Pad=Sample(0,0,X,Y).Map(0);
        assert(std::abs(Pad.Vertical/Pad.Horizontal+double(Y)/X)<1.e-9 && Pad.Horizontal*X>0);
    }
    P Rest=Sample(0,0,3000,-3000).Map(0);
    assert(!Rest.Horizontal && !Rest.Vertical);

    // Two pads in any slots hold separate seats and edges. A third waits.
    SpillwayPads Pads;
    S Slot[4];
    Slot[1]=Sample(S::X);
    Pads.Seat(Slot);
    assert(Pads.One.Device==2 && Pads.One.Pressed==P::X && !Pads.Two.Device);
    Slot[0]=Sample(S::LeftThumb,255,0,32767);
    Slot[3]=Sample(S::Start);
    Pads.Seat(Slot);
    assert(Pads.One.Device==2 && Pads.One.Held==P::X && !Pads.One.Pressed && !Pads.One.Vertical);
    assert(Pads.Two.Device==1 && Pads.Two.Pressed==(P::Sprint|P::Power) && Pads.Two.Vertical<-.99);
    Pads.Seat(Slot);
    assert(Pads.Two.Held==(P::Sprint|P::Power) && !Pads.Two.Pressed);

    // Player two leaves for one sample before the waiting pad may sit down.
    Slot[0]={};
    Pads.Seat(Slot);
    assert(Pads.One.Device==2 && !Pads.Two.Device);
    Pads.Seat(Slot);
    assert(Pads.One.Device==2 && Pads.Two.Device==4 && Pads.Two.Pressed==P::Menu);

    // Losing the first pad leaves Duchess in place, with Jack on the keyboard.
    Slot[1]={};
    Slot[3].Buttons=0;
    Pads.Seat(Slot);
    Pads.Seat(Slot);
    assert(Pads.Single() && !Pads.One.Device && Pads.Two.Device==4);
    Slot[2]=Sample(0);
    Pads.Seat(Slot);
    assert(Pads.One.Device==3 && Pads.Two.Device==4);

    // The keyboard pair survives polling, and a held button moves without firing.
    Pads={};
    S Lone[4];
    Lone[0]=Sample(S::Start);
    Pads.Seat(Lone);
    Pads.AssignSingle(true);
    Pads.Seat(Lone);
    assert(!Pads.One.Device && Pads.Two.Device==1 && Pads.Two.Held==P::Menu && !Pads.Two.Pressed);
    Pads.AssignSingle(false);
    Pads.Seat(Lone);
    assert(Pads.One.Device==1 && !Pads.One.Pressed && !Pads.Two.Device);

    // Pulling Duchess's pad hands her to the AI in the same room.
    Spillway Room;
    Lone[0]=Sample(0,0,32767);
    Pads.AssignSingle(true);
    auto Play=[&] {
        Pads.Seat(Lone);
        Room.Advance(1./60,{},{{Pads.Two.Horizontal,Pads.Two.Vertical}},Pads.Two.Device!=0);
    };
    const double Start=Room.Cat.At.X;
    for (int I=0; I<60; ++I) Play();
    const double Moved=Room.Cat.At.X, Time=Room.Time;
    assert(Moved>Start+20);
    Lone[0]={};
    for (int I=0; I<60; ++I) Play();
    assert(!Pads.Two.Device && Room.Time>Time+.9 && Room.Cat.At.X<Moved-1);
    puts("Windows pads passed (mapping, seats, handoff, disconnects)");
}

static void JackResponses()
{
    using S=Spillway;
    for (int Gear=0; Gear<4; ++Gear)
    {
        S Room;
        Room.Gear=Gear;
        const auto Quick=S::Swing(Gear,false), Heavy=S::Swing(Gear,true);
        assert(Quick.Contact<Heavy.Contact && Quick.End<Heavy.End);
        auto& Target=Room.Mobs[0];
        Room.Advance(.04,{{1,0},true,false,true},{},true);
        assert(Room.Jack.Power && Room.Jack.Strike && Target.MaxLife==S::PracticeLife);
        Room.Pending=1;
        Room.Advance(Heavy.Contact-.05,{{0,1},false,true},{},true);
        assert(Room.Gear==Gear && !Room.Jack.Dodge && Target.Life==Target.MaxLife);
        assert(Room.HeavyPose()%24==11);
        Room.Advance(.02,{},{},true);
        assert(Room.Contact && Room.Jack.Streak==1 && Target.Life==Target.MaxLife-2);
        assert(Room.HeavyPose()%24==12);
        Room.Advance(.04,{{.8,.3},false,true},{},true);
        assert(Room.Jack.Dodge && !Room.Jack.Strike && !Room.Jack.Power && Room.HeavyPose()==-1);
        auto Start=Room.Jack.At;
        for (int I=0; I<12; ++I) Room.Advance(.04,{},{},true);
        auto Travel=Room.To(Start,Room.Jack.At);
        assert(std::abs(Travel.Y/Travel.X-.375)<1.e-6 && Travel.X>150);
        assert(Room.Gear==(Gear+1)%4 && !Room.Jack.Dodge && !Room.Jack.Strike);
    }

    S Pair;
    Pair.Advance(.05,{{1,0},false,false,false,true},{{-1,0}},true);
    assert(std::abs(Pair.Jack.Distance-S::WalkSpeed*.075)<1.e-6);
    assert(std::abs(Pair.Cat.Distance-276*.05)<1.e-6);
    auto Other=Pair.Cat.Distance;
    Pair.Advance(.05,{},{{-1,0},false,false,true,true},true);
    assert(std::abs(Pair.Cat.Distance-Other-276*.075)<1.e-6 && !Pair.Cat.Power);
    // A tap early in a quick swing also survives holding the quick button.
    S Early;
    Early.Gear=3;
    Early.Advance(.04,{{1,0},true},{},true);
    Early.Advance(.02,{{1,0},true,false,true},{},true);
    S Cancel=Early;
    for (int I=0; I<22; ++I)
    {
        Early.Advance(.02,{{1,0},true},{},true);
        Cancel.Advance(.02,{{1,0},false,I==9},{},true);
    }
    assert(Early.Jack.Strike && Early.Jack.Power);
    for (int I=0; I<14; ++I) Cancel.Advance(.02,{},{},true);
    assert(!Cancel.Jack.Strike && !Cancel.Jack.QueuedPower && !Cancel.Jack.Dodge);
    // Held quick repeat cannot replace a deliberate power tap during recovery.
    Pair.Advance(.21,{{1,0},true},{},true);
    Pair.Advance(.06,{{1,0},true,false,true},{},true);
    for (int I=0; I<6; ++I) Pair.Advance(.02,{{1,0},true},{},true);
    assert(Pair.Jack.Strike && Pair.Jack.Power && !Pair.Jack.QueuedPower);
    Pair.Advance(.21,{},{},true);
    assert(Pair.Jack.Streak==1);
    Pair.Advance(.06,{},{},true);
    assert(Pair.Jack.Streak==2 && Pair.Mobs[0].Life==3);
    Pair.Advance(.35,{},{},true);
    assert(!Pair.Jack.Strike && !Pair.Jack.Buffer);

    S Wall;
    Wall.Jack.At={330,432};
    for (int I=0; I<30; ++I)
    {
        Wall.Advance(1./60,{{-1,0},false,I==0},{},true);
        assert(Wall.Jack.At.X>=328);
    }
    assert(Wall.Jack.At.X==328 && !Wall.Jack.Dodge);
}

static void TestCrowding()
{
    using S=Spillway;
    S G;
    G.Jack.At={580,608};
    G.Cat.At={580,580};
    // Keep normal depth when the pair crosses an empty lane, even in a live room.
    for (auto& E:G.Mobs) E.Life=0;
    assert(S::Sightlines(G).ShowCat==0);
    G.Mobs[0].Life=3;
    G.Mobs[0].At={810,608};
    assert(S::Sightlines(G).ShowCat==0);
    G.Mobs[0].At={606,620};
    G.Live=false;
    assert(S::Sightlines(G).ShowCat==0);
    G.Live=true;
    G.Cat.At={596,538};
    S::Sightlines View(G);
    // Jack is in front of Duchess after the roll. An enemy behind her
    // cannot cover either of them. Adding a pack must not multiply fades.
    assert(View.ShowCat>0 && View.ShowJack==0);
    View.Enemy({555,502},1,0);
    assert(View.ShowJack==0);
    View.Enemy({606,620},1,0);
    double Reveal=View.ShowJack;
    assert(Reveal>0);
    for (int I=0;I<6;++I) View.Enemy({606,620},1,0);
    assert(View.ShowJack==Reveal);
    // Clearing the lower player can move the same bar over the upper one.
    // Keep the second bar off the first, and leave a distant one in place.
    G.Jack.At={580,500};
    G.Cat.At={596,530};
    S::Sightlines Bars(G);
    auto First=Bars.Bar(580,532), Second=Bars.Bar(580,532);
    for (auto B:{First,Second})
    {
        assert(std::abs(B.X-580)>=66 || B.Y+10<500-151 || B.Y>=510);
        assert(std::abs(B.X-596)>=66 || B.Y+10<530-75);
        assert(B.Y>440);
    }
    assert(std::abs(First.X-Second.X)>=66 || std::abs(First.Y-Second.Y)>11);
    auto Plain=Bars.Bar(798,532);
    assert(Plain.X==798 && Plain.Y==532);
    Bars.Seals[0]={340,424};
    auto Plate=Bars.Bar(348,420);
    assert(Plate.X==348 && Plate.Y+10<412);
    G.Hidden=true;
    G.Cat.At={975,497};
    S::Sightlines Clear(G);
    Clear.Enemy({500,700},1,0);
    assert(Clear.ShowJack==0 && Clear.ShowCat==0);
    Clear.Enemy({972,532},1,0);
    assert(Clear.ShowJack==0 && Clear.ShowCat>0);
}

static void TestHammerContact()
{
    // Attack between sprite bearings. The contact follows frame 32 even
    // when Jack starts sliding again or Duchess lands the next hit.
    for (bool Power:{false,true}) for (int View=0;View<24;++View)
    {
        Spillway G;
        G.Gear=3;
        for (auto& E:G.Mobs) E.Life=0;
        auto& E=G.Mobs[1];
        double A=View*3.141592653589793/12;
        Spillway::Point Dir{sin(A),cos(A)}, Stick{sin(A+.11),cos(A+.11)};
        auto Start=G.Jack.At;
        E.At=G.Along(Start,Dir,102);
        E.Life=6;
        for (int I=0;I<30 && !G.Contact;++I)
            G.Advance(1./60,{Stick,!Power && !I,false,Power && !I},{},true);
        assert(G.Connected && G.Landed && E.Life==(Power ? 4 : 5));
        assert(G.HeavyPose()==(Power ? View*24+12 : -1));
        auto Face=G.Blow.At();
        auto Offset=G.To(Start,Face);
        assert(std::abs(PumpRoom::Dot(Offset,Dir)-97.4)<.01);
        assert(std::abs(Offset.X*Dir.Y-Offset.Y*Dir.X-2.1)<.01);
        G.Cat.At=G.Along(E.At,{0,1},88);
        G.Cat.Look={0,-1};
        G.Cat.Strike=.18;
        for (int I=0;I<10;++I) G.Advance(1./60,{{1,0}},{},true);
        assert(G.Jack.At.X>Start.X && E.Last==1 && G.Gap(G.Blow.At(),Face)==0);
    }
    Spillway G;
    G.Gear=3;
    for (auto& E:G.Mobs) E.Life=0;
    auto& Rear=G.Mobs[1];
    Rear.Life=6;
    Rear.At={G.Jack.At.X-145,G.Jack.At.Y};
    for (int I=0;I<12;++I) G.Advance(1./60,{{1,0},!I},{},true);
    assert(!G.Landed && Rear.Life==6);
    assert(!G.Blow.Burning(G.Time));
    G.Socket=3;
    for (int I=0;I<45 && !G.Landed;++I) G.Advance(1./60,{{1,0},false,false,!I},{},true);
    assert(G.Landed && G.Jack.Power && Rear.Life==4);
    const auto Struck=G.Blow;
    assert(Struck.Landed && Struck.Since==G.Time && Struck.Burning(G.Time) && !Struck.Burning(G.Time-.01));
    assert(Struck.Burning(G.Time+Struck.Burn-.01) && !Struck.Burning(G.Time+Struck.Burn));
    Rear.Life=0;
    for (int I=0;I<40;++I) G.Advance(1./60,{{},I<30},{},true);
    assert(!G.Blow.Heavy && !G.Blow.Landed && G.LastBlow.Since==Struck.Since && G.LastBlow.Burning(G.Time));
    for (int Kind=0;Kind<4;++Kind)
    {
        Spillway G;
        G.Gear=Kind;
        for (auto& E:G.Mobs) E.Life=0;
        auto Swing=[&](bool Power) {
            G.Mobs[1].Life=6;
            G.Mobs[1].At=G.Along(G.Jack.At,G.Jack.Look,90);
            const double Before=G.Blow.Since;
            for (int I=0;I<90 && G.Blow.Since==Before;++I) G.Advance(1./60,{{},!Power && !G.Jack.Strike,false,Power && !G.Jack.Strike},{},true);
            assert(G.Blow.Kind==Kind && G.Blow.Heavy==Power && G.Blow.Landed);
        };
        Swing(true);
        const double Lit=G.Blow.Since;
        Swing(false);
        Swing(false);
        assert(G.LastBlow.Heavy && G.LastBlow.Since==Lit);
        Swing(true);
        assert(G.LastBlow.Since==Lit && G.Blow.Burning(G.Time));
    }
}

void TestSpillway()
{
    WindowsPads();
    JackResponses();
    TestHammerContact();
    {
        PumpGallery Rooms;
        Rooms.Zone=Rooms.Nursery;
        Rooms.Time=1.8;
        assert(Rooms.SporeFrame(-1)==1 && Rooms.SporeFrame(1)==-1);
        Rooms.Time=6.;
        assert(Rooms.SporeFrame(-1)==-1 && Rooms.SporeFrame(1)==3);
        Rooms.Time+=10;
        assert(Rooms.SporeFrame(1)==3);
        Rooms.Seal=1;
        assert(Rooms.Choosing() && Rooms.SporeFrame(1)==-1);
        Rooms.Zone=Rooms.Gallery;
        assert(Rooms.SporeFrame(1)==-1);
        Rooms.Gear=3;
        Rooms.Jack.Power=true;
        Rooms.Jack.Look={0,1};
        Rooms.Jack.Strike=.26;
        assert(Rooms.HeavyPose()==8);
        Rooms.Jack.Strike=.69;
        assert(Rooms.HeavyPose()==23);
        for (int Gear=0; Gear<3; ++Gear) for (int View=0; View<24; ++View)
        {
            Rooms.Gear=Gear;
            double A=View*3.141592653589793/12;
            Rooms.Jack.Look={sin(A),cos(A)};
            auto T=Rooms.Swing(Gear,true);
            Rooms.Jack.Strike=T.Contact;
            Rooms.Jack.Power=true;
            assert(Rooms.HeavyPose()==View*24+12);
            Rooms.Jack.Strike=T.End-.001;
            assert(Rooms.HeavyPose()==View*24+23);
            Rooms.Jack.Power=false;
            assert(Rooms.HeavyPose()==-1);
        }
    }
    TestPawContact();
    TestCrowding();
    TestGallery();
    TestIntakeJet();
    TestPuffball();
    TestUnderworksRun();
    // Practice damage persists across a miss. The last hit clears the
    // charging lane. No other target resets when this one returns.
    for (bool Cat:{false,true})
    {
        Spillway Practice;
        for (int J=1; J<7; ++J) Practice.Mobs[J].Life=0;
        auto& Target=Practice.Mobs[0];
        int Full=Target.Life;
        auto Strike=[&](bool Hit) {
            Spillway::Input I{{Hit ? 1. : -1.,0},true};
            if (Cat) Practice.Cat.At={578,444};
            for (int J=0; J<12; ++J)
            {
                Practice.Advance(.05,Cat ? Spillway::Input{} : I,Cat ? I : Spillway::Input{},true);
                I={};
            }
        };
        Strike(true);
        assert(Full>1 && Target.Life==Full-1);
        Strike(false);
        assert(Target.Life==Full-1 && !(Cat ? Practice.Cat : Practice.Jack).Streak);
        for (int J=0; J<Full && Target.Life; ++J) Strike(true);
        assert(!Target.Life && Practice.Knockouts==1 && Practice.Rush==Spillway::Idle);
        for (auto& E:Practice.Mobs) E.Life=0;
        for (int J=0; J<60; ++J) Practice.Advance(.05,{},{},false);
        assert(Target.Life==Full && Target.At.X==Practice.Post.X && !Target.Flash && Target.Last==-1);
        assert(!Practice.Mobs[1].Life && !Practice.Mobs[7].Life);
    }

    SpillwayPad Stick;
    Stick.Horizontal=.08;
    Stick.Vertical=-.08;
    Stick.FilterStick();
    assert(!Stick.Horizontal && !Stick.Vertical);
    // A small component that used to be discarded also steers a partial
    // deflection. Measure travel after projection in all playable modes.
    Stick.Horizontal=.52;
    Stick.Vertical=.12;
    Stick.FilterStick();
    double X=Stick.Horizontal,Y=Stick.Vertical;
    assert(X>.44 && X<.5 && std::abs(Y/X-.12/.52)<1.e-9);
    for (bool Preview:{false,true})
    {
        PumpGallery R;
        if (Preview) R.Enter(true,{},true);
        auto From=R.Jack.At, Other=R.Cat.At;
        Equipment Bag;
        if (Preview) R.Play(.05,{{X,Y}},{{-X,Y}},true,false,false,Bag);
        else R.Advance(.05,{{X,Y}},{{-X,Y}},true);
        auto Step=R.To(From,R.Jack.At), CatStep=R.To(Other,R.Cat.At);
        assert(std::abs(Step.Y/Step.X-Y/X)<1.e-8 && std::abs(CatStep.Y/CatStep.X+Y/X)<1.e-8);
        assert(R.Bearing(R.Jack.Look)==5 && R.Bearing(R.Cat.Look)==19);
        R.Advance(.05,{{X,-Y},false,true},{},true);
        assert(R.Jack.Dodge && R.Bearing(R.Jack.Look)==7);
    }
    for (int I=0; I<24; ++I)
    {
        double A=I*3.141592653589793/12;
        assert(Spillway::Bearing({std::sin(A),std::cos(A)})==I);
        int Row=SnowRescue::PoseRow(std::cos(A),std::sin(A));
        assert(Row>=0 && Row<24 && (I%3 ? Row>=8 : Row==I/3));
        for (int J=0; J<I; ++J)
        {
            double B=J*3.141592653589793/12;
            assert(Row!=SnowRescue::PoseRow(std::cos(B),std::sin(B)));
        }
    }
    Spillway Fast;
    Fast.Advance(.05,{{1,1}},{},true);
    assert(std::abs(Fast.Jack.Distance-Spillway::WalkSpeed*.05)<1.e-6);
    PumpRoom Sump;
    auto Old=Sump.Jack;
    Sump.Advance(.05,{X,Y});
    auto Step=PumpRoom::Delta(Old,Sump.Jack);
    assert(std::abs(Step.Y/Step.X-Y/X)<1.e-8);
    QuietNight Story;
    SnowRescue OnFoot;
    Story.Go(OnFoot,QuietNight::Station,803,618);
    Story.Advance(OnFoot,.05,{X,Y});
    assert(std::abs((OnFoot.Y-618)/.766/(OnFoot.X-803)-Y/X)<1.e-8);
    const int Row=OnFoot.Row();
    Story.Advance(OnFoot,.05,{});
    assert(!OnFoot.Moving && Row>=8 && Row==OnFoot.Row());
    auto Walk=OnFoot, Sprint=OnFoot;
    Story.Advance(Walk,.04,{X,Y});
    Story.Advance(Sprint,.04,{X,Y,false,false,false,false,true});
    assert(std::abs((Sprint.X-OnFoot.X)/(Walk.X-OnFoot.X)-1.5)<1.e-7);
    // Replay the old four-second keyboard solution on a fresh visit and
    // after a player has already reached the last room.
    for (int Cleared:{0,4}) {
        PumpGallery Run;
        Equipment Bag;
        Run.Enter(true,{Drainage::Cold,Drainage::Missing,false,Cleared});
        for (int Frame=0; Frame<350; ++Frame) {
            PumpGallery::Input Input;
            if (Frame<142) Input.Stick={1,-1};
            else if (Frame>142 && Frame<166) Input.Stick={-1,1};
            Run.Play(1./60,Input,{},false,Frame==142,false,Bag);
        }
        assert(Run.Progress.Stage!=Drainage::Running && Run.Progress.Rooms==Cleared);
    }
    // A single pad can change seats without losing its family or button
    // history. Connecting a second pad must not swap the two players.
    SpillwayPads Pads;
    Pads.One.Device=1;
    Pads.One.Held=SpillwayPad::Menu;
    Pads.One.PlayStation=true;
    Pads.AssignSingle(true);
    assert(!Pads.One.Device && !Pads.One.Held && Pads.Two.Device==1 && Pads.Two.PlayStation);
    Pads.One.Device=2;
    Pads.AssignSingle(false);
    assert(Pads.One.Device==2 && Pads.Two.Device==1 && !Pads.One.PlayStation);
    Pads.One={};
    Pads.AssignSingle(false);
    assert(Pads.One.Device==1 && Pads.One.Held==SpillwayPad::Menu && !Pads.Two.Device);

    // Input starts the take immediately. Only crossing its contact frame scores.
    int Last=0;
    for (int Gear=0; Gear<4; ++Gear)
    {
        Spillway G;
        G.Gear=Gear;
        int Step=0;
        do
        {
            G.Advance(.01,{{1,0},true},{},true);
            assert(++Step<50);
        } while (!G.Jack.Streak);
        assert(Step>Last && G.Mobs[0].Flash>0 && G.Contact && G.Connected);
        Last=Step;
        for (int I=0; I<50; ++I) G.Advance(.01,{},{},true);
        assert(G.Jack.Streak==1 && !G.Contact);
    }

    Spillway G;
    auto Start=G.Jack.At;
    G.Advance(.04,{{1,0},false,true},{{-1,0}},true);
    for (int I=0; I<10; ++I) G.Advance(.04,{},{{-1,0}},true);
    assert(G.Jack.At.X>Start.X+130 && G.Cat.At.X<840 && !G.Jack.Dodge);
    // A second player's miss and a handoff to the AI cannot clear Jack's streak.
    G.Jack.Streak=5;
    G.Cat.At={350,408};
    for (int I=0; I<10; ++I) G.Advance(.04,{},{{-1,0},true},true);
    assert(!G.Cat.Streak && G.Jack.Streak==5);
    for (int I=0; I<16; ++I) G.Advance(.04,{},{},false);
    assert(G.Jack.Streak==5 && G.Cat.At.X>350);

    // A strike interrupts a warning. Failing to react breaks the streak.
    Spillway H;
    H.Mobs[0].Pulse=.35;
    H.Advance(.08,{{1,0},true},{},true);
    for (int I=0; I<5; ++I) H.Advance(.08,{},{},true);
    assert(H.Jack.Streak && !H.Jack.Hurt && H.Rush==H.Idle);
    H.Mobs[0].Pulse=.01;
    H.Advance(.04,{},{},true);
    assert(H.Jack.Streak && H.Rush==H.Charging);
    for (int I=0; I<4; ++I) H.Advance(.04,{},{},true);
    assert(!H.Jack.Streak && H.Jack.Hurt>0);

    // Taps during recovery are buffered, including a follow-up by the other player.
    Spillway Pair;
    Pair.Cat.At={820,444};
    Pair.Mobs[3].Pulse=.9;
    Pair.Advance(.08,{{1,0},true},{{-1,0},true},true);
    for (int I=0; I<3; ++I) Pair.Advance(.08,{},{},true);
    assert(Pair.Links==1 && Pair.Mobs[3].Pulse>1);
    Pair.Advance(.04,{{1,0},true},{},true);
    for (int I=0; I<7; ++I) Pair.Advance(.04,{},{},true);
    assert(Pair.Jack.Streak==2);

    // The central maw locks on to the nearer human, then stays committed
    // while that player rolls out. Test both routes from the actual spawns.
    for (bool Duchess : {false,true})
        for (double Dt : {1./60,1./30,.08})
        {
            Spillway Room;
            Room.Hidden=true;
            Room.Links=2;
            Room.Jack.Streak=5;
            Room.Cat.Streak=3;
            for (int I=0; I<100 && Room.Rush==Room.Idle; ++I)
            {
                if (Duchess) Room.Advance(Dt,{{-1,0}},{{-1,1}},true);
                else Room.Advance(Dt,{{1,1}},{},false);
            }
            auto Target=Room.End;
            assert(Room.Rush==Room.Aiming && Target.Y>540);
            Spillway::Input Roll{{1,0},false,true};
            for (int I=0; I<100 && Room.Time<2.35; ++I)
            {
                if (Duchess) Room.Advance(Dt,{},Roll,true);
                else Room.Advance(Dt,Roll,{},false);
                Roll.Dodge=false;
                if (Room.Time>1.94) Roll.Stick={};
            }
            assert(Room.Gap(Target,Room.End)==0 && Room.Impact.Y>470);
            assert(Room.Gap(Room.Post,Room.Mobs[0].At)<Room.Gap(Room.Post,Room.Impact));
            assert(Room.Rush==Room.Down && Room.Tricks==1 && Room.Links==2);
            assert(Room.Jack.Streak==5 && (!Duchess || Room.Cat.Streak==3));
            for (int I=0; I<100 && Room.Time<3.95; ++I) Room.Advance(Dt,{},{},Duchess);
            assert(Room.Rush==Room.Idle && Room.Tricks==1 && Room.Gap(Room.Post,Room.Mobs[0].At)==0);
        }

    // Pad two leaves near either half of the trick. The companion must
    // leave Jack a working charge and pulse without a room reset.
    for (auto Spot : {Spillway::Point{900,500},Spillway::Post})
    {
        Spillway Solo;
        Solo.Cat.At=Spot;
        for (int I=0; I<150; ++I)
        {
            Spillway::Input Lure;
            if (I<68) Lure.Stick={1,1};
            else if (I<118) Lure={{1,0},false,I==68};
            Solo.Advance(1./60,Lure,{},I<3);
        }
        assert(Solo.Tricks==1 && Solo.Rush==Solo.Down);
    }

    // Neither a near miss nor the fading ring of an early pulse scores.
    for (int Trial=0; Trial<3; ++Trial)
    {
        Spillway Miss;
        if (Trial) Miss.Jack.At={740,536};
        if (Trial==1) Miss.Mobs[6].Pulse=2.08;
        if (Trial==2) Miss.Mobs[6].Pulse=2.53;
        for (int I=0; I<38; ++I) Miss.Advance(.08,{},{},true);
        assert(!Miss.Tricks && Miss.Rush!=Miss.Down);
    }

    Spillway Blocked;
    Blocked.Jack.At={1100,685};
    Blocked.Advance(.08,{{-1,0},true},{},false);
    Blocked.Advance(.08,{},{},false);
    assert(Blocked.Contact && !Blocked.Connected);
    for (int I=0; I<14; ++I) Blocked.Advance(.08,{},{},false);
    assert(Blocked.Rush==Blocked.Aiming && Blocked.End.X<882);

    // Sliding along a slanted ledge cannot double the dodge distance.
    Spillway::Point Edge{700,678.24};
    assert(Spillway::Gap(Edge,Spillway::Walk(Edge,{-1,0},10))<=10.001);
}
