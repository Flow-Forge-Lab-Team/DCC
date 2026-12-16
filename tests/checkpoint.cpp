#include "ChapterCheckpoint.h"
#include "ChapterSlot.h"
#include "NightExercise.h"
#include <chrono>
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
    n.Say(Q::Jack,NightCast::Wake);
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
    refuse("undercast-checkpoint=3"+body,E::Unsupported);
    refuse("undercast-checkpoint=3\nregistration=7\nend\n",E::Unsupported);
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
    s.Screen=Q::Walk; s.Say(Q::Jack,NightCast::Wake); assert(!CP::Snapshot(s));
    s.Speech.clear(); s.Reunion=.1; assert(!CP::Snapshot(s));
    s.Reunion=0; s.Found=true; assert(!CP::Snapshot(s));
}

// Drive real transitions with a disk slot, reopening it in a fresh session at
// the lift doors, the completed desk and each change to the jacket.
static void localRoute(const std::filesystem::path& dir,bool help)
{
    ChapterSlot slot;
    slot.Open(dir,"writer");
    assert(slot.Status==ChapterSlot::State::Empty);
    Q n; SnowRescue r; NightExercise ex{help,!help};
    bool arrived=false,registered=false;
    int changes=0;
    auto resume=[&]() {
        ChapterSlot reader;
        reader.Open(dir,"reader");
        assert(reader.Status==ChapterSlot::State::Ready);
        Q loaded; SnowRescue spawn;
        reader.Advance(loaded,spawn,Dt,{0,0,true});
        assert(durable(loaded,n) && loaded.Scene==Q::Reception && loaded.Screen==Q::Walk);
        assert(loaded.Halted()==n.Halted() && loaded.Registered==n.Registered && loaded.Companion==n.Companion);
        assert(!loaded.Talking() && !loaded.Scanning && !loaded.Scan && loaded.Sound==Q::Silent);
        assert(loaded.Gear.Equipped()==n.Gear.Equipped() && loaded.Gear.Constitution()==n.Gear.Constitution());
        if (!n.Registered) assert(spawn.X==Q::ArriveX && spawn.Y==Q::ArriveY);
        else
        {
            assert(loaded.InRing(spawn));
            loaded.Advance(spawn,Dt,{0,0,true});
            assert(loaded.Scene==Q::Underworks && !loaded.Encounter.Scrap);
        }
    };
    for (int tick=0;tick<300*30 && n.Scene!=Q::Underworks;++tick)
    {
        bool worn=n.Gear.Equipped();
        slot.Advance(n,r,Dt,ex.Next(n,r,Dt));
        slot.Save(n,false);
        if (n.Scene!=Q::Reception) continue;
        if (!arrived) { resume(); arrived=true; }
        if (!registered && n.Halted()) { resume(); registered=true; }
        if (n.Scanning || n.Talking()) assert(!CP::Capture(n));
        if (worn!=n.Gear.Equipped()) { resume(); ++changes; }
    }
    assert(arrived && registered && changes==3 && n.Scene==Q::Underworks);
    assert(!CP::Snapshot(n));
    n.Gear.SetEquipped(Equipment::Owner,false);
    slot.Save(n,true);
    Q title; SnowRescue spawn;
    ChapterSlot reader;
    reader.Open(dir,"restart");
    Q::Input use{0,0,true},fresh{0,0,false,true};
    reader.Advance(title,spawn,Dt,fresh);
    assert(reader.ConfirmNew && title.Scene==Q::Prologue);
    reader.Advance(title,spawn,Dt,use);
    assert(!reader.ConfirmNew && title.Scene==Q::Prologue);
    reader.Advance(title,spawn,Dt,use);
    assert(title.Halted() && title.Gear.Constitution()==14 && durable(title,n));
    title.Retry(spawn);
    reader.Advance(title,spawn,Dt,fresh);
    reader.Advance(title,spawn,Dt,fresh);
    assert(title.Scene==Q::Escape && !title.Registered && title.Choice==Q::Unknown);
    title.Advance(spawn,2,{});
    title.Advance(spawn,Dt,use);
    reader.Save(title,false);
    ChapterSlot replaced;
    replaced.Open(dir,"new");
    title={};
    replaced.Advance(title,spawn,Dt,use);
    assert(title.Scene==Q::Home && !title.Gear.Equipped() && !title.Dressed);
}

