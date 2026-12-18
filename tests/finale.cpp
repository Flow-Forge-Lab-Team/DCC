// Input and checkpoint regressions for the last stretch of the chapter.
static void TestRecovery()
{
    using S=Spillway;
    // Keep the same foot forward through a turn, including the seam at zero.
    S Run;
    auto& Jack=Run.Jack;
    for (int I=0; I<=48; ++I)
    {
        double A=I*3.141592653589793/24;
        Jack.Look={.37*std::sin(A),.37*std::cos(A)};
        int Start=I%48*S::TravelPoses;
        assert(S::JackPose(Jack,0)==Start);
        assert(S::JackPose(Jack,32)==48*S::TravelPoses+44*S::Bearing(Jack.Look)+12);
        assert(S::JackPose(Jack,63)<S::Poses);
    }
    auto Move=[&](double Speed,bool Sprint=false) {
        Run.Act(Jack,{{Speed,0},false,false,false,Sprint},0,.05,false);
        return S::JackPose(Jack,0)-S::JackIdle(Jack.Look);
    };
    int Walk=Move(.4);
    assert(Walk>=6 && Walk<6+S::StrideFrames);
    double Phase=Jack.Stride;
    int Jog=Move(1);
    assert(Jog>=6+S::StrideFrames && Jog<6+2*S::StrideFrames);
    assert(std::abs(Jack.Stride-Phase-.05*S::WalkSpeed/154)<1.e-8);
    Phase=Jack.Stride;
    int Sprint=Move(1,true);
    assert(Sprint>=6+2*S::StrideFrames && Sprint<S::TravelPoses);
    assert(std::abs(Jack.Stride-std::fmod(Phase+.075*S::WalkSpeed/194,1.))<1.e-8);
    // A lightly tilted stick can still walk with the sprint toggle on.
    assert(Move(.24,true)<6+S::StrideFrames && Jack.Pace==S::Gait::Walk);
    // The same speed near the boundary should hold the last stable gait.
    Move(.53);
    assert(Jack.Pace==S::Gait::Walk);
    Move(.61);
    Move(.53);
    assert(Jack.Pace==S::Gait::Jog);
    assert(Move(0)==0);
    Jack.At={1156,500};
    assert(Move(1,true)==0 && !Jack.Running);
    // On the last recovery step the stick can already be moving Jack.
    // A fresh attack in the buffer should go straight through guard.
    auto Finish=[](double X, double Stick, bool Repeat, int Weapon=0, bool Power=false, double Dt=.016) {
        S Room;
        auto& P=Room.Jack;
        P.At={X,500};
        Room.Act(P,{{1,0},!Power,false,Power},Weapon,Dt,false);
        for (int I=0; I<90 && P.Strike; ++I)
            Room.Act(P,{{Stick,0},Repeat},Weapon,Dt,false);
        assert(!P.Strike);
        return Room;
    };
    S Forward=Finish(578,1,false);
    auto& Out=Forward.Jack;
    assert(Out.At.X>578 && S::JackPose(Out,0)-S::JackIdle(Out.Look)>=6);
    auto Last=Out.Stride;
    Forward.Act(Out,{{1,0}},0,.016,false);
    assert(Out.Running && std::abs(Out.Stride-Last-.016*S::WalkSpeed/154)<1.e-8);
    assert(!Finish(578,0,false).Jack.Running);
    assert(!Finish(1156,1,false).Jack.Running);
    assert(!Finish(578,1,true).Jack.Running);
    // The power mace ends on a 30 Hz boundary, within floating point error.
    auto Heavy=Finish(578,1,false,1,true,1./30);
    auto T=S::Swing(1,true);
    assert(Heavy.Jack.Running && !Finish(1156,1,false,1,true,1./30).Jack.Running);
    assert(std::abs(Heavy.Jack.At.X-578-.70*S::WalkSpeed*.64*(T.End-T.Contact))<1.e-8);
    assert(PumpRoom::RollTravel(.2*PumpRoom::DodgeTime)>.99);
    for (int Gear=0;Gear<4;++Gear)
    {
        S A;
        A.Gear=Gear;
        A.Advance(A.Swing(Gear,false).Contact-.055,{{1,0},true},{},true);
        A.Advance(.02,{{0,-1},false,true},{},true);
        assert(!A.Jack.Dodge && A.Mobs[0].Life==S::PracticeLife);
        A.Advance(.04,{},{},true);
        assert(A.Connected && A.Mobs[0].Life==S::PracticeLife-1);
        A.Advance(.02,{{1,0}},{},true);
        assert(A.Jack.Dodge && A.Jack.Look.Y<-.99);
        for (int I=0; I<60; ++I) A.Advance(1./60,{},{},true);
        assert(!A.Jack.Dodge && !A.Jack.Rest && A.Mobs[0].Life==S::PracticeLife-1);
        S B;
        B.Gear=Gear;
        for(int I=0;I<120;++I) B.Advance(1./60,{{1,0},true},{},true);
        assert(B.Jack.At.X>700);
    }
}

