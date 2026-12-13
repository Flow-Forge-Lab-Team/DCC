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
        bool Attack=false, Dodge=false, Use=false, Heal=false, Retry=false;
    };
    static constexpr double Depth=.766, Radius=135, Reach=170, Width=77, Splash=195;
    static constexpr Point Pumps[3]={{770,730},{1630,730},{1200,998}}, Chest={1200,390};
    static constexpr int MaxHealth=100, Waves=6;
    static constexpr double HurtDuration=1.1, HealDuration=.65;
    static constexpr double DodgeDelay=1.25, StrikeDelay=.52, LureDelay=9;

    enum Outcome { Playing, Won, Lost };
    enum Kind { Cindermaw, Bellcap };
    enum Phase { Hunt, Warn, Charge, Burst, Rest };
    struct Enemy
    {
        Kind Type=Cindermaw;
        Point Pos, Target;
        Phase Action=Hunt;
        int HP=0, MaxHP=0, Facing=0;
        double Timer=0, Flash=0, Distance=0;
        bool Distracted=false;
        double Windup() const { return Type==Cindermaw ? .92 : 1.26; }
    };
    struct Drop { Point Pos; bool Tonic=false, Active=false; };

    Outcome State=Playing;
    Point Jack{1200,690}, Cat{1090,715};
    int Wave=1, Scrap=0, Tonics=2, Health=MaxHealth, Run=0, Bonus=-1;
    int Facing=2, CatFacing=0;
    bool Moving=false, CatMoving=false, GotTonic=false;
    double Time=0, Distance=0, CatDistance=0, Aim=0;
    double Hurt=0, Healing=0, Strike=0, Dodge=0, Lure=0, Pickup=0;
    double DodgeWait=0, StrikeWait=0, LureWait=0;
    std::array<Enemy,6> Enemies{};
    std::array<Drop,30> Loot{};

    PumpRoom(int Attempt=0) : Run(Attempt) { Spawn(); }
    double StrikeCooldown() const { return Bonus==0 ? .39 : StrikeDelay; }
    double LureCooldown() const { return Bonus==2 ? 5 : LureDelay; }
    int Alive() const
    {
        return int(std::count_if(Enemies.begin(),Enemies.end(),[](const Enemy& E){return E.HP>0;}));
    }
    int Nearby() const
    {
        if (State!=Playing || Alive()) return -1;
        if (Wave==Waves) return Gap(Jack,Chest)<=155 ? 3 : -1;
        for (int J=0;J<3;++J) if (Gap(Jack,Pumps[J])<=265) return J;
        return -1;
    }
    static Point Delta(Point A,Point B) { return {B.X-A.X,(B.Y-A.Y)/Depth}; }
    static double Length(Point V) { return std::hypot(V.X,V.Y); }
    static double Gap(Point A,Point B) { return Length(Delta(A,B)); }
    static Point Unit(Point V)
    {
        double L=Length(V);
        return L>1.e-6 ? Point{V.X/L,V.Y/L} : Point{};
    }
    static Point Offset(Point P,Point V,double D) { return {P.X+V.X*D,P.Y+V.Y*Depth*D}; }
    static double Dot(Point A,Point B) { return A.X*B.X+A.Y*B.Y; }
    static constexpr double Clearance=Radius+37;

    // Test a straight ground segment against the pumps. The first obstructing
    // disc supplies a tangent for runners and a hard stop for charging maws.
    static double ClearRun(Point A,Point V,double D,Point* Block=nullptr)
    {
        for (Point P:Pumps)
        {
            Point To=Delta(A,P);
            double Along=Dot(V,To);
            if (Along<=0) continue;
            double Cut=Clearance*Clearance-Dot(To,To)+Along*Along;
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
        Point P, V=Unit(Delta(A,B));
        if (ClearRun(A,V,Gap(A,B),&P)>=Gap(A,B)-.01) return V;
        Point N=Unit(Delta(A,P));
        double S=std::min(1.,(Clearance+8)/Gap(A,P));
        double C=std::sqrt(1-S*S);
        if (N.X*V.Y<N.Y*V.X) S=-S;
        return {N.X*C-N.Y*S,N.X*S+N.Y*C};
    }
    void Advance(double Dt,Input I)
    {
        if (I.Retry) { *this=PumpRoom(Run+1); return; }
        // Small steps keep fast dashes and hits consistent on slower frames.
        while (Dt>1.e-8 && State==Playing)
        {
            double H=std::min(Dt,1./60);
            Dt-=H;
            Time+=H;
            for (double* T:{&Hurt,&Healing,&Pickup,&DodgeWait,&StrikeWait,&LureWait,&Lure})
                *T=std::max(0.,*T-H);
            for (auto& E:Enemies) E.Flash=std::max(0.,E.Flash-H);
            Player(H,I);
            I.Dodge=I.Heal=I.Use=false;
            if (State!=Playing) break;
            Companion(H);
            for (auto& E:Enemies)
                if (E.HP && State==Playing) Act(E,H);
        }
    }

private:
    Point Dash;
    int Drops=0;

    static int Face(Point V)
    {
        return (8+int(std::round(std::atan2(V.Y,V.X)*4/3.14159265)))%8;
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
            if (Gap(C,P)<Clearance) P=Offset(C,Unit(Delta(C,P)),Clearance);
        return Gap(Before,P);
    }
    void Spawn()
    {
        static constexpr Point Gates[]={{410,450},{1950,870},{440,1180},{1900,430},{960,1250},{1540,1250}};
        Enemies={};
        // The fifth wave flips the pack balance before the last full rush.
        int Count=Wave+(Wave<5);
        for (int J=0;J<Count;++J)
        {
            auto& E=Enemies[J];
            E.Type=(J+(Wave==5))%2 ? Bellcap : Cindermaw;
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
        if (Length(V)>1) V=Unit(V);
        if (I.Dodge && !DodgeWait)
        {
            double Angle=Facing*3.14159265/4;
            Dash=Length(V) ? Unit(V) : Point{std::cos(Angle),std::sin(Angle)};
            Facing=Face(Dash);
            Dodge=.26;
            DodgeWait=DodgeDelay;
            Strike=0;
        }
        if (Dodge)
        {
            Moving=false;
            Move(Jack,Dash,1060*std::min(H,Dodge));
            Dodge=std::max(0.,Dodge-H);
        }
        else
        {
            double Step=Move(Jack,V,H*(Strike ? 230 : 365));
            Moving=Step>.001;
            Distance+=Step;
            if (Moving && !Strike) Facing=Face(V);
            if (I.Attack && !StrikeWait)
            {
                double Best=Reach+35;
                Aim=Facing*3.14159265/4;
                for (const auto& E:Enemies)
                {
                    double D=Gap(Jack,E.Pos);
                    if (!E.HP || D>=Best) continue;
                    Best=D;
                    Point To=Delta(Jack,E.Pos);
                    Aim=std::atan2(To.Y,To.X);
                    Facing=Face(To);
                }
                Strike=.34;
                StrikeWait=StrikeCooldown();
            }
            if (Strike>.22 && Strike-H<=.22)
            {
                Point Forward{std::cos(Aim),std::sin(Aim)};
                for (auto& E:Enemies)
                {
                    if (!E.HP || Gap(Jack,E.Pos)>Reach) continue;
                    Point To=Delta(Jack,E.Pos);
                    if (Length(To)>36 && Dot(Forward,Unit(To))<.173648) continue;
                    E.Flash=.16;
                    if (!--E.HP)
                    {
                        E.Flash=.32;
                        Loot[Drops]={E.Pos,(Drops+1)%4==0,true};
                        ++Drops;
                    }
                }
            }
            Strike=std::max(0.,Strike-H);
        }
        for (auto& D:Loot)
        {
            if (!D.Active || Gap(Jack,D.Pos)>105) continue;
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
        double Angle=std::floor(Time/3.5)*1.8;
        Point Goal=Offset(Jack,{std::cos(Angle),std::sin(Angle)},135);
        double Best=750;
        Enemy* Prey=nullptr;
        for (auto& E:Enemies)
        {
            if (!Lure || !E.HP) E.Distracted=false;
            double D=Gap(Jack,E.Pos);
            if (E.HP && E.Action==Hunt && D<Best) { Prey=&E; Best=D; }
        }
        if (!LureWait && Prey)
        {
            Prey->Distracted=true;
            Lure=2.5;
            LureWait=LureCooldown();
        }
        if (!Alive())
        {
            if (Wave==Waves) Goal=Chest;
            for (const auto& D:Loot) if (D.Active) { Goal=D.Pos; break; }
        }
        for (auto& E:Enemies)
        {
            if (!E.Distracted) continue;
            Point V=Unit(Delta(Jack,E.Pos));
            Goal=Offset(Jack,{-V.Y,V.X},320);
        }
        Goal=Inside(Goal);
        for (Point P:Pumps)
            if (Gap(P,Goal)<Clearance+5) Goal=Offset(P,Unit(Delta(P,Jack)),Clearance+5);
        double D=Gap(Cat,Goal);
        CatMoving=D>(CatMoving ? 24 : 95);
        if (!CatMoving) return;
        Point V=Steer(Cat,Goal);
        CatFacing=Face(V);
        CatDistance+=Move(Cat,V,H*(Lure ? 550 : std::clamp(2*D,180.,470.)));
    }
    void HurtJack(int Amount)
    {
        if (Hurt || Dodge) return;
        Hurt=HurtDuration;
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
            double D=Gap(E.Pos,Goal);
            Point V=Unit(Delta(E.Pos,Goal));
            E.Facing=Face(V);
            bool Maw=E.Type==Cindermaw;
            if (!E.Timer && D<=(Maw ? 420 : 515) && (!Maw || ClearRun(E.Pos,V,D)>=D-.01))
            {
                E.Action=Warn;
                E.Timer=E.Windup();
                E.Target=Goal;
                if (Maw)
                {
                    Point End=Inside(Offset(Goal,V,95));
                    Point Dir=Unit(Delta(E.Pos,End));
                    E.Target=Offset(E.Pos,Dir,ClearRun(E.Pos,Dir,Gap(E.Pos,End)));
                }
                return;
            }
            Point Seek=Steer(E.Pos,Goal);
            if (D<90) Seek={};
            for (auto& Other:Enemies)
            {
                double Space=Gap(E.Pos,Other.Pos);
                if (!Other.HP || Space>=115 || &Other==&E) continue;
                Point Away=Unit(Delta(Other.Pos,E.Pos));
                Seek.X+=Away.X*(115-Space)/32;
                Seek.Y+=Away.Y*(115-Space)/32;
            }
            if (Length(Seek)>.1)
            {
                E.Facing=Face(Seek);
                E.Distance+=Move(E.Pos,Unit(Seek),H*(Maw ? 185 : 126));
            }
        }
        else if (E.Action==Warn && !E.Timer)
        {
            if (E.Type==Cindermaw) { E.Action=Charge; E.Timer=.40; }
            else
            {
                E.Action=Burst;
                E.Timer=.36;
                if (Gap(E.Target,Jack)<=Splash) HurtJack(17);
            }
        }
        else if (E.Action==Charge || E.Action==Burst)
        {
            if (E.Action==Charge)
            {
                Point V=Unit(Delta(E.Pos,E.Target));
                E.Distance+=Move(E.Pos,V,Gap(E.Pos,E.Target)*std::min(1.,H/Before));
                if (Gap(Jack,E.Pos)<=Width) HurtJack(14);
            }
            if (!E.Timer) { E.Action=Rest; E.Timer=E.Type==Cindermaw ? 1.45 : 1.95; }
        }
        else if (E.Action==Rest && !E.Timer) E.Action=Hunt;
    }
};