static void localFailures(const std::filesystem::path& dir)
{
    namespace fs=std::filesystem;
    using State=ChapterSlot::State;
    using Notice=ChapterSlot::Notice;
    ChapterSlot slot;
    slot.Open(dir,"test");
    Q n; SnowRescue r;
    n.Go(r,Q::Home,665,520);
    slot.Save(n,false);
    const auto file=dir/"opening.sav";
    auto bytes=[&] {
        std::ifstream in(file,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in),{});
    };
    auto write=[&](const std::string& data) { std::ofstream(file,std::ios::binary)<<data; };
    const auto initial=bytes();
    assert(initial==CP::Snapshot(n));
    n.Tester=true;
    // An actual open failure in the staging area, followed by a manual retry.
    fs::create_directory(dir/"test.tmp");
    slot.Save(n,false);
    assert(slot.Message==Notice::Failed && bytes()==initial);
    fs::remove(dir/"test.tmp");
    slot.Save(n,true);
    assert(slot.Message==Notice::Saved && bytes()==CP::Snapshot(n));
    ChapterSlot restarted;
    restarted.Open(dir,"restart");
    Q restored;
    restarted.Advance(restored,r,Dt,{0,0,true});
    assert(restored.Scene==Q::Home && restored.Tester);
    // A second session must not replace a newer successful save.
    n.Seen=true;
    restarted.Save(n,false);
    slot.Save(n,true);
    assert(slot.Message==Notice::Failed && bytes()==CP::Snapshot(n));
    for (const auto& [data,want]:std::vector<std::pair<std::string,State>>{
        {"",State::Damaged},{initial.substr(0,50),State::Damaged},
        {std::string(CP::MaxBytes+1,'x'),State::Damaged},
        {"undercast-checkpoint=99\nend\n",State::Unsupported},
        {with(initial,"registered","yes"),State::Damaged},
        {with(initial,"opening.jacket","yes"),State::Damaged}})
    {
        write(data);
        slot.Save(n,true); // Changed under the running game.
        assert(slot.Message==Notice::Failed && bytes()==data);
        ChapterSlot damaged;
        damaged.Open(dir,"restart");
        assert(damaged.Status==want);
        Q start;
        damaged.Advance(start,r,Dt,{0,0,true});
        assert(start.Scene==Q::Escape);
        damaged.Save(n,false);
        damaged.Save(n,true);
        assert(bytes()==data);
    }
}

static void landingSave(const std::filesystem::path& dir,bool help)
{
    // Start from a version 2 desk file, then reopen before and after committing the clear.
    CP desk;
    desk.Place=Q::Reception;
    desk.Route=help ? Q::Together : Q::Alone;
    desk.Rescued=desk.Seen=desk.Dressed=desk.Found=desk.Met=desk.Registered=true;
    desk.Diagram=desk.Powered=!help;
    desk.Jacket=help;
    std::filesystem::create_directory(dir);
    const auto file=dir/"opening.sav";
    std::ofstream(file,std::ios::binary)<<desk.Write();
    auto resume=[&](Q& n,SnowRescue& r) {
        ChapterSlot slot;
        slot.Open(dir,"landing");
        assert(slot.Status==ChapterSlot::State::Ready);
        slot.Advance(n,r,Dt,{0,0,true});
        return slot;
    };
    Q n; SnowRescue r;
    auto slot=resume(n,r);
    assert(n.Halted());
    slot.Advance(n,r,Dt,{0,0,true});
    n.Encounter.State=PumpRoom::Won;
    slot.Save(n,false);
    slot.Save(n,true);
    Q before; SnowRescue first;
    resume(before,first);
    assert(before.Halted() && before.InRing(first));

    slot.Advance(n,r,Dt,{0,0,true});
    const auto start=r;
    slot.Save(n,false);
    n.Advance(r,1,{1,0});
    assert(r.X>start.X);
    for (bool manual:{false,true})
    {
        if (manual)
        {
            slot.Save(n,true);
            assert(slot.Message==ChapterSlot::Notice::Saved);
        }
        Q loaded; SnowRescue spawn;
        resume(loaded,spawn);
        assert(loaded.Scene==Q::Landing && spawn.X==start.X && spawn.Y==start.Y && !spawn.Moving);
        assert(durable(n,loaded) && loaded.Registered && loaded.Companion==Q::Contestant);
        assert(loaded.Gear.Equipped()==help && loaded.Gear.Constitution()==(help ? 14 : 12));
        loaded.Advance(spawn,Dt,{1,0,true});
        assert(spawn.Moving && loaded.Scene==Q::Landing);
    }
    const auto saved=CP::Snapshot(n).value();
    CP parsed;
    assert(CP::Read(with(with(saved,"opening.jacket","no"),"registered","no"),parsed)==E::Inconsistent);
    assert(CP::Read(with(saved,help ? "met" : "powered","no"),parsed)==E::Inconsistent);
    n.Companion=Q::Property;
    assert(!CP::Snapshot(n));
}