static void TestFieldKit()
{
    using G=PumpGallery;
    using D=Drainage;
    Equipment Bag;
    G R;
    R.Enter(true,{});
    for (int I=0;I<4;++I)
    {
        assert(R.Unlocked==I+1);
        for(int J=0; J<=I; ++J)
        {
            R.Pending=1;
            R.Play(.02,{},{},false,false,false,Bag);
            assert(R.Gear==(J+1)%(I+1));
        }
        if (I==3) break;
        for (int Wave=0; Wave<3 && !R.Cleared; ++Wave)
        {
            for (auto& E:R.Mobs) E.Life=0;
            R.Resolve(.02,false,false);
            if (R.Interval) R.Play(1.7,{},{},false,false,false,Bag);
            if (R.Choosing())
            {
                R.Jack.At=G::Bed(false);
                R.Play(.02,{},{},false,true,false,Bag);
            }
        }
        assert(R.Cleared && R.Unlocked==I+2);
        if (R.Hoist) R.Play(R.Hoist,{},{},false,false,false,Bag);
        R.Jack.At=G::Arch;
        R.Play(.02,{},{},false,true,false,Bag);
    }
    assert(R.Zone==G::Confluence);
    R.Jack.At=R.Mark();
    R.Play(.02,{},{},false,true,false,Bag);
    assert(R.PursuingOrder);
    auto Join=R;
    Join.Play(.02,{},{{0,1}},true,false,false,Bag);
    assert(!Join.PursuingOrder && Join.Cat.Look.Y>.99);
    // Player two can leave on the blind side of a sluice.
    Join.Cat.At={450,706};
    Join.Jack.At=Join.Mark(1);
    Join.Play(.02,{},{},false,true,false,Bag);
    for (int I=0;I<240 && !Join.Clever;++I)
    {
        Join.Play(.02,{},{},false,false,false,Bag);
        assert(Join.Floor(Join.Cat.At));
    }
    assert(Join.Clever);
    for (int I=0;I<240 && !R.Clever;++I) R.Play(.02,{},{},false,false,false,Bag);
    assert(R.Clever && !R.PursuingOrder);

    R.Enter(true,{D::Primed,D::Loose,false,4});
    auto Kit=[&](bool Toggle,bool Next=false,bool Equip=false,bool Fit=false) {
        assert(R.KitInput(Toggle,Next,Equip,Fit));
    };
    Kit(true);
    R.Play(.05,{{1,1},true},{},true,true,false,Bag);
    assert(R.Time==0 && R.Kit && R.Progress.Gem==D::Loose);
    Kit(false,false,false,true);
    assert(R.Infused() && !R.Kit && R.Progress.Gem==D::Sword);
    // The long edge reaches beyond an ordinary quick strike.
    for (auto& M:R.Mobs) M.Life=0;
    R.Mobs[2]={R.Along(R.Jack.At,{1,0},182),4};
    auto Plain=R;
    Plain.Progress.Gem=D::Loose;
    for (G* Room:{&Plain,&R}) Room->Play(.125,{{1,0},true},{},true,false,false,Bag);
    assert(!Plain.Connected && R.Connected && R.Mobs[2].Recoil);
    assert(R.Mobs[2].DrawAt().X<R.Mobs[2].At.X);
    R.Play(.3,{},{},true,false,false,Bag);
    Kit(true);
    Kit(false,true);
    Kit(false,false,false,true);
    assert(R.Kit && R.Progress.Gem==D::Sword);
    Kit(false,false,true);
    assert(R.Gear==1 && !R.Infused() && R.Available(R.Jack.At,false)!=R.Recover);
    R.Jack.At=G::Bench;
    R.Play(.01,{},{},true,true,false,Bag);
    assert(R.Progress.Gem==D::Loose);
    Kit(true);
    Kit(false,false,false,true);
    assert(R.Progress.Gem==D::Mace && R.Infused());
    R.Jack.At=G::Plate;
    R.Mobs[2]={R.Along(R.Jack.At,{-1,0},155),4};
    R.Play(.32,{{1,0},false,false,true},{},true,false,false,Bag);
    assert(R.Mobs[2].Life==4 && R.Connected);
}

