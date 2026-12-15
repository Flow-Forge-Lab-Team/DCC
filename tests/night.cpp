#include "NightExercise.h"
#include <cassert>
#include <cstdio>
using Q=QuietNight;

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

static void aftermath()
{
    Q n;
    SnowRescue r;
    n.Go(r,Q::Tree,820,554);
    assert(!n.ShowRuins());
    n.Go(r,Q::Collapse,820,554);
    n.Time=11.35;
    assert(!n.ShowRuins());
    do
    {
        n.Advance(r,.05,{});
        assert(n.ShowRuins());
        if (n.Scene==Q::Collapse) assert(!n.BenchCatBehind(r.Y));
    } while (n.Scene==Q::Collapse);

    n.Advance(r,.05,{0,0,true}); // Dismiss the first line in the ruins.
    r.X=1460;
    r.Y=695;
    assert(!n.BenchCatBehind(510));
    for (int i=0; i<12; ++i)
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

int main()
{
    aftermath();
    struct Case { double dt; int help, solo; };
    for (auto c : {Case{.08, 2232, 1522}, Case{1./24, 4235, 2877}, Case{1./60, 10505, 7146}})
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
    n.Go(r,Q::Ash,1492,272);
    n.Advance(r,.05,use);
    n.Advance(r,.05,use);
    assert(!n.Found && n.Scene==Q::Ash && n.Talking());
    n.Found=true;
    n.Choice=Q::Searching;
    n.Go(r,Q::Ash,360,468);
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
    return 0;
}
