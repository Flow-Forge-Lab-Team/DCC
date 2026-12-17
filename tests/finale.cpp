// Input and checkpoint regressions for the last stretch of the chapter.
static void TestRecovery()
{
    using S=Spillway;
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
        for (int Wave=0; Wave<3; ++Wave)
        {
            for (auto& E:R.Mobs) E.Life=0;
            R.Resolve(.02,false,false);
            if (Wave<2) R.Play(1.7,{},{},false,false,false,Bag);
        }
        assert(R.Cleared && R.Unlocked==I+2);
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

static void TestCustodian()
{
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
        int Phases=0;
        for (int I=0; I<2700 && !Fight.Page; ++I)
        {
            Phases|=1<<Fight.PhaseIndex;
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
            assert(!Fight.Defeated);
        }
        auto End=Strategy==2 ? D::Broken : D::Diverted;
        assert(Phases==7 && Fight.Page==1 && Fight.Progress.Result==End);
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