static void TestStampTiming()
{
    using G=PumpGallery;
    Equipment Bag;
    auto Ready=[&](bool Pair) {
        G R;
        R.Enter(true,{Drainage::Running,Drainage::Missing,false,4});
        R.Jack.At=G::Plate;
        R.Play(.02,{},{},Pair,true,false,Bag);
        (Pair ? R.Cat : R.Jack).At={665,441};
        while (!R.LockedOn && R.Time<4) R.Play(.02,{},{},Pair,false,false,Bag);
        assert(R.LockedOn && R.Locked.X==665 && R.PressFrame()==-1);
        return R;
    };
    // A press on the first gold frame must count even when the impact
    // falls between two ticks. Neither seat should need to wait a frame.
    for (bool Pair:{false,true}) for (double Dt:{1./30,1./60,.08})
    {
        auto R=Ready(Pair);
        assert(R.CustodianPose()>=8 && R.CustodianPose()<24);
        while (R.UntilStamp>G::Timely) R.Play(Dt,{},{},Pair,false,false,Bag);
        assert(R.CustodianPose()==24);
        G::Input Dodge{{1,0},false,true};
        R.Play(Dt,Pair ? G::Input{} : Dodge,Pair ? Dodge : G::Input{},Pair,false,false,Bag);
        while (R.LockedOn)
        {
            int Frame=R.CustodianPose();
            assert(Frame>=24 && Frame<32);
            if (R.UntilStamp<=.2) assert(R.PressFrame()>=0 && R.PressFrame()<5 && R.DustFrame()==-1);
            R.Play(Dt,{},{},Pair,false,false,Bag);
        }
        // Only the impact may put the stamps on the ground and expose the core.
        assert(R.Counter && !R.Damage && R.CustodianPose()==44);
        assert(R.PressFrame()==5 && R.DustFrame()==0 && R.FurnaceFrame()==-1);
        for (int I=0; I<10; ++I) R.Play(.02,{},{},Pair,false,false,Bag);
        assert(R.PressFrame()==10 && R.DustFrame()==6 && R.FurnaceFrame()==2);
        R.Counter=0;
        assert(R.FurnaceFrame()==-1);
        for (int I=0; I<65; ++I) R.Play(.02,{},{},Pair,false,false,Bag);
        assert(R.PressFrame()==-1 && R.DustFrame()==-1);
    }
    // One player can time the dodge on the very stamp that costs the pair
    // their last guard. There is no playable counter after a defeat.
    {
        auto R=Ready(true);
        R.Damage=R.Capacity()-1;
        R.Jack.At=R.Locked;
        while (R.UntilStamp>G::Timely) R.Play(.02,{},{},true,false,false,Bag);
        R.Play(.02,{},{{1,0},false,true},true,false,false,Bag);
        while (R.LockedOn) R.Play(.02,{},{},true,false,false,Bag);
        assert(R.Defeated && R.CustodianPose()==32);
    }
    // A companion following Jack should clear his stamp without earning a
    // human counter. A player joining mid-leap gets immediate steering.
    for (double Dt:{1./120,1./60,1./30,.08})
    {
        auto R=Ready(false);
        R.Cat.At=R.Locked;
        while (R.LockedOn && !R.Cat.Dodge) R.Play(Dt,{},{},false,false,false,Bag);
        assert(R.Cat.Dodge);
        auto Join=R;
        double X=Join.Cat.At.X;
        Join.Play(Dt,{},{{1,0}},true,false,false,Bag);
        assert(Join.Cat.At.X>X && !Join.Cat.Dodge && !Join.Cat.Rest);
        while (R.LockedOn) R.Play(Dt,{},{},false,false,false,Bag);
        assert(R.Shock && !R.Counter && !R.Cat.Hurt && R.Damage==1);
    }
    for (bool Pair:{false,true})
    {
        G R=Ready(Pair);
        auto Step=[&](G::Input Move){
            R.Play(.02,Pair ? G::Input{} : Move,Pair ? Move : G::Input{},Pair,false,false,Bag);
        };
        while (R.UntilStamp>.21) Step({});
        Step({{1,0},false,true});
        for (int I=0;I<24;++I) Step({});
        assert(R.Counter>0 && !R.Damage && R.CustodianPose()>=44);
        auto Missed=R;
        for (int I=0;I<95;++I)
        {
            Missed.Play(.02,{},{},Pair,false,false,Bag);
            assert((Missed.CustodianPose()>=44)==(Missed.Counter>0));
            if (!Missed.Shock && Missed.Counter>.2) assert(Missed.CustodianPose()==55);
        }
        assert(!Missed.Counter && Missed.CustodianPose()<8);
        const int Initial=R.Mobs[1].Life;
        Step({{1,0},true});
        for (int I=0;I<28;++I) Step({});
        assert(!R.Counter && R.CounterHit && R.Mobs[1].Life==Initial-4);
        assert(R.CustodianPose()<8);
        Step({{1,0},true});
        for (int I=0;I<10;++I) Step({});
        assert(R.Mobs[1].Life==Initial-5);
    }
    for (int Scenario=0;Scenario<3;++Scenario)
    {
        auto R=Ready(false);
        // Stand still, leave the blast before dodging, or roll early enough
        // to escape but too soon to get the bonus.
        bool Rolled=false;
        for (int I=0;I<70 && R.LockedOn;++I)
        {
            bool Dodge=Scenario && !Rolled && R.UntilStamp<(Scenario==1 ? .2 : .4);
            Rolled|=Dodge;
            R.Play(.02,{{double(Scenario!=0),0},false,Dodge},{},false,false,false,Bag);
        }
        assert(R.Shock && !R.Counter && R.Damage==int(Scenario==0));
        assert(R.CustodianPose()==32);
    }
}

