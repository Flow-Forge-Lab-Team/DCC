#include "ChapterCheckpoint.h"
#include "NightExercise.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
using Q=QuietNight;
using CP=ChapterCheckpoint;
using E=CheckpointError;

static constexpr double Dt=1./30;

// Every public field of both live structs.
static bool same(const Q& a,const SnowRescue& ra,const Q& b,const SnowRescue& rb)
{
    if (a.Speech.size()!=b.Speech.size()) return false;
    for (size_t i=0;i<a.Speech.size();++i)
        if (a.Speech[i].Who!=b.Speech[i].Who || a.Speech[i].Words!=b.Speech[i].Words) return false;
    return a.Scene==b.Scene && a.Screen==b.Screen && a.Choice==b.Choice && a.Sound==b.Sound
        && a.Reunion==b.Reunion && a.Time==b.Time && a.Idle==b.Idle && a.Still==b.Still && a.Fade==b.Fade
        && a.PuzzleTime==b.PuzzleTime && a.Fright==b.Fright && a.Seen==b.Seen && a.Dressed==b.Dressed
        && a.Tester==b.Tester && a.Found==b.Found && a.Print==b.Print && a.Met==b.Met
        && a.Diagram==b.Diagram && a.Powered==b.Powered && a.EchoIndex==b.EchoIndex && a.Dial==b.Dial
        && a.Misses==b.Misses && a.Wheels==b.Wheels && ra.Stage==rb.Stage && ra.X==rb.X && ra.Y==rb.Y
        && ra.Time==rb.Time && ra.Distance==rb.Distance && ra.Facing==rb.Facing && ra.Moving==rb.Moving
        && ra.Opening==rb.Opening && ra.Depth==rb.Depth && ra.Called==rb.Called;
}

// A live state mid-puzzle with lines queued and Jack moved, to restore over.
static void dirty(Q& n,SnowRescue& r)
{
    n={}; r={};
    n.Seen=n.Dressed=n.Found=n.Met=n.Diagram=true; n.Choice=Q::Alone;
    n.Go(r,Q::Station,700,600);
    n.Screen=Q::Balance; n.Dial=1; n.Wheels={3,2,0}; n.Misses=4; n.EchoIndex=2; n.PuzzleTime=1.5;
    n.Sound=Q::Chord; n.Fright=.4; n.Still=.9; n.Idle=3; n.Reunion=.2; n.Time=9;
    n.Say(Q::Jack,"pending");
    r.Moving=true; r.Distance=55; r.Stage=SnowRescue::Beat::Jump; r.Called=true;
}

struct Route { std::vector<std::string> Saves; Q End; };

// Plays to the end, keeping each distinct checkpoint in the order it was first safe.
static Route play(NightExercise ex,Q n={},SnowRescue r={})
{
    Route out;
    for (int i=0;i<240*30;++i)
    {
        if (auto s=CP::Snapshot(n); s && (out.Saves.empty() || out.Saves.back()!=*s)) out.Saves.push_back(*s);
        if (n.Scene==Q::End) { out.End=n; return out; }
        n.Advance(r,Dt,ex.Next(n,r,Dt));
    }
    fprintf(stderr,"Stuck in %d at %.1f %.1f (goal %d)\n",n.Scene,r.X,r.Y,n.Goal());
    assert(false);
    return out;
}

static bool durable(const Q& a,const Q& b)
{
    return a.Choice==b.Choice && a.Seen==b.Seen && a.Dressed==b.Dressed && a.Tester==b.Tester
        && a.Found==b.Found && a.Print==b.Print && a.Met==b.Met && a.Diagram==b.Diagram
        && a.Powered==b.Powered;
}

static std::string with(std::string s,const std::string& key,const std::string& value)
{
    auto at=s.find("\n"+key+"=");
    assert(at!=std::string::npos);
    at+=key.size()+2;
    return s.replace(at,s.find('\n',at)-at,value);
}

