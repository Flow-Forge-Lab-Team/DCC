#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// Positions live on the painted floor. Directions, speeds and radii are
// measured on the unprojected ground, including circular attack footprints.
struct PumpRoom
{
    struct Point { double X=0, Y=0; };
    struct Input
    {
        double X=0, Y=0;
        bool Attack=false, Dodge=false, Use=false, Heal=false, Retry=false, Power=false, Sprint=false;
    };
    static constexpr double Depth=.766, InvDepth=1.0/Depth, Radius=135, Reach=170, Width=77, Splash=195;
    static constexpr Point Pumps[3]={{770,730},{1630,730},{1200,998}}, Chest={1200,390};
    static constexpr int MaxHealth=100, Waves=6;
    static constexpr double HurtDuration=1.1, HealDuration=.65;
    static constexpr double DodgeDelay=1.25, StrikeDelay=.36, LureDelay=9;
    // Strike and dodge beats, in seconds remaining. The strike lands as it
    // crosses StrikeContact; the dodge protects for its whole duration.
    static constexpr double StrikeTime=.28, StrikeDraw=.25, StrikeContact=.18, StrikeFollow=.13, StrikeGather=.055;
    static constexpr double DodgeTime=.44, DodgeLand=.10;
    // Ground travel follows the 20 poses. Push off, roll, then plant the
    // feet for recovery. Integrate the difference to handle uneven frames.
    static double RollTravel(double Left)
    {
        // The rig plants on pose 16. Ease out into that pose rather than
        // sliding forward through the last three frames of recovery.
        double U=std::clamp(1-Left/DodgeTime,0.,.82);
        if (U<.15) return U*U/(.30*.675);
        if (U<.68) return (U-.075)/.675;
        return 1-(.82-U)*(.82-U)/(.28*.675);
    }
    static int RollFrame(double Left) { return std::clamp(int(20*(1-Left/DodgeTime)),0,19); }
    // Presentation only. Nothing in the rules reads these timers.
    static constexpr double RecoilTime=.24, ImpactTime=.2, EvadeTime=.45;

    enum Outcome { Playing, Won, Lost, Arrival };
    enum Kind { Cindermaw, Puffball };
    enum Phase { Hunt, Warn, Charge, Burst, Rest };
    enum Beat { Idle, Windup, Active, Recovery };
    struct Enemy
    {
        Kind Type=Cindermaw;
        Point Pos, Target;
        Phase Action=Hunt;
        int HP=0, MaxHP=0, Facing=0;
        double Timer=0, Flash=0, Distance=0;
        // Starts only when a strike removes health. Knock points away from Jack.
        double Recoil=0;
        Point Knock;
        bool Distracted=false;
        double Windup() const { return Type==Cindermaw ? .92 : 1.26; }
    };
    struct Drop { Point Pos; bool Tonic=false, Active=false; };
    // Visual only. In the later rooms the striking face on pose 32 is 97.4
    // forward and 2.1 to the side of the ground pivot, in both outfits.
    struct PowerStrike
    {
        Point Origin, Aim;
        double Since=0;
        bool Heavy=false, Landed=false;
        int Kind=3;
        double Out=97.4, Side=2.1, Floor=.588;
        static constexpr double Burn=7/6.;
        bool Burning(double Now) const { return Heavy && Now>=Since && Now<Since+Burn; }
        Point At(double Forward=0,double Across=0) const
        {
            Forward+=Out;
            Across+=Side;
            return {Origin.X+Aim.X*Forward+Aim.Y*Across,Origin.Y+(Aim.Y*Forward-Aim.X*Across)*Floor};
        }
    } Blow;

