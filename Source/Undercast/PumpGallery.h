#pragma once
#include "Drainage.h"
#include "Spillway.h"

// A visit owns live positions. Copy Progress back to the chapter only on
// real story visits, never from the menu preview or the practice rooms.
struct PumpGallery : Spillway
{
    static constexpr Point Wheel{560,429}, Chain{1175,166}, Bench{1335,182}, Plate{1028,492};
    static constexpr Point Catch{1175,386};
    Drainage Progress;
    Point EchoLook{};
    int EchoGear=0;
    bool Scout=false, Preview=false;
    double Pressure=0, RestoredFor=0, Notice=0;
    enum Action { None, Pull, Wind, Find, Fit, Recover, Finish, Flush, Cross, Retry,
                  Call, Challenge, Report, WakeBrutes, WakeRunners } Last=None;
    bool Kit=false;
    int Browse=0;
    // The chapter owns the earned weapon rack. Preview uses its own copy.
    void SyncKit()
    {
        Unlocked=Progress.Count();
        Socket=Progress.Mounted();
        Progress.Weapon=Gear;
    }
    bool KitInput(bool Toggle,bool Next,bool Equip,bool Bind)
    {
        if (Defeated || Page) return false;
        if (Toggle)
        {
            Kit=!Kit;
            Browse=Gear;
            return true;
        }
        if (!Kit) return false;
        if (Next) Browse=(Browse+1)%Unlocked;
        if ((!Bind || Progress.Gem==Drainage::Loose) && (Equip || Bind))
        {
            if (Bind) Progress.Gem=Drainage::Crystal(Drainage::Sword+Browse);
            Pending=0;
            if (!Jack.Strike && !Jack.Dodge) Gear=Browse;
            else Pending=Browse-Gear;
            SyncKit();
            Kit=false;
        }
        return true;
    }
    static constexpr Point Arch{836,310};
    int Seal=0, Clever=0, Plates=0;
    double Interval=0, Spray=0, Load[2]={}, Waking=0, RailTime=0;
    bool Cleared=false, Defeated=false;
    // Take up slack, then lower both weights in step with the grille.
    static constexpr double Tension=.24, Descent=.78, Stroke=Tension+Descent;
    double Hoist=0;
    bool SealStrike=false;
    double GateLift() const
    {
        // The seal index advances only after the interval between packs.
        double Remaining=std::min(1.,Hoist/Descent);
        return Seal+int(Interval>0 || Cleared)-Remaining*Remaining*(3-2*Remaining);
    }
    bool DoorOpen() const { return Cleared && !Hoist; }
    bool Choosing() const { return Zone==Nursery && Seal==1 && Hunters==Mixed; }
    int SporeFrame(int Side) const
    {
        if (Zone!=Nursery || Choosing()) return -1;
        const double Age=std::fmod(Time,10.)-(Side<0 ? 1.7 : 5.8);
        return Age>=0 && Age<4 ? int(Age*16) : -1;
    }
    static Point Bed(bool Right) { return {Right ? 1177. : 495.,537}; }
    int Capacity() const { return 6+Progress.Shards(); }
    int Guard() const { return std::max(0,Capacity()-Damage); }
    Point Valve(bool Right) const { return {Right ? 1380. : 292.,666}; }
    double Jet(double X) const
    {
        return Seal==0 ? 638 : (Seal==1 ? 431+.195*(X-293) : 431+.195*(1379-X));
    }
    bool InJet(Point P) const { return std::abs(P.Y-Jet(P.X))<65; }
    // Presentation only. Resolve still awards the seal on the press.
    static constexpr double Refill=1.5, Flight=.2, JetSpeed=2040;
    static constexpr double Landing=258, RunLength=1672-2*Landing;
    bool FromRight=false;
    int SweptMask=0;
    Point Pickup[10]{};
    bool Swept(int I) const { return Spray && (SweptMask&(1<<I)); }
    // The horn and the floor share a 30 fps clock. Six frames of flight
    // precede the two 39-frame banks of full and weak floor flow.
    int JetFrame() const
    {
        return Zone==Intake && Spray ? std::min(44,int((Refill-Spray)*30+1.e-8)) : -1;
    }
    int CurrentFrame() const
    {
        int Frame=JetFrame();
        return Frame<6 ? -1 : Frame-6+(SweptMask ? 0 : 39);
    }
    double Crest() const { return (Refill-Spray-Flight)*JetSpeed; }
    double JetAge(double X) const
    {
        // Signed seconds since the crest reached this point in the lane.
        double Downstream=(FromRight ? 1672-X : X)-Landing;
        return (Crest()-std::clamp(Downstream,0.,RunLength))/JetSpeed;
    }
    struct Ride { Point Feet; double Phase,Height; };
    Ride Tossed(int I) const
    {
        auto P=Pickup[I], OriginAt=Mobs[5].At;
        auto Away=PumpRoom::Unit(To(OriginAt,P));
        if (Gap(P,OriginAt)<1) Away={I%2 ? -1. : 1.,0};
        if (!(Scattered&(1<<I)))
        {
            double Run=std::min(1.,(SporeTime-Spores)/.56);
            return {Travel(P,Away,127*Run),Run,0};
        }
        double Delay=.155*std::clamp((Gap(P,OriginAt)-12)/157,0.,1.);
        double U=std::clamp((SporeTime-Spores-Delay)/.45,0.,1.);
        return {Travel(P,Away,145*U*(2-U)),U,63*4*U*(1-U)};
    }
    Ride Carried(int I) const
    {
        auto P=Pickup[I];
        double U=std::clamp(JetAge(P.X)/.48,0.,1.);
        double D=FromRight ? -1 : 1;
        // A faster central current carries two abreast on separate paths.
        double Offset=P.Y-Jet(P.X);
        double Space=D*((FromRight ? 229 : 1443)-P.X);
        double Travel=std::max(0.,std::min(Space,305-std::abs(Offset)));
        double X=P.X+D*Travel*U*(1.22-.22*U);
        return {{X,Jet(X)+Offset},U,(52-.42*std::clamp(Offset,-65.,65.))*4*U*(1-U)};
    }
    int Caught() const
    {
        int Count=0;
        for (auto& E:Mobs) if (E.Life && InJet(E.At)) ++Count;
        return Count;
    }
    Point SealAt(int Step,int I=0) const
    {
        if (Zone==Scales && Step==2) return {836-154*std::cos(RailTime*1.22),649};
        constexpr Point Targets[][2]={{{562,492},{1108,492}},{{1110,492},{572,551}},{{700,649},{836,368}}};
        return Targets[Step][I];
    }
    Point Mark(int I=0) const { return SealAt(Seal,I); }
    void Populate()
    {
        // Stagger the two packs. Later pairs close on opposite sides together.
        constexpr Point At[]={{836,491},{555,430},{1117,430},{344,575},{1328,575},
                              {836,463},{1082,565},{821,366},{1002,668},{612,668}};
        for (int I=0; I<10; ++I)
        {
            bool Spawn=I>=1 && !Cap(I) && I<=7+Seal;
            Mobs[I]={At[I],3.1+.83*((I+Seal)%4),0,0,-1,Spawn ? (I==1 ? 6 : 4)+Seal : 0};
        }
        if (Zone==Nursery)
        {
            for (int I:{3,4}) Mobs[I].At={I==3 ? 445. : 1227.,606};
            Mobs[5]={{836,513},3.8,0,0,-1,5};
            if (Hunters!=Mixed)
            {
                // Leave the entry side clear. Brutes close in a broad arc.
                // Runners split up and dive from alternate sides.
                bool Fast=Hunters==Runners;
                constexpr Point West[]={{424,378},{563,340},{340,607}};
                constexpr Point East[]={{1047,327},{1176,355},{1332,415},{1324,615}};
                Waking=.58;
                Mobs[5]={{Island(Fast ? 1 : -1).X,558},Fast ? 4.95 : 5.85,0,0,-1,5};
                for (int I=1; I<10; ++I)
                {
                    if (I==5) continue;
                    Mobs[I].Life=0;
                    if (I<=(Fast ? 4 : 3))
                        Mobs[I]={Fast ? East[I-1] : West[I-1],(Fast ? 1.35 : 2.16)+.55*I,0,0,-1,Fast ? 3 : 6};
                }
            }
        }
        if (Zone==Confluence)
        {
            for (int I:{3,4}) Mobs[I].At={I==3 ? 565. : 1107.,392};
            Mobs[9].At={671,641};
        }
        if (Zone==Scales)
        {
            SealStrike=false;
            Origin=At[0];
            Mobs[0]={Origin,4.25,0,0,-1,7};
            // First show the whole lane. Then cross between heavy stomps.
            // Leave room to follow the travelling seal on the last pass.
            for (int I=1; I<10; ++I) Mobs[I].Life=0;
            Hunters=Seal==1 ? Brutes : Mixed;
            if (Seal==1)
            {
                Mobs[1]={{747,350},2.5,0,0,-1,6};
                Mobs[2]={{935,656},3.6,0,0,-1,6};
            }
            if (Seal==2)
            {
                Mobs[1]={{387,438},3.8,0,0,-1,5};
                Mobs[2]={{1285,438},4.6,0,0,-1,5};
            }
        }
        Rush=Idle;
        Pressure=0;
        Load[0]=Load[1]=0;
        Plates=Baited=Scattered=SweptMask=0;
        Live=true;
    }

