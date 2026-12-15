#include "PumpExercise.h"
#include <cassert>
#include <cstdio>

using R=PumpRoom;

static void run(double dt,int expectedSteps)
{
    R room;
    PumpExercise route;
    bool lost=false, distracted=false, healed=false, dodged=false, collected=false;
    int bonuses=0, steps=0;
    for (double t=0;t<300;t+=dt)
    {
        ++steps;
        auto i=route.Next(room,dt);
        int before=room.Health;
        room.Advance(dt,i);
        for (R::Point p:R::Pumps)
        {
            assert(R::Gap(room.Jack,p)>=R::Clearance-.01);
            assert(R::Gap(room.Cat,p)>=R::Clearance-.01);
            for (auto& e:room.Enemies) if (e.HP) assert(R::Gap(e.Pos,p)>=R::Clearance-.01);
        }
        if (room.State==R::Lost)
        {
            assert(!route.Retried && !room.Health);
            lost=true;
        }
        if (i.Retry)
        {
            assert(lost && room.Health==R::MaxHealth && room.Run==1 && !room.Time);
            continue;
        }
        for (auto& e:room.Enemies)
            if (e.Distracted && e.Action==R::Warn && R::Gap(e.Target,room.Jack)>R::Width)
                distracted=true;
        if (room.Dodge>0) dodged=true;
        if (room.Healing>0 && room.Health>before) healed=true;
        if (room.Pickup>0 && room.GotTonic) collected=true;
        if (room.Bonus>=0) bonuses|=1<<room.Bonus;
        if (room.State!=R::Won) continue;
        assert(lost && dodged && healed && collected && distracted && room.CatDistance>0);
        assert(bonuses==7 && !room.Alive() && room.Wave==R::Waves && steps==expectedSteps);
        assert(room.Scrap==35);
        room.Advance(.08,{0,0,false,false,true});
        assert(room.Scrap==35); // Chest pays only once.
        printf("Sump: defeat, retry, chest in %.1fs (winning run %.1fs)\n",t,room.Time);
        room.Advance(dt,{0,0,false,false,false,false,true});
        assert(room.State==R::Playing && room.Wave==1 && room.Scrap==0 && room.Bonus==-1);
        return;
    }
    assert(false && "Pump room stalled");
}

static void telegraphs()
{
    R room;
    auto& maw=room.Enemies[0];
    auto& cap=room.Enemies[1];
    maw.Pos=R::Offset(room.Jack,{-1,0},300);
    cap.Pos=R::Offset(room.Jack,{1,0},300);
    room.Advance(.65,{});
    assert(maw.Action==R::Warn && cap.Action==R::Warn && room.Health==R::MaxHealth);
    assert(maw.Target.X>room.Jack.X && R::Gap(cap.Target,room.Jack)==0);
    auto sidestep=room;
    sidestep.Advance(1.3,{0,-1});
    assert(sidestep.Health==R::MaxHealth);
    room.Advance(1.3,{});
    assert(maw.Action==R::Rest && cap.Action==R::Burst);
    assert(room.Health==86 && room.Hurt>0); // The pulse cannot stack with a recent hit.
    room.Advance(.05,{0,0,false,false,false,true});
    assert(room.Health==R::MaxHealth && room.Tonics==1);

    // A timed dodge also avoids an imminent burst without leaving its radius.
    R danger;
    danger.Enemies[0].HP=0;
    danger.Enemies[1].Pos=R::Offset(danger.Jack,{1,0},300);
    danger.Advance(1.7,{});
    auto dodged=danger;
    danger.Advance(.15,{});
    dodged.Advance(.15,{1,0,false,true});
    assert(danger.Health==83 && dodged.Health==R::MaxHealth && dodged.DodgeWait>0);
}

static void movement()
{
    R room;
    room.Jack={1100,730};
    room.Advance(.35,{-1,0,false,true,true});
    assert(room.Wave==1 && room.Jack.X>=770+R::Clearance);
    room.Advance(.5,{0,-1});
    assert(room.Jack.Y<600);
    room.Advance(.8,{-1,0});
    assert(room.Jack.X<770);
}

int main()
{
    movement();
    telegraphs();
    struct Case { double dt; int steps; };
    for (auto c : {Case{.08, 1942}, Case{1./24, 3753}, Case{1./60, 10077}})
        run(c.dt,c.steps);
    return 0;
}
