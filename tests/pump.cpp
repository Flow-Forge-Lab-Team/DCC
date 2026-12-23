#include "PumpExercise.h"
#include <cassert>
#include <cmath>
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

// Creatures that hold still, so reach and timing alone decide a strike.
static R frozen()
{
    R room;
    for (auto& e:room.Enemies) { e.Action=R::Rest; e.Timer=60; }
    return room;
}

static void strikes()
{
    R combo=frozen();
    combo.Advance(.04,{0,0,true});
    combo.Advance(.02,{0,0,true,false,false,false,false,true});
    R cancel=combo;
    combo.Advance(.34,{0,0,true});
    assert(combo.Strike && combo.Power);
    cancel.Advance(.02,{0,1,false,true});
    cancel.Advance(.55,{});
    assert(!cancel.Dodge && !cancel.Strike);

    auto heavy=frozen();
    auto& target=heavy.Enemies[0];
    target.Pos=R::Offset(heavy.Jack,{1,0},115);
    target.HP=target.MaxHP=3;
    heavy.Advance(.14,{0,0,false,false,false,false,false,true});
    assert(heavy.Power && heavy.StrikeBeat()==R::Windup && target.HP==3);
    heavy.Advance(.13,{});
    assert(heavy.StrikeBeat()==R::Active && target.HP==1 && target.Recoil);
    const auto blow=heavy.Blow;
    assert(blow.Heavy && blow.Landed && blow.Burning(heavy.Time) && !blow.Burning(heavy.Time+blow.Burn));
    assert(!R::Gap(target.Pos,blow.At()));
    heavy.Advance(.05,{0,1,false,true});
    assert(!heavy.Strike && heavy.Dodge);
    heavy.Advance(.5,{});
    assert(!heavy.Dodge && !heavy.Strike && target.HP==1);
    target.Pos=R::Offset(heavy.Jack,{1,0},100);
    heavy.Advance(.3,{0,0,true});
    assert(!target.HP && heavy.Blow.Since==blow.Since && heavy.Blow.Burning(heavy.Time));

    auto close=frozen();
    close.Enemies[0].Pos=R::Offset(close.Jack,{1,0},40);
    close.Enemies[1].Pos=R::Offset(close.Jack,{1,0},120);
    close.Advance(.02,{0,0,false,false,false,false,false,true});
    close.Enemies[0].Pos=R::Offset(close.Jack,{-1,0},30);
    close.Advance(.28,{});
    assert(close.Enemies[0].Recoil && close.Enemies[1].Recoil && close.Blow.Aim.X>.99);
    assert(!R::Gap(close.Enemies[0].Pos,close.Blow.At()));

    auto wide=frozen();
    for (auto& e:wide.Enemies) e.HP=0;
    assert(!wide.Blow.Burning(wide.Time));
    wide.Advance(.3,{0,0,false,false,false,false,false,true});
    assert(wide.Blow.Burning(wide.Time) && !wide.Blow.Landed);
    assert(std::abs(R::Gap(wide.Jack,wide.Blow.At())-72)<1.e-6);

    auto last=R::FirstFloor();
    last.State=R::Playing;
    for (auto& e:last.Enemies) e.HP=0;
    last.Enemies[0].HP=1;
    last.Enemies[0].Pos=R::Offset(last.Jack,{1,0},100);
    last.Advance(.3,{0,0,false,false,false,false,false,true});
    assert(last.State==R::Won && last.Blow.Landed && last.Blow.Burning(last.Time));
    const double won=last.Time;
    last.Advance(R::PowerStrike::Burn,{});
    assert(last.Time==won && !last.Blow.Burning(last.Time));
    // The nearer creature in front takes the blow; one behind Jack, also in
    // reach, is outside the cone and shows no reaction.
    R room=frozen();
    auto& front=room.Enemies[0];
    auto& back=room.Enemies[1];
    front.Pos=R::Offset(room.Jack,{1,0},100);
    back.Pos=R::Offset(room.Jack,{-1,0},120);
    const int frontHP=front.HP, backHP=back.HP;
    bool windup=false, active=false, recovery=false;
    double windupTime=0, activeTime=0, recoveryTime=0;
    for (int k=1;k<=30;++k)
    {
        room.Advance(1./60,{0,0,k==1});
        const auto beat=room.StrikeBeat();
        if (room.Strike>R::StrikeContact)
        {
            // Wind-up: nothing has landed yet.
            assert(beat==R::Windup && front.HP==frontHP && !front.Recoil && !front.Flash);
            assert(!room.Impact && !room.Miss && (room.ActionFrame()==8 || room.ActionFrame()==9 || room.ActionFrame()==13 || room.ActionFrame()==14));
            windup=true;
            windupTime+=1./60;
            continue;
        }
        assert(front.HP==frontHP-1 && back.HP==backHP && !back.Recoil && !back.Flash);
        if (!active)
        {
            // The reaction starts on the same step the health drops.
            assert(beat==R::Active && room.ActionFrame()==10);
            assert(front.Recoil==R::RecoilTime && front.Flash>0 && room.Impact==R::ImpactTime);
            assert(front.Knock.X>.99 && !room.Miss);
        }
        if (beat==R::Active) { active=true; activeTime+=1./60; }
        else if (beat==R::Recovery)
        {
            assert(active && (room.ActionFrame()==11 || room.ActionFrame()==12 || room.ActionFrame()==15));
            recovery=true;
            recoveryTime+=1./60;
        }
        else assert(beat==R::Idle && room.ActionFrame()==-1 && recovery);
    }
    assert(windup && active && recovery && !front.Recoil && !room.Impact);
    assert(std::abs(windupTime-(R::StrikeTime-R::StrikeContact))<1.5/60);
    assert(std::abs(activeTime-(R::StrikeContact-R::StrikeFollow))<1.5/60);
    assert(std::abs(recoveryTime-R::StrikeFollow)<1.5/60);

    // Swings that reach nobody: inside the turning range but beyond Reach,
    // and beyond the turning range entirely.
    for (double gap : {R::Reach+20, R::Reach+80})
    {
        R miss=frozen();
        auto& e=miss.Enemies[0];
        miss.Enemies[1].HP=0;
        e.Pos=R::Offset(miss.Jack,{1,0},gap);
        const int hp=e.HP;
        miss.Advance(1./60,{0,0,true});
        miss.Advance(.2,{});
        assert(e.HP==hp && !e.Recoil && !e.Flash && !miss.Impact && miss.Miss>0);
        assert(miss.StrikeBeat()==R::Active || miss.StrikeBeat()==R::Recovery);
    }
}