static void TestCustodian()
{
    TestStampTiming();
    using G=PumpGallery;
    using D=Drainage;
    using CP=ChapterCheckpoint;
    Equipment Bag;
    QuietNight N;
    N.Scene=QuietNight::Landing;
    N.Seen=N.Dressed=N.Found=N.Met=N.Registered=N.HeardRequest=N.InspectedWheel=true;
    N.Companion=QuietNight::Contestant;
    N.Choice=QuietNight::Together;
    N.PassageBy=QuietNight::Scouted;
    SnowRescue S;
    auto Old=CP::Snapshot(N).value();
    for (auto Extra:{"gallery.weapon=warhammer\n","gallery.outcome=broken\n",
         "gallery.rooms=4\ngallery.echo=unknown\n","gallery.rooms=4\ngallery.outcome=diverted\n",
         "gallery.rooms=4\ngallery.weapon=mace\ngallery.weapon=sword\n"})
    {
        assert(CP::Restore(Old.substr(0,Old.size()-4)+Extra+"end\n",N,S)!=CheckpointError::None);
        assert(CP::Snapshot(N).value()==Old);
    }
    G R;
    R.Enter(false,{D::Running,D::Warhammer,false,4,0,3});
    R.Jack.At=G::Plate;
    R.Play(.016,{},{},false,true,false,Bag);
    assert(R.Hearing && R.Infused() && !R.Page);
    for (int I=0; I<1800 && !R.Defeated; ++I) R.Play(.02,{},{},false,false,false,Bag);
    assert(R.Defeated && !R.Page && R.Progress.Result==D::Pending);
    R.Play(.02,{},{},false,true,false,Bag);
    assert(R.Hearing && !R.Defeated && R.Guard()==6 && R.Infused());
    for (int Strategy:{0,1,2})
    {
        auto Fight=R;
        int Phases=0,Leaps=0,Held=0,Gold=0,Transfers=0;
        for (int I=0; I<2700 && !Fight.Page; ++I)
        {
            Phases|=1<<Fight.PhaseIndex;
            int Frame=Fight.CustodianPose();
            assert(Frame>=0 && Frame<64);
            if (Fight.LockedOn && Frame==23) Held|=1<<Fight.PhaseIndex;
            if (Fight.LockedOn && Fight.UntilStamp<=G::Timely && Frame==24) Gold|=1<<Fight.PhaseIndex;
            if (Fight.Transfer && !Fight.Shock)
            {
                assert(Frame==0);
                Transfers|=1<<Fight.PhaseIndex;
            }
            G::Input A,B;
            bool Use=false;
            auto Go=[&](auto P,auto Target,G::Input& Move){
                if (G::Gap(P,Target)>7) Move.Stick=PumpRoom::Unit(G::To(P,Target));
            };
            if (Strategy==0)
            {
                Go(Fight.Jack.At,G::Plate,A);
                Use=!Fight.PursuingOrder && G::Gap(Fight.Jack.At,G::Plate)<10;
            }
            else if (Strategy==1)
            {
                if (!Fight.LockedOn) Go(Fight.Cat.At,Fight.Cover(),B);
                else B.Stick={-1,0};
            }
            else
            {
                auto Target=Fight.Mobs[1].At;
                if (G::Gap(Fight.Jack.At,Target)>125) Go(Fight.Jack.At,Target,A);
                else A.Attack=true;
            }
            Fight.Play(.02,A,B,Strategy==1,Use,false,Bag);
            if (Strategy==0)
            {
                if (Fight.Cat.Dodge && Fight.LockedOn) Leaps|=1<<Fight.PhaseIndex;
                assert(!Fight.Cat.Hurt && !Fight.Counter);
            }
            assert(!Fight.Defeated);
        }
        auto End=Strategy==2 ? D::Broken : D::Diverted;
        assert(Phases==7 && Fight.Page==1 && Fight.Progress.Result==End);
        assert(Transfers==6);
        if (Strategy!=2) assert(Held==7 && Gold==7);
        if (Strategy==0) assert(Leaps==7);
        if (Strategy==2) assert(Fight.Damage>=3 && Fight.Mobs[1].At.X>1100);
        N.Drain=Fight.Progress;
        auto Save=CP::Snapshot(N).value();
        for (int I=1; I<=3; ++I)
        {
            Fight.Play(.02,{},{},true,false,true,Bag);
            assert(Fight.Page==(I+1)%4);
        }
        assert(CP::Restore(Save,N,S)==CheckpointError::None && N.Drain==Fight.Progress);
        Fight.Enter(false,N.Drain);
        assert(!Fight.Hearing && !Fight.Page && Fight.Infused() && Fight.Available(G::Plate,true)==G::Report);
    }
    puts("Finale passed (earned kit, solo and co-op diversion, direct combat, report, restart)");
}