// AC1 + AC4: both routes, watched and skipped collapse, every checkpoint round-tripped.
static void routes()
{
    for (bool help:{true,false})
    {
        auto watched=play({help,false}), skipped=play({help,true});
        assert(watched.Saves==skipped.Saves && durable(watched.End,skipped.End));
        assert(watched.End.Choice==(help?Q::Together:Q::Alone) && watched.End.Powered!=help);
        bool home=false,ash=false,crossing=false,station=false;
        for (const auto& save:watched.Saves)
        {
            Q n; SnowRescue r; dirty(n,r);
            assert(CP::Restore(save,n,r)==E::None);
            assert(CP::Snapshot(n)==save);
            CP c; assert(CP::Read(save,c)==E::None);
            home|=c.Place==Q::Home; ash|=c.Place==Q::Ash;
            crossing|=c.Place==Q::Crossing; station|=c.Place==Q::Station;
            assert(c.Rescued==(c.Place!=Q::Home) && c.Dressed==n.Dressed && c.Found==n.Found);
            assert(c.Route==n.Choice && c.Powered==n.Powered && n.Wheels[0]==(n.Powered?Q::Targets[0]:0));
            // Resuming from any checkpoint reaches the same ending as the uninterrupted run.
            auto resumed=play({help,!help},n,r);
            assert(resumed.Saves.front()==save && durable(resumed.End,watched.End));
            assert(resumed.Saves.back()==watched.Saves.back());
        }
        assert(home && ash && crossing && station);
        printf("Checkpoint %s route: %zu saves round-trip\n",help?"help":"solo",watched.Saves.size());
    }
}

// AC2: a restore starts clean and replays no reward.
static void clean()
{
    Q n; SnowRescue r; dirty(n,r);
    CP c; c.Place=Q::Station; c.Route=Q::Together; c.Rescued=c.Seen=c.Dressed=c.Tester=c.Print=true;
    c.Found=c.Met=c.Diagram=c.Powered=true;
    assert(c.Consistent());
    const auto save=c.Write();
    assert(CP::Restore(save,n,r)==E::None);
    assert(n.Scene==Q::Station && n.Screen==Q::Walk && n.Sound==Q::Silent && !n.Talking());
    assert(!n.Time && !n.Idle && !n.Still && !n.Fade && !n.Fright && !n.Reunion && !n.PuzzleTime);
    assert(!n.EchoIndex && !n.Dial && !n.Misses && n.Powered && n.Wheels==(std::array<int,3>{2,1,3}));
    assert(r.X==164 && r.Y==649 && !r.Moving && !r.Opening && !r.Distance && !r.Called);
    assert(r.Stage==SnowRescue::Beat::Search);
    Q again=n; SnowRescue ragain=r;
    assert(CP::Restore(save,again,ragain)==E::None && CP::Restore(save,n,r)==E::None && same(n,r,again,ragain));

    auto reward=[&](Q::Place at,Q::Action id,size_t lines) {
        CP k=c; k.Place=at;
        if (at==Q::Home)
        {
            k.Route=Q::Unknown; k.Rescued=k.Print=k.Found=k.Met=k.Diagram=k.Powered=false;
        }
        assert(CP::Restore(k.Write(),n,r)==E::None);
        const Q before=n;
        n.Interact(r,id);
        assert(n.Sound!=Q::Latch && n.Sound!=Q::Chord && n.Speech.size()==lines);
        assert(durable(n,before) && n.Screen==Q::Walk && !n.Reunion && n.Scene==at);
    };
    reward(Q::Home,Q::Tools,1);       // Tester
    reward(Q::Home,Q::Clothes,1);     // Clothing
    reward(Q::Ash,Q::Bench,1);        // Reunion
    reward(Q::Crossing,Q::Neighbor,1);// Staff pass
    reward(Q::Station,Q::Panel,1);    // Lift power
}