static void dodges()
{
    // An empty dodge: protected and airborne, then landing, never an evasion.
    R room=frozen();
    room.Advance(1./60,{1,0,false,true});
    double activeTime=1./60, landTime=0;
    assert(room.DodgeBeat()==R::Active && R::RollFrame(room.Dodge)==0 && room.StrikeBeat()==R::Idle);
    while (room.Dodge>0)
    {
        room.Advance(1./60,{});
        assert(!room.Evade && room.Health==R::MaxHealth);
        if (room.DodgeBeat()==R::Active) { assert(!landTime && R::RollFrame(room.Dodge)<16); activeTime+=1./60; }
        else if (room.DodgeBeat()==R::Recovery) { assert(R::RollFrame(room.Dodge)>=15); landTime+=1./60; }
    }
    assert(room.DodgeBeat()==R::Idle && room.ActionFrame()==-1 && room.DodgeWait>0);
    assert(std::abs(activeTime-(R::DodgeTime-R::DodgeLand))<1.5/60);
    assert(std::abs(landTime-R::DodgeLand)<1.5/60);

    // A dodge that carries Jack through a burst still inside its radius turns
    // the hit into an evasion. Standing still takes the hit instead.
    R danger;
    danger.Enemies[0].HP=0;
    danger.Enemies[1].Pos=R::Offset(danger.Jack,{1,0},300);
    danger.Advance(1.7,{});
    assert(!danger.Evade && !danger.Hurt);
    auto dodged=danger;
    danger.Advance(.15,{});
    dodged.Advance(.15,{1,0,false,true});
    assert(danger.Health==83 && danger.Wound==17 && danger.Hurt>0 && !danger.Evade);
    assert(dodged.Health==R::MaxHealth && dodged.Evade>0 && !dodged.Hurt && !dodged.Wound);

    // A pulse that lands while Jack is still recovering from a hit is neither
    // damage nor an evasion, dodge or not.
    for (bool recovering : {false,true})
    {
        R pulse=frozen();
        auto& cap=pulse.Enemies[1];
        cap.Type=R::Puffball;
        cap.Action=R::Warn;
        cap.Timer=.03;
        cap.Target=pulse.Jack;
        if (recovering) pulse.Hurt=.5;
        pulse.Advance(1./60,{1,0,false,true});
        pulse.Advance(1./60,{});
        assert(cap.Action==R::Burst && pulse.Health==R::MaxHealth);
        assert(recovering ? !pulse.Evade : pulse.Evade==R::EvadeTime);
    }
}