    Outcome State=Playing;
    Point Jack{1200,690}, Cat{1090,715};
    int Wave=1, Scrap=0, Tonics=2, Health=MaxHealth, Run=0, Bonus=-1;
    int Facing=2, CatFacing=0;
    Point Heading{0,1};
    bool Moving=false, CatMoving=false, GotTonic=false;
    double Time=0, Distance=0, CatDistance=0, Aim=0;
    double Hurt=0, Healing=0, Strike=0, Dodge=0, Lure=0, Pickup=0;
    double DodgeWait=0, StrikeWait=0, LureWait=0;
    bool Power=false, QueuedPower=false;
    // Combat feedback set by confirmed events: Impact when the last strike
    // removed health, Miss when it met nobody, Evade when a dodge turned
    // away a threat that would have hurt, Knock and Wound from the last hit.
    double Impact=0, Miss=0, Evade=0;
    Point Knock;
    int Wound=0;
    std::array<Enemy,6> Enemies{};
    std::array<Drop,30> Loot{};

    PumpRoom(int Attempt=0) : Run(Attempt) { Spawn(); }
    // The story stops after the first pair. Only the practice room rotates
    // formations, drops scrap and lets the player operate pumps or the chest.
    static PumpRoom FirstFloor()
    {
        PumpRoom Floor;
        Floor.Story=true;
        Floor.State=Arrival;
        return Floor;
    }
    bool IsStory() const { return Story; }
    double StrikeCooldown() const { return Bonus==0 ? .29 : StrikeDelay; }
    double LureCooldown() const { return Bonus==2 ? 5 : LureDelay; }
    Beat StrikeBeat() const
    {
        if (Dodge>0 || Strike<=0) return Idle;
        if (Strike>StrikeContact) return Windup;
        return Strike>StrikeFollow ? Active : Recovery;
    }
    Beat DodgeBeat() const
    {
        if (Dodge<=0) return Idle;
        return Dodge>DodgeLand ? Active : Recovery;
    }
    // Strike column in the fight sheet. Rolls use a separate atlas.
    int ActionFrame() const
    {
        if (Dodge>0) return -1;
        if (Strike<=0) return -1;
        if (Strike>StrikeDraw) return 8;
        if (Strike>StrikeContact+.04) return 9;
        if (Strike>StrikeContact) return Strike>StrikeContact+.02 ? 13 : 14;
        if (Strike>StrikeFollow) return 10;
        return Strike>.09 ? 11 : Strike>StrikeGather ? 15 : 12;
    }
    int Alive() const
    {
        int N = 0;
        for (int J = 0; J < ActiveCount; ++J) N += Enemies[J].HP > 0;
        return N;
    }
    int Nearby() const
    {
        if (Story || State!=Playing || Alive()) return -1;
        if (Wave==Waves) return GapSq(Jack,Chest)<=155.0*155.0 ? 3 : -1;
        for (int J=0;J<3;++J) if (GapSq(Jack,Pumps[J])<=265.0*265.0) return J;
        return -1;
    }
    static constexpr Point Delta(Point A,Point B) { return {B.X-A.X,(B.Y-A.Y)*InvDepth}; }
    static constexpr double LengthSq(Point V) { return V.X*V.X+V.Y*V.Y; }
    static double Length(Point V) { return std::sqrt(LengthSq(V)); }
    static constexpr double GapSq(Point A,Point B) { return LengthSq(Delta(A,B)); }
    static double Gap(Point A,Point B) { return std::sqrt(GapSq(A,B)); }
    static Point Unit(Point V)
    {
        double LSq=LengthSq(V);
        if (LSq<=1.e-12) return {};
        double Inv=1.0/std::sqrt(LSq);
        return {V.X*Inv,V.Y*Inv};
    }
    static constexpr Point Offset(Point P,Point V,double D) { return {P.X+V.X*D,P.Y+V.Y*Depth*D}; }
    static constexpr double Dot(Point A,Point B) { return A.X*B.X+A.Y*B.Y; }
    static constexpr double Clearance=Radius+37, ClearanceSq=Clearance*Clearance;