static void investigationSave(const std::filesystem::path& dir,bool keeperFirst)
{
    CP c;
    c.Place=Q::Landing;
    c.Route=keeperFirst ? Q::Together : Q::Alone;
    c.Rescued=c.Seen=c.Dressed=c.Found=c.Met=c.Registered=true;
    c.Diagram=c.Powered=!keeperFirst;
    const auto old=c.Write();
    assert(old.find("landing.clues")==std::string::npos);
    std::filesystem::create_directory(dir);
    std::ofstream(dir/"opening.sav",std::ios::binary)<<old;
    auto open=[&](Q& n,SnowRescue& r) {
        ChapterSlot slot;
        slot.Open(dir,"investigation");
        assert(slot.Status==ChapterSlot::State::Ready);
        slot.Advance(n,r,Dt,{0,0,true});
        assert(n.Scene==Q::Landing && !n.Talking() && n.Choice==c.Route);
        return slot;
    };
    Q n; SnowRescue r;
    auto slot=open(n,r);
    assert(!n.HeardRequest && !n.InspectedWheel);
    NightExercise route;
    for (int step=0;step<2;++step)
    {
        const auto target=n.Goal();
        for (int i=0;i<500 && !n.Talking();++i) n.Advance(r,Dt,route.Next(n,r,Dt));
        assert(n.Talking() && !CP::Capture(n));
        slot.Save(n,true);
        Q before; SnowRescue spawn;
        open(before,spawn);
        assert(before.Goal()==target);
        n.Advance(r,Dt,{0,0,false,true});
        slot.Save(n,false);
        n={};
        slot=open(n,r);
        assert(n.HeardRequest==(keeperFirst || step) && n.InspectedWheel==(!keeperFirst || step));
        assert(n.Goal()==(step ? Q::Passage : keeperFirst ? Q::Waterwheel : Q::Resident));
        n.Interact(r,target);
        assert(n.Speech.size()==1);
        n.Advance(r,Dt,{0,0,true});
    }
    const auto complete=CP::Snapshot(n).value();
    CP parsed;
    assert(CP::Read(with(complete,"place","reception"),parsed)==E::Inconsistent);
    assert(CP::Read(with(complete,"landing.clues","other"),parsed)==E::OutOfRange);
    assert(CP::Read(complete.substr(0,complete.size()-4)+"landing.clues=wheel\nend\n",parsed)==E::Malformed);
}

static void passageSave(const std::filesystem::path& dir,bool mechanical)
{
    CP c;
    c.Place=Q::Landing; c.Route=Q::Together;
    c.Rescued=c.Seen=c.Dressed=c.Found=c.Met=c.Registered=true;
    c.HeardRequest=c.InspectedWheel=true;
    const auto old=c.Write();
    assert(old.find("landing.passage")==std::string::npos);
    std::filesystem::create_directory(dir);
    std::ofstream(dir/"opening.sav",std::ios::binary)<<old;
    auto resume=[&](Q& n,SnowRescue& r) {
        ChapterSlot slot;
        slot.Open(dir,"passage");
        assert(slot.Status==ChapterSlot::State::Ready);
        slot.Advance(n,r,Dt,{0,0,true});
        assert(n.Scene==Q::Landing && n.Carry() && !n.Talking() && n.Screen==Q::Walk && n.Clear(r.X,r.Y));
        return slot;
    };
    Q n; SnowRescue r;
    auto slot=resume(n,r);
    NightExercise route;
    route.Mechanical=mechanical;
    bool attempted=false, crossed=false;
    for (int i=0;i<900 && n.PassageBy==Q::Blocked;++i)
    {
        slot.Advance(n,r,Dt,route.Next(n,r,Dt));
        const bool interrupt=(!attempted && (n.Away() || n.Screen==Q::Release)) ||
            (!crossed && n.Raising() && r.Y<410);
        slot.Save(n,interrupt);
        if (n.Screen!=Q::Walk) assert(!CP::Capture(n));
        if (interrupt)
        {
            Q loaded; SnowRescue spawn;
            resume(loaded,spawn);
            assert(CP::Snapshot(loaded)==old && loaded.Goal()==Q::Passage && !loaded.PuzzleTime);
            if (attempted) crossed=true;
            attempted=true;
        }
    }
    assert(attempted && crossed && n.PassageBy==(mechanical ? Q::Bypassed : Q::Scouted));
    const auto completed=CP::Snapshot(n).value();
    for (int i=0;i<2;++i)
    {
        Q loaded; SnowRescue spawn;
        auto again=resume(loaded,spawn);
        assert(loaded.PassageBy==n.PassageBy && spawn.X==r.X && spawn.Y==r.Y);
        loaded.Advance(spawn,Dt,{0,0,true});
        again.Save(loaded,true);
        assert(!loaded.Talking() && loaded.Goal()==Q::None && CP::Snapshot(loaded)==completed);
    }
    CP parsed;
    assert(CP::Read(with(completed,"landing.clues","wheel"),parsed)==E::Inconsistent);
    assert(CP::Read(with(completed,"landing.passage","scouting"),parsed)==E::OutOfRange);
    assert(CP::Read(completed.substr(0,completed.size()-4)+"landing.passage=scouted\nend\n",parsed)==E::Malformed);
}

