#include "Spillway.h"
#include "SpillwayPads.h"

void TestSpillway()
{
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