    // Test a straight ground segment against the pumps. The first obstructing
    // disc supplies a tangent for runners and a hard stop for charging maws.
    static double ClearRun(Point A,Point V,double D,Point* Block=nullptr)
    {
        for (Point P:Pumps)
        {
            Point To=Delta(A,P);
            double Along=Dot(V,To);
            if (Along<=0) continue;
            double Cut=ClearanceSq-Dot(To,To)+Along*Along;
            if (Cut<=0) continue;
            double Entry=std::max(0.,Along-std::sqrt(Cut));
            if (Entry>=D) continue;
            D=Entry;
            if (Block) *Block=P;
        }
        return D;
    }
    static Point Steer(Point A,Point B)
    {
        Point Diff=Delta(A,B);
        double DistSq=LengthSq(Diff);
        if (DistSq<=1.e-12) return {};
        double Dist=std::sqrt(DistSq);
        Point V{Diff.X/Dist,Diff.Y/Dist};
        Point P;
        if (ClearRun(A,V,Dist,&P)>=Dist-.01) return V;
        Point ToP=Delta(A,P);
        double GapP=std::sqrt(LengthSq(ToP));
        if (GapP<=1.e-6) return V;
        Point N{ToP.X/GapP,ToP.Y/GapP};
        double S=std::min(1.,(Clearance+8)/GapP);
        double C=std::sqrt(1-S*S);
        if (N.X*V.Y<N.Y*V.X) S=-S;
        return {N.X*C-N.Y*S,N.X*S+N.Y*C};
    }
    void Advance(double Dt,Input I)
    {
        if (I.Retry) { *this=Story ? FirstFloor() : PumpRoom(Run+1); return; }
        if (!(Dt > 0.0) || !std::isfinite(Dt)) return;
        if (State!=Playing) Blow.Since-=Dt;
        if (State==Arrival)
        {
            if (I.Use) State=Playing;
            return;
        }
        if (!std::isfinite(I.X)) I.X = 0.0;
        if (!std::isfinite(I.Y)) I.Y = 0.0;
        // Small steps keep fast dashes and hits consistent on slower frames.
        while (Dt>1.e-8 && State==Playing)
        {
            double H=std::min(Dt,1./60);
            Dt-=H;
            Time+=H;
            Hurt=std::max(0.,Hurt-H);
            Healing=std::max(0.,Healing-H);
            Pickup=std::max(0.,Pickup-H);
            DodgeWait=std::max(0.,DodgeWait-H);
            StrikeWait=std::max(0.,StrikeWait-H);
            LureWait=std::max(0.,LureWait-H);
            Lure=std::max(0.,Lure-H);
            Impact=std::max(0.,Impact-H);
            Miss=std::max(0.,Miss-H);
            Evade=std::max(0.,Evade-H);
            for (int J=0;J<ActiveCount;++J)
            {
                Enemies[J].Flash=std::max(0.,Enemies[J].Flash-H);
                Enemies[J].Recoil=std::max(0.,Enemies[J].Recoil-H);
            }
            DodgingInStep=false;
            Player(H,I);
            I.Dodge=I.Heal=I.Use=I.Power=false;
            if (State!=Playing) break;
            Companion(H);
            for (int J=0;J<ActiveCount;++J)
                if (Enemies[J].HP && State==Playing) Act(Enemies[J],H);
        }
    }

private:
    bool Story=false;
    Point Dash;
    int Drops=0;
    int ActiveCount=0;
    bool DodgingInStep=false;
    double CatOrbitX=1.0, CatOrbitY=0.0;
    int CatOrbitSlot=0;