    void Enter(bool Scouted,Drainage Saved,bool Practice=false)
    {
        *this=PumpGallery{};
        StoryRoom=true;
        Preview=Practice;
        Scout=Scouted;
        Progress=Saved;
        Gear=Progress.Weapon;
        SyncKit();
        Zone=Chamber(Progress.Rooms);
        if (Zone!=Gallery)
        {
            Jack.At={777,716};
            Cat.At={895,716};
            Populate();
            Live=false; // Read the room before moving.
            return;
        }
        Jack.At={748,660};
        Cat.At={846,665};
        Origin={1164,395};
        Point Sites[]={Origin,{559,688},{670,410},{833,346},{1230,605},{963,435},{609,562},
                       {1354,527},{398,595},{700,738}};
        double Times[]={2.1,3.8,5.4,4.7,3.2,2.32,4.1,5.8,2.9,4.5};
        for(int I=0; I<10; ++I) Mobs[I]={Sites[I],Times[I],0,0,-1,Cap(I) ? 2 : 3};
        Live=Saved.Stage==Drainage::Primed;
    }

    Action Available(Point P,bool Duchess) const
    {
        if (Defeated) return Retry;
        if (Page) return None;
        if (Hearing) return Gap(P,Plate)<90 && !Duchess && !LockedOn ? Call : None;
        if (Cleared) return DoorOpen() && Gap(P,Arch)<116 ? Cross : None;
        if (Choosing())
        {
            if (Gap(P,Island(-1))<166) return WakeBrutes;
            if (Gap(P,Island(1))<166) return WakeRunners;
            return None;
        }
        if (Zone!=Gallery)
        {
            if (Interval || Spray) return None;
            if (Zone==Confluence && !Duchess) return Call;
            if (Zone!=Intake) return None;
            if ((Seal!=1 && Gap(P,Valve(false))<111) || (Seal!=2 && Gap(P,Valve(true))<111)) return Flush;
            return None;
        }
        if (Progress.Stage==Drainage::Cold)
        {
            if (Scout && (Gap(P,Chain)<85 || Gap(P,Catch)<90)) return Pull;
            if (!Scout && Gap(P,Wheel)<99) return Wind;
        }
        if (Gap(P,Bench)<87)
        {
            if (Progress.Gem==Drainage::Missing) return Find;
            if (!Duchess && Progress.Gem!=Drainage::Loose) return Recover;
        }
        if (Progress.Stage==Drainage::Running && Gap(P,Plate)<90)
            return Progress.Result==Drainage::Pending ? Challenge : Report;
        if (!Duchess && Progress.Gem==Drainage::Loose) return Fit;
        return None;
    }
    void Resolve(double Dt,bool Pair,bool Flushed)
    {
        bool Solved=Flushed || Scattered || Rush==OnSeal;
        if (Zone==Confluence)
        {
            // One pair of latching plates. A solo player can take both in
            // sequence. Two humans can split up and press them together.
            for (int I:{0,1})
            {
                auto On=[&](const Player& P){return !P.Hurt && !P.Dodge && Gap(P.At,Mark(I))<84;};
                if (Plates&(1<<I)) continue;
                Load[I]=On(Jack) || ((Pair || PursuingOrder) && On(Cat)) ? std::min(1.,Load[I]+Dt/.95) : 0;
                if (Load[I]>=1) Plates|=1<<I;
            }
            Solved=Plates==3;
        }
        if (!Solved)
            for (auto& E:Mobs) if (E.Life) return;
        if (Solved) ++Clever;
        if (Zone==Scales)
        {
            SealStrike=Rush==OnSeal;
            Hoist=Stroke;
        }
        if (Scattered) for (int I=1; I<10; ++I)
            Pickup[I]=Mobs[I].Life && !Cap(I) ? Mobs[I].DrawAt() : Point{};
        for (auto& E:Mobs)
            if (E.Life) { E.Life=0; E.Fading=.56; }
        Rush=Idle;
        Live=false;
        PursuingOrder=false;
        Damage=std::max(0,Damage-2);
        if (Seal<(Zone==Nursery ? 1 : 2)) Interval=Zone==Nursery ? .85 : 1.65;
        else
        {
            Cleared=true;
            ++Progress.Rooms;
            SyncKit();
            if (Clever) Progress.Badges|=1<<Zone;
        }
    }
#include "Custodian.inl"
    void Play(double Dt,Input One,Input Two,bool Pair,bool Use,bool Assist,Equipment& GearBag)
    {
        Paw=PawSound::Silent; // A paused or defeated room can skip Advance.
        if (Kit) return;
        if (Page)
        {
            if (Use || (Pair && Assist)) Page=(Page+1)%4;
            return;
        }
        if (Pair) PursuingOrder=false;
        if (Pair && CompanionLeap)
        {
            CompanionLeap=false;
            Cat.Dodge=Cat.Rest=0;
        }
        if (Hearing)
        {
            Counter=std::max(0.,Counter-Dt);
            CounterHit=std::max(0.,CounterHit-Dt);
            // Whether following Jack or baiting a vent, wait until the target is fixed.
            if (!Pair && LockedOn && UntilStamp<=.30 && !Cat.Rest && InStamp(Cat.At))
            {
                double Side=Cat.At.X<Locked.X ? -1. : 1.;
                if (std::abs(Cat.At.X-Locked.X)<8) Side=Cat.At.X<950 ? -1. : 1.;
                BeginRoll(Cat,{Side,0},true);
                CompanionLeap=true;
            }
        }
        Notice=std::max(0.,Notice-Dt);
        Spray=std::max(0.,Spray-Dt);
        Waking=std::max(0.,Waking-Dt);
        Hoist=std::max(0.,Hoist-Dt);
        if (!Defeated) for (auto& E:Mobs) E.Fading=std::max(0.,E.Fading-Dt);
        auto A=Use ? Available(Jack.At,false) : None;
        if (Pair && A==Call) A=None;
        bool ByCat=A==None && Pair && Assist;
        if (ByCat) A=Available(Cat.At,true);
        if (A==Retry || A==Cross)
        {
            bool Rematch=Hearing;
            bool Hide=Hidden;
            Enter(Scout,Progress,Preview);
            Hidden=Hide;
            if (Rematch) Summon();
            return;
        }
        if (Defeated) return;
        if (A==Challenge) { Summon(); return; }
        if (A==Report) { Page=1; Hidden=false; return; }
        if (A==Call)
        {
            if (!Pair)
            {
                PursuingOrder=true;
                Order=Hearing ? Cover() : Mark((Plates&1) || (!Plates && Gap(Jack.At,Mark())<Gap(Jack.At,Mark(1))));
            }
            A=None;
        }
        // Sample the same pack the player saw on the button press.
        bool Flushed=A==Flush && Caught()>=2;
        if (Zone!=Gallery)
        {
            if (Interval>0)
            {
                Interval=std::max(0.,Interval-Dt);
                if (!Interval)
                {
                    ++Seal;
                    if (!Choosing()) Populate();
                }
            }
            else if (Choosing())
            {
                if (A==WakeBrutes || A==WakeRunners)
                {
                    Hunters=A==WakeBrutes ? Brutes : Runners;
                    Populate();
                }
            }
            else if (!Cleared && !Live)
            {
                auto Moving=[](Input I){ return PumpRoom::Length(I.Stick)>.01 || I.Attack || I.Dodge || I.Power; };
                Live=Moving(One) || (Pair && Moving(Two)) || PursuingOrder;
            }
            if (A==Flush)
            {
                Spray=Refill;
                FromRight=(ByCat ? Cat : Jack).At.X>836;
                SweptMask=0;
                if (Flushed) for (int I=0; I<10; ++I)
                {
                    auto& E=Mobs[I];
                    if (!E.Life || !InJet(E.At)) continue;
                    SweptMask|=1<<I;
                    Pickup[I]=E.DrawAt();
                }
            }
        }
        else if (A!=None)
        {
            Last=A;
            Notice=2.5;
            if (A==Find || A==Recover) Progress.Gem=Drainage::Loose;
            else if (A==Fit)
            {
                if (GearBag.Equipped(Equipment::Coat::Oilskin)) Progress.Gem=Drainage::Oilskin;
                else
                {
                    GearBag.SetEquipped(Equipment::Owner,true);
                    Progress.Gem=Drainage::Jacket;
                }
            }
            else
            {
                Progress.Stage=Drainage::Primed;
                Live=true;
            }
        }
        SyncKit();
        Decoy=std::max(0.,Decoy-Dt);
        Point From=Jack.At;
        bool Rolling=Jack.Dodge>0;
        if (Hunters!=Mixed && Mobs[5].Life)
        {
            auto& P=Mobs[5].At;
            Point Nest{Hunters==Runners ? 1114. : 558.,638};
            P=Along(P,PumpRoom::Unit(To(P,Nest)),std::min(245*Dt,Gap(P,Nest)));
        }
        // The carriage brakes at lock and stays put until the beast returns.
        if (Zone==Scales && Seal==2 && Live && Mobs[0].Life && Rush==Idle)
            RailTime+=std::clamp(Mobs[0].Pulse-Warning,0.,Dt);
        Advance(Dt,One,Two,Pair,Zone==Scales ? Mark() : Point{});
        Progress.Weapon=Gear;
        if (!Rolling && Jack.Dodge && Progress.Active(GearBag))
        {
            EchoAt=From;
            EchoLook=Jack.Look;
            EchoGear=Gear;
            Decoy=2.6;
        }
        if (Progress.Stage==Drainage::Running) RestoredFor+=Dt;
        if (!Live) return;
        if (Hearing) return Stamp(Dt,Pair);
        if (!Guard()) { Live=false; Defeated=true; SweptMask=Scattered=0; return; }
        if (Zone!=Gallery) return Resolve(Dt,Pair,Flushed);
        bool Ghost=Decoy>0 && Gap(EchoAt,Plate)<90;
        bool Heavy=Rush==Down && Gap(Mobs[0].At,Plate)<90 &&
            Gap(Jack.At,Plate)>=90 && (!Pair || Gap(Cat.At,Plate)>=90);
        auto Holding=[](const Player& P) { return !P.Hurt && !P.Dodge && Gap(P.At,Plate)<90; };
        if (Ghost) Progress.Learned=true;
        bool Open=!Mobs[5].Life && !Mobs[6].Life;
        bool Held=Ghost || Heavy || (Open && (Holding(Jack) || (Pair && Holding(Cat))));
        Pressure=Held ? std::min(1.,Pressure+Dt/(Heavy ? .75 : 1.65)) : 0;
        if (Pressure>=1)
        {
            Progress.Stage=Drainage::Running;
            if (Ghost || Heavy) Progress.Badges|=1<<Gallery;
            Live=false;
            Rush=Idle;
            Last=Finish;
            Notice=4;
            for (auto& E:Mobs) E.Flash=E.Burst=0;
        }
    }
};