// AC3: bad records are refused and live progress stays exactly as it was.
static void invalid()
{
    CP c; c.Place=Q::Station; c.Route=Q::Alone; c.Rescued=c.Seen=c.Dressed=c.Print=c.Found=c.Met=c.Diagram=true;
    const auto good=c.Write();
    Q n; SnowRescue r; dirty(n,r);
    const Q keep=n; const SnowRescue rkeep=r;
    auto refuse=[&](const std::string& bad,E want) {
        CP out=c; out.Place=Q::Home;
        const auto got=CP::Restore(bad,n,r);
        assert(got==want && CP::Read(bad,out)==want && out.Place==Q::Home);
        assert(same(n,r,keep,rkeep));
    };
    for (size_t i=0;i<good.size();++i) refuse(good.substr(0,i),E::Truncated);
    const auto body=good.substr(good.find('\n'));
    refuse("hello\n",E::Malformed);
    refuse("undercast-checkpoint=x"+body,E::Malformed);
    refuse("undercast-checkpoint=01"+body,E::Malformed);
    refuse("undercast-checkpoint=+1"+body,E::Malformed);
    refuse(good+"end\n",E::Malformed);
    refuse(with(good,"met","yes\nmet=yes"),E::Malformed);
    refuse(with(good,"met","yes\n\nfound=yes"),E::Malformed);
    refuse(with(good,"met","yes\nregistration=7"),E::Malformed);
    refuse(with(good,"met","yes\r"),E::OutOfRange);
    refuse(good.substr(0,good.find("met="))+good.substr(good.find("diagram=")),E::Malformed);
    refuse(good.substr(0,good.size()-4)+std::string(CP::MaxBytes,'x')+"\nend\n",E::Malformed);
    refuse("undercast-checkpoint=0"+body,E::OutOfRange);
    refuse("undercast-checkpoint=-1"+body,E::OutOfRange);
    for (const auto& [key,value]:std::vector<std::pair<std::string,std::string>>{
        {"place","tree"},{"place","end"},{"place","3"},{"place",""},{"route","4"},{"route","Alone"},
        {"rescue","yes"},{"found","1"},{"found","true"},{"powered",""}})
        refuse(with(good,key,value),E::OutOfRange);
    refuse("undercast-checkpoint=2"+body,E::Unsupported);
    refuse("undercast-checkpoint=2\nregistration=7\nend\n",E::Unsupported);
    refuse("undercast-checkpoint=99999999999999999999"+body,E::Unsupported);
    refuse(with(good,"chapter","pump"),E::Unsupported);
    for (const auto& [key,value]:std::vector<std::pair<std::string,std::string>>{
        {"found","no"},{"met","no"},{"route","searching"},{"route","replied"},
        {"seen","no"},{"dressed","no"},{"rescue","pending"},{"place","home"}})
        refuse(with(good,key,value),E::Inconsistent);
    refuse(with(with(good,"diagram","no"),"powered","yes"),E::Inconsistent);
    refuse(with(with(good,"place","ash"),"found","no"),E::Inconsistent);
    assert(CP::Restore(good,n,r)==E::None && n.Choice==Q::Alone && !n.Powered);

    // Only free walking in a hub can be saved.
    Q s; SnowRescue sr;
    assert(!CP::Snapshot(s));
    for (auto at:{Q::Stairs,Q::Tree,Q::Collapse,Q::End}) { s.Go(sr,at,284,708); assert(!CP::Snapshot(s)); }
    s.Go(sr,Q::Home,665,520);
    assert(CP::Snapshot(s));
    s.Screen=Q::Decide; assert(!CP::Snapshot(s));
    s.Screen=Q::Walk; s.Say(Q::Jack,"wait"); assert(!CP::Snapshot(s));
    s.Speech.clear(); s.Reunion=.1; assert(!CP::Snapshot(s));
    s.Reunion=0; s.Found=true; assert(!CP::Snapshot(s));
}

int main()
{
    routes();
    clean();
    invalid();
    printf("Checkpoint tests passed\n");
    return 0;
}