    static constexpr int Face(Point V)
    {
        const double AX = V.X < 0 ? -V.X : V.X;
        const double AY = V.Y < 0 ? -V.Y : V.Y;
        if (!(AX > 0.0 || AY > 0.0)) return 0;
        if (AY < AX * 0.41421356237309505) return V.X >= 0.0 ? 0 : 4;
        if (AY > AX * 2.41421356237309505) return V.Y >= 0.0 ? 2 : 6;
        if (V.X >= 0.0) return V.Y >= 0.0 ? 1 : 7;
        return V.Y >= 0.0 ? 3 : 5;
    }
    static Point Inside(Point P)
    {
        return {std::clamp(P.X,270.,2130.),std::clamp(P.Y,320.,1290.)};
    }
    static double Move(Point& P,Point V,double D)
    {
        Point Before=P;
        P=Inside(Offset(P,V,D));
        for (Point C:Pumps)
            if (GapSq(C,P)<ClearanceSq) P=Offset(C,Unit(Delta(C,P)),Clearance);
        return Gap(Before,P);
    }
    void Spawn()
    {
        static constexpr Point Gates[]={{410,450},{1950,870},{440,1180},{1900,430},{960,1250},{1540,1250}};
        Enemies={};
        // The fifth wave flips the pack balance before the last full rush.
        ActiveCount=Wave+(Wave<5);
        for (int J=0;J<ActiveCount;++J)
        {
            auto& E=Enemies[J];
            E.Type=(J+(Wave==5))%2 ? Puffball : Cindermaw;
            E.Pos=Gates[(J+Run+Wave-1)%6];
            E.HP=E.MaxHP=(E.Type==Cindermaw ? 6 : 5)+Wave;
            E.Facing=Face(Delta(E.Pos,Jack));
            E.Timer=.35+J*.18;
        }
        LureWait=1.7;
        Lure=0;
    }
    void Player(double H,Input I)
    {
        if (I.Use)
        {
            int Pick=Nearby();
            if (Pick==3) { Scrap+=10; State=Won; return; }
            if (Pick>=0)
            {
                Bonus=Pick;
                if (Bonus==1) ++Tonics;
                ++Wave;
                Spawn();
            }
        }
        if (I.Heal && Tonics && Health<MaxHealth && !Healing)
        {
            Health=std::min(MaxHealth,Health+45);
            --Tonics;
            Healing=HealDuration;
        }
        Point V{I.X,I.Y};
        const double VSq=LengthSq(V);
        if (VSq>1.0) { const double Inv=1.0/std::sqrt(VSq); V={V.X*Inv,V.Y*Inv}; }
        if (I.Power && !Dodge) QueuedPower=true;
        if (I.Dodge && !DodgeWait)
        {
            if (VSq>1.e-12) Heading=Unit(V);
            Dash=Heading;
            Facing=Face(Dash);
            Dodge=DodgeTime;
            DodgeWait=DodgeDelay;
            Strike=0;
            Power=QueuedPower=false;
        }
        if (Dodge>0.0)
        {
            DodgingInStep=true;
            Moving=false;
            Move(Jack,Dash,276*(RollTravel(Dodge-H)-RollTravel(Dodge)));
            Dodge=std::max(0.,Dodge-H);
        }
        else
        {
            double Step=VSq>0.0 ? Move(Jack,V,H*(Strike ? 230 : I.Sprint ? 625 : 420)) : 0.0;
            Moving=Step>.001;
            Distance+=Step;
            if (Moving && !Strike) { Heading=Unit(V); Facing=Face(V); }
            if ((QueuedPower || I.Attack) && !StrikeWait)
            {
                Power=QueuedPower;
                QueuedPower=false;
                double BestSq=(Reach+35)*(Reach+35);
                Aim=std::atan2(Heading.Y,Heading.X);
                for (int J=0;J<ActiveCount;++J)
                {
                    const auto& E=Enemies[J];
                    if (!E.HP) continue;
                    double DSq=GapSq(Jack,E.Pos);
                    if (DSq>=BestSq) continue;
                    BestSq=DSq;
                    Point To=Delta(Jack,E.Pos);
                    Aim=std::atan2(To.Y,To.X);
                    if (DSq>1.e-12) Heading=Unit(To);
                    Facing=Face(To);
                }
                Strike=StrikeTime;
                StrikeWait=StrikeCooldown()*(Power ? 2 : 1);
            }
            // Slow the wind-up of the deliberate strike. Keep the same
            // animation clock for the hit test, contact pose and recoil.
            double StepTime=H;
            if (Power && Strike>StrikeContact)
                StepTime-=1.5*std::min(Strike-StrikeContact,H/2.5);
            if (Strike>StrikeContact && Strike-StepTime<=StrikeContact)
            {
                Point Forward{std::cos(Aim),std::sin(Aim)};
                bool Landed=false;
                constexpr double ReachSq=Reach*Reach;
                double Near=ReachSq;
                Point Contact=Jack;
                for (int J=0;J<ActiveCount;++J)
                {
                    auto& E=Enemies[J];
                    if (!E.HP) continue;
                    Point To=Delta(Jack,E.Pos);
                    double TSq=LengthSq(To);
                    if (TSq>ReachSq) continue;
                    if (TSq>36.0*36.0 && Dot(Forward,To)<.173648*std::sqrt(TSq)) continue;
                    E.Flash=.16;
                    const Point Away=Unit(To);
                    E.Knock=LengthSq(Away)>0 ? Away : Forward;
                    E.Recoil=RecoilTime;
                    if (TSq<=Near) { Near=TSq; Contact=E.Pos; }
                    Landed=true;
                    E.HP=std::max(0,E.HP-(Power ? 2 : 1));
                    if (!E.HP)
                    {
                        E.Flash=.32;
                        if (Story) continue;
                        Loot[Drops]={E.Pos,(Drops+1)%4==0,true};
                        ++Drops;
                    }
                }
                Impact=Landed ? ImpactTime : 0;
                Miss=Landed ? 0 : ImpactTime;
                if (Power) Blow={Contact,Forward,Time,true,Landed,1,Landed ? 0. : 72.,0,Depth};
                if (Story && Landed && !Alive()) State=Won;
            }
            Strike=std::max(0.,Strike-StepTime);
        }
        constexpr double PickSq=105.0*105.0;
        for (int J=0;J<Drops;++J)
        {
            auto& D=Loot[J];
            if (!D.Active || GapSq(Jack,D.Pos)>PickSq) continue;
            D.Active=false;
            ++Scrap;
            if (D.Tonic) ++Tonics;
            GotTonic=D.Tonic;
            Pickup=1.5;
        }
    }
    void Companion(double H)
    {
        // Pick a hunter near Jack, draw it sideways, then return. With the
        // floor quiet she inspects unclaimed loot and eventually the chest.
        int Slot = int(std::floor(Time * (1.0 / 3.5)));
        if (Slot != CatOrbitSlot)
        {
            CatOrbitSlot = Slot;
            double Angle = Slot * 1.8;
            CatOrbitX = std::cos(Angle);
            CatOrbitY = std::sin(Angle);
        }
        Point Goal = Offset(Jack, {CatOrbitX, CatOrbitY}, 135);
        double BestSq=750.0*750.0;
        Enemy* Prey=nullptr;
        bool AnyAlive=false;
        Enemy* DistractedEnemy=nullptr;
        for (int J=0;J<ActiveCount;++J)
        {
            auto& E=Enemies[J];
            if (!Lure || !E.HP) E.Distracted=false;
            if (!E.HP) continue;
            AnyAlive=true;
            if (E.Distracted) DistractedEnemy=&E;
            if (E.Action==Hunt)
            {
                double DSq=GapSq(Jack,E.Pos);
                if (DSq<BestSq) { Prey=&E; BestSq=DSq; }
            }
        }
        if (!LureWait && Prey)
        {
            Prey->Distracted=true;
            DistractedEnemy=Prey;
            Lure=2.5;
            LureWait=LureCooldown();
        }
        if (!AnyAlive)
        {
            if (Wave==Waves) Goal=Chest;
            for (int J=0;J<Drops;++J) if (Loot[J].Active) { Goal=Loot[J].Pos; break; }
        }
        if (DistractedEnemy)
        {
            Point V=Unit(Delta(Jack,DistractedEnemy->Pos));
            Goal=Offset(Jack,{-V.Y,V.X},320);
        }
        Goal=Inside(Goal);
        constexpr double CatClearSq=(Clearance+5)*(Clearance+5);
        for (Point P:Pumps)
            if (GapSq(P,Goal)<CatClearSq) Goal=Offset(P,Unit(Delta(P,Jack)),Clearance+5);
        double DSq=GapSq(Cat,Goal);
        double Thresh=CatMoving ? 24.0 : 95.0;
        CatMoving=DSq>Thresh*Thresh;
        if (!CatMoving) return;
        double D=std::sqrt(DSq);
        Point V=Steer(Cat,Goal);
        CatFacing=Face(V);
        CatDistance+=Move(Cat,V,H*(Lure ? 550 : std::clamp(2*D,180.,470.)));
    }
    void HurtJack(int Amount,Point From)
    {
        if (Hurt) return;
        if (Dodge || DodgingInStep) { Evade=EvadeTime; return; }
        Hurt=HurtDuration;
        const Point Away=Unit(Delta(From,Jack));
        Knock=LengthSq(Away)>0 ? Away : Point{0,1};
        Wound=std::min(Health,Amount);
        Health=std::max(0,Health-Amount);
        if (!Health) State=Lost;
    }
    void Act(Enemy& E,double H)
    {
        double Before=E.Timer;
        E.Timer=std::max(0.,Before-H);
        if (E.Action==Hunt)
        {
            Point Goal=E.Distracted ? Cat : Jack;
            Point Diff=Delta(E.Pos,Goal);
            double DSq=LengthSq(Diff);
            double D=std::sqrt(DSq);
            Point V=D>1.e-6 ? Point{Diff.X/D,Diff.Y/D} : Point{};
            E.Facing=Face(V);
            bool Maw=E.Type==Cindermaw;
            double Range=Maw ? 420.0 : 515.0;
            if (!E.Timer && D<=Range && (!Maw || (D>1.e-3 && ClearRun(E.Pos,V,D)>=D-.01)))
            {
                Point Target=Goal;
                if (Maw)
                {
                    Point End=Inside(Offset(Goal,V,95));
                    Point Dir=Unit(Delta(E.Pos,End));
                    double RunDist=ClearRun(E.Pos,Dir,Gap(E.Pos,End));
                    if (RunDist<=1.0) goto chase;
                    Target=Offset(E.Pos,Dir,RunDist);
                }
                E.Action=Warn;
                E.Timer=E.Windup();
                E.Target=Target;
                return;
            }
        chase:
            Point Seek=D>=90.0 ? Steer(E.Pos,Goal) : Point{};
            constexpr double SepSq=115.0*115.0;
            for (int J=0;J<ActiveCount;++J)
            {
                auto& Other=Enemies[J];
                if (!Other.HP || &Other==&E) continue;
                Point AwayDiff=Delta(Other.Pos,E.Pos);
                double SpaceSq=LengthSq(AwayDiff);
                if (SpaceSq>=SepSq || SpaceSq<=1.e-12) continue;
                double Space=std::sqrt(SpaceSq);
                double Scale=(115.0-Space)/(32.0*Space);
                Seek.X+=AwayDiff.X*Scale;
                Seek.Y+=AwayDiff.Y*Scale;
            }
            double SeekSq=LengthSq(Seek);
            if (SeekSq>.01)
            {
                E.Facing=Face(Seek);
                double Inv=1.0/std::sqrt(SeekSq);
                E.Distance+=Move(E.Pos,{Seek.X*Inv,Seek.Y*Inv},H*(Maw ? 185 : 126));
            }
        }
        else if (E.Action==Warn && !E.Timer)
        {
            if (E.Type==Cindermaw) { E.Action=Charge; E.Timer=.40; }
            else
            {
                E.Action=Burst;
                E.Timer=.36;
                if (GapSq(E.Target,Jack)<=Splash*Splash) HurtJack(17,E.Target);
            }
        }
        else if (E.Action==Charge || E.Action==Burst)
        {
            if (E.Action==Charge)
            {
                Point Diff=Delta(E.Pos,E.Target);
                double DistSq=LengthSq(Diff);
                if (DistSq>1.e-12)
                {
                    double Dist=std::sqrt(DistSq);
                    Point V{Diff.X/Dist,Diff.Y/Dist};
                    E.Distance+=Move(E.Pos,V,Dist*std::min(1.,H/Before));
                }
                if (GapSq(Jack,E.Pos)<=Width*Width) HurtJack(14,E.Pos);
            }
            if (!E.Timer) { E.Action=Rest; E.Timer=E.Type==Cindermaw ? 1.45 : 1.95; }
        }
        else if (E.Action==Rest && !E.Timer) E.Action=Hunt;
    }
};