static void localSaves()
{
    namespace fs=std::filesystem;
    const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir=fs::temp_directory_path()/("undercast-slot-"+std::to_string(stamp));
    assert(fs::create_directory(dir));
    localRoute(dir/"gate",true);
    localRoute(dir/"lift",false);
    localFailures(dir/"failures");
    landingSave(dir/"landing-gate",true);
    landingSave(dir/"landing-lift",false);
    investigationSave(dir/"keeper-first",true);
    investigationSave(dir/"wheel-first",false);
    passageSave(dir/"scout",false);
    passageSave(dir/"brake",true);
    fs::remove_all(dir);
    printf("Local save tests passed (two routes, registration, gear, restart, failed and protected writes)\n");
}

static void progressRestore()
{
    // Literal version 2 records from before XP, including a pre-investigation landing.
    const std::string prefix="undercast-checkpoint=2\nchapter=opening\nplace=landing\nrescue=caught\n"
        "route=together\nseen=yes\ndressed=yes\ntester=no\nprint=no\nfound=yes\nmet=yes\ndiagram=no\n"
        "powered=no\nregistered=yes\nopening.jacket=no\n";
    const auto dir=std::filesystem::temp_directory_path()/("undercast-progress-"+
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(std::filesystem::create_directory(dir));
    const auto file=dir/"opening.sav";
    Q n; SnowRescue r;
    for (auto solution:{Q::Scouted,Q::Bypassed,Q::Blocked})
    {
        const auto text=prefix+(solution==Q::Blocked ? "" : solution==Q::Scouted ?
            "landing.clues=both\nlanding.passage=scouted\n" : "landing.clues=both\nlanding.passage=bypassed\n")+"end\n";
        const Progression expected=solution==Q::Blocked ? Progression{{60,0},{40,0}} :
            solution==Q::Scouted ? Progression{{60,20},{40,60}} : Progression{{60,40},{40,0}};
        std::ofstream(file,std::ios::binary)<<text;
        assert(CP::Restore(text,n,r)==E::None && n.Progress()==expected);
        for (int pass=0;pass<3;++pass)
        {
            ChapterSlot slot;
            slot.Open(dir,"progress");
            n={};
            slot.Advance(n,r,Dt,{0,0,true});
            assert(n.Scene==Q::Landing && !n.ShowGain && !n.Talking() && n.Progress()==expected);
            slot.Advance(n,r,Dt,{0,0,false,false,false,true});
            assert(n.Screen==Q::Inventory && CP::Snapshot(n)==text);
            slot.Save(n,true);
            assert(slot.Message==ChapterSlot::Notice::Saved);
            assert(CP::Restore(text,n,r)==E::None && n.Screen==Q::Walk && n.Progress()==expected);
        }
    }
    assert(CP::Restore(with(prefix+"end\n","place","reception"),n,r)==E::None);
    assert(n.Halted() && n.Progress()==Progression{});
    std::filesystem::remove_all(dir);
    printf("Legacy progress passed (isolated slot, repeated restores, both gallery routes, desk reset)\n");
}

static void oilskinRestore()
{
    using Offer=Equipment::Offer;
    constexpr auto oil=Equipment::Coat::Oilskin;
    const Q::Input use{0,0,true}, alt{0,0,false,true}, bag{0,0,false,false,false,true};
    const std::string old="undercast-checkpoint=2\nchapter=opening\nplace=landing\nrescue=caught\n"
        "route=alone\nseen=yes\ndressed=yes\ntester=no\nprint=no\nfound=yes\nmet=yes\ndiagram=yes\n"
        "powered=yes\nregistered=yes\nopening.jacket=yes\nlanding.clues=both\n";
    CP parsed;
    assert(CP::Read(old+"landing.oilskin=stored\nend\n",parsed)==E::Inconsistent);
    const auto through=old+"landing.passage=bypassed\n";
    assert(CP::Read(through+"landing.oilskin=worn\nend\n",parsed)==E::Inconsistent);
    assert(CP::Read(through+"landing.oilskin=lost\nend\n",parsed)==E::OutOfRange);
    assert(CP::Read(through+"landing.oilskin=declined\nlanding.oilskin=stored\nend\n",parsed)==E::Malformed);
    const auto dir=std::filesystem::temp_directory_path()/("undercast-oilskin-"+
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(std::filesystem::create_directory(dir));
    for (bool take:{true,false})
    {
        const std::string text=through+"end\n";
        std::ofstream(dir/"opening.sav",std::ios::binary)<<text;
        Q n; SnowRescue r;
        ChapterSlot slot;
        auto press=[&](Q::Input i){ slot.Advance(n,r,Dt,i); slot.Save(n,false); };
        auto restart=[&](Offer choice,int con){
            n={}; slot={};
            slot.Open(dir,"oilskin");
            press(use);
            assert(n.Scene==Q::Landing && n.Screen==Q::Walk && n.Gear.Decision()==choice);
            assert(n.Gear.Constitution()==con && n.Gear.Equipped(oil)==(con==16) && n.Gear.Equipped()==(con==14));
            assert(n.Progress()==Progression::AfterFight(Progression::BrakeBypass));
            press(bag); press(alt);
            assert(n.Viewing==(choice==Offer::Declined ? Q::Page::Jacket : Q::Page::Oilskin));
        };
        restart(Offer::Pending,14);
        assert(CP::Snapshot(n)==text);
        restart(Offer::Pending,14);
        press(take ? use : alt);
        if (!take) { restart(Offer::Declined,14); continue; }
        restart(Offer::Accepted,14);
        press(use);
        restart(Offer::Accepted,16);
        press(use);
        restart(Offer::Accepted,12);
        press(alt); press(use);
        restart(Offer::Accepted,14);
    }
    std::filesystem::remove_all(dir);
    printf("Gallery save passed (earlier save, unresolved, declined, stored, worn and removed)\n");
}

static void achievementRestart()
{
    // Start with an earlier save, then quit on the very frame of the award.
    const auto dir=std::filesystem::temp_directory_path()/("undercast-award-"+
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(std::filesystem::create_directory(dir));
    const Q::Input resume{0,0,true}, fresh{0,0,false,true};
    for (bool mechanical:{false,true})
    {
        CP c;
        c.Place=Q::Landing; c.Route=Q::Together;
        c.Rescued=c.Seen=c.Dressed=c.Found=c.Met=c.Registered=true;
        c.HeardRequest=c.InspectedWheel=true;
        // The public pass doesn't prevent Jack from powering the lift himself.
        c.Diagram=c.Powered=true;
        std::ofstream(dir/"opening.sav",std::ios::binary)<<c.Write();
        ChapterSlot slot;
        slot.Open(dir,"award");
        Q n; SnowRescue r;
        slot.Advance(n,r,Dt,resume);
        assert(!n.Achievement() && !n.Announcement());
        NightExercise route;
        route.Mechanical=mechanical;
        for (int i=0;i<900 && !n.Announcement();++i)
            slot.Advance(n,r,Dt,route.Next(n,r,Dt));
        assert(n.Announcement() && n.Achievement());
        const auto history=n.Audiences();
        assert(history.Jack.Lift==AudienceHistory::Reaction::Admiration);
        const std::string award=n.Achievement();
        slot.Save(n,false);
        for (int i=0;i<2;++i)
        {
            ChapterSlot restart;
            restart.Open(dir,"restart");
            Q loaded; SnowRescue spawn;
            restart.Advance(loaded,spawn,Dt,resume);
            assert(loaded.Achievement() && award==loaded.Achievement() && !loaded.Announcement());
            assert(loaded.Audiences()==history && CP::Snapshot(loaded)==CP::Snapshot(n));
            restart.Save(loaded,true);
        }
        Q next; SnowRescue start;
        slot.Advance(next,start,Dt,fresh);
        slot.Advance(next,start,Dt,fresh);
        assert(next.Scene==Q::Escape && next.Audiences()==AudienceHistory{} && !next.Achievement());
    }
    std::filesystem::remove_all(dir);
    printf("Achievement restart passed (immediate autosave, repeated resume and new game)\n");
}

int main()
{
    achievementRestart();
    oilskinRestore();
    progressRestore();
    localSaves();
    routes();
    clean();
    invalid();
    printf("Checkpoint tests passed\n");
    return 0;
}