static void crowd()
{
    // A charge from the west while Duchess holds a Puffball that Jack strikes.
    R room;
    auto& maw=room.Enemies[0];
    auto& cap=room.Enemies[1];
    maw.Pos=R::Offset(room.Jack,{-1,0},300);
    cap.Pos=R::Offset(room.Jack,{1,0},100);
    cap.Action=R::Rest;
    cap.Timer=60;
    cap.Distracted=true;
    room.Lure=2.5;
    room.LureWait=9;
    room.Advance(.65,{});
    assert(maw.Action==R::Warn && cap.Distracted);
    room.Advance(1./60,{0,0,true});
    room.Advance(.2,{});
    assert(cap.HP==cap.MaxHP-1 && cap.Recoil>0 && cap.Distracted && room.Lure>0 && room.Impact>0);
    assert(room.Health==R::MaxHealth && !room.Hurt && !room.Wound);
    bool hit=false;
    for (int k=0;k<90;++k)
    {
        room.Advance(1./60,{});
        if (!room.Hurt) continue;
        // One charge removes 14 once, however long Jack stays in its lane.
        hit=true;
        assert(room.Health==86 && room.Wound==14 && room.Knock.X>.9 && !room.Evade);
        assert(cap.Distracted && room.Lure>0);
    }
    assert(hit && maw.Action==R::Rest);

    // Retry clears every piece of combat feedback with the rest of the run.
    room.Evade=room.Miss=.1;
    room.Advance(.08,{0,0,false,false,false,false,true});
    assert(!room.Impact && !room.Miss && !room.Evade && !room.Wound && !room.Hurt);
    assert(!room.Knock.X && !room.Knock.Y && room.Run==1 && room.Health==R::MaxHealth);
    assert(room.StrikeBeat()==R::Idle && room.DodgeBeat()==R::Idle && room.ActionFrame()==-1);
    for (auto& e:room.Enemies) assert(!e.Recoil && !e.Knock.X && !e.Knock.Y && !e.Flash && !e.Distracted);
}

static void movement()
{
    R room;
    room.Jack={1100,730};
    room.Advance(R::DodgeTime,{-1,0,false,true,true});
    assert(room.Wave==1 && room.Jack.X>=770+R::Clearance);
    room.Advance(.5,{0,-1});
    assert(room.Jack.Y<600);
    room.Advance(.8,{-1,0});
    assert(room.Jack.X<770);
}

static void firstFloor(double dt)
{
    R room=R::FirstFloor();
    PumpExercise route;
    room.Advance(90,{1,1,true,true});
    assert(room.State==R::Arrival && !room.Time && !room.Distance);
    const auto start=room;
    bool lane=false,ring=false,assist=false;
    for (double t=0;t<120 && room.State!=R::Won;t+=dt)
    {
        auto input=route.Next(room,dt);
        if (input.Retry) assert(room.State==R::Lost);
        room.Advance(dt,input);
        if (input.Retry)
        {
            assert(room.State==R::Arrival && !room.Time && !room.Run && !room.Hurt);
            assert(room.Health==start.Health && room.Tonics==start.Tonics && room.Alive()==start.Alive());
            assert(!R::Gap(room.Jack,start.Jack) && !R::Gap(room.Cat,start.Cat));
            for (int j=0;j<start.Alive();++j)
                assert(!R::Gap(room.Enemies[j].Pos,start.Enemies[j].Pos));
        }
        for (const auto& e:room.Enemies)
        {
            lane|=e.Action==R::Warn && e.Type==R::Cindermaw;
            ring|=e.Action==R::Warn && e.Type==R::Puffball;
            assist|=e.Distracted && room.Lure>0 && room.CatMoving;
        }
        assert(!room.Scrap && room.Bonus==-1 && room.Nearby()==-1);
        for (const auto& d:room.Loot) assert(!d.Active);
    }
    assert(route.Retried && lane && ring && assist && room.Distance>0);
    assert(room.State==R::Won && !room.Alive() && room.Wave==1);
    double stopped=room.Time;
    room.Advance(5,{1,1,true,false,true});
    assert(room.State==R::Won && room.Time==stopped && !room.Scrap);
    printf("Underworks: defeat, retry, assist, both threats and clear at dt %.3f\n",dt);
}

int main()
{
    R angled;
    angled.Advance(.05,{.8,.16});
    assert(angled.Facing==0 && angled.Heading.Y>0);
    auto start=angled.Jack;
    angled.Advance(.05,{0,0,false,true});
    auto drift=R::Delta(start,angled.Jack);
    assert(std::abs(drift.Y/drift.X-.2)<1.e-6);
    for (double dt:{.08,1./60}) firstFloor(dt);
    movement();
    telegraphs();
    strikes();
    dodges();
    crowd();
    struct Case { double dt; int steps; };
    // Deterministic route with travel ending at the roll's planted foot.
    for (auto c : {Case{.08, 1903}, Case{1./24, 3264}, Case{1./60, 8153}})
        run(c.dt,c.steps);
    return 0;
}
