#include "PumpGallery.h"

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
    G R;
    R.Enter(true,N.Drain);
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
    // From downstage, the charge crosses the plate as the Bellcap fires.
    R.Jack.At={866,542};
    for (int I=0; I<240; ++I) Tick(false,{{},false,I==120},false);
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

    R.Enter(false,{});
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
    R.Enter(true,{D::Primed});
    R.Cat.At=G::Plate;
    for (int I=0; I<30; ++I) Tick();
    assert(R.Pressure>0);
    Tick(false,{},false);
    assert(R.Pressure==0 && R.Progress.Stage==D::Primed);
    R.Cat.At=G::Plate;
    for (int I=0; I<360; ++I) Tick();
    assert(R.Progress.Stage==D::Running);
    R.Enter(false,{D::Primed,D::Oilskin});
    R.Jack.At=G::Plate;
    for (auto& M:R.Mobs) M.Life=0;
    Tick(false,{{-1,0},false,true});
    for (int I=0; I<100; ++I) Tick();
    assert(R.Progress.Learned && R.Progress.Stage==D::Running && !R.Tricks);

    R.Enter(true,{});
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

    R.Enter(true,{});
    R.Jack.At=G::Chain;
    Tick(true,{},false);
    assert(R.Progress.Stage==D::Primed);
    R.Jack.At=G::Plate;
    for (int I=0; I<240; ++I) Tick();
    assert(R.Progress.Stage==D::Running);
    R.Enter(false,R.Progress);
    assert(R.Progress.Stage==D::Running);
    puts("Gallery passed (chain, bypass, charge, plate, field fitting, workshop, restart)");
}

#include "Spillway.h"
#include "SpillwayPads.h"

void TestSpillway()
{
    TestGallery();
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
