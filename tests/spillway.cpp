#include "Spillway.h"

void TestSpillway()
{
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
        assert(Step>Last && G.Mobs[0].Flash>0);
        Last=Step;
        for (int I=0; I<50; ++I) G.Advance(.01,{},{},true);
        assert(G.Jack.Streak==1);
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
    assert(H.Jack.Streak && !H.Jack.Hurt);
    H.Mobs[0].Pulse=.01;
    H.Advance(.04,{},{},true);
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

    // Sliding along a slanted ledge cannot double the dodge distance.
    Spillway::Point Edge{700,678.24};
    assert(Spillway::Gap(Edge,Spillway::Walk(Edge,{-1,0},10))<=10.001);
}
