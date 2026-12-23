#pragma once
#include "PumpRoom.h"

// The camera looks down at 36 degrees. Store feet on the painting, measure
// travel and attack circles on the ground. The drill never owns a save slot.
struct Spillway
{
    using Point=PumpRoom::Point;
    struct Input { Point Stick{}; bool Attack=false, Dodge=false, Power=false, Sprint=false; };
    enum class Gait { Walk, Jog, Sprint };
    struct Player
    {
        Point At, Look;
        double Distance=0, Strike=0, Dodge=0, Rest=0, Hurt=0, Buffer=0;
        int Streak=0;
        double Grace=0;
        bool Running=false, Power=false, QueuedPower=false;
        Point RollAim{}, RollFrom{};
        bool RollQueued=false;
        Gait Pace=Gait::Walk;
        double Stride=0;
    };
    static constexpr int PracticeLife=6;
    struct Mob
    {
        Point At;
        double Pulse, Flash=0, Burst=0;
        int Last=-1, Life=PracticeLife;
        Point Heading{};
        double Fading=0, Respawn=0;
        int MaxLife=Life;
        Point HitAt{};
        double Recoil=0;
        Point Landing{};
        void Interrupt(double Delay)
        {
            Pulse=std::max(Pulse,Delay);
            Landing={};
        }
        Point DrawAt() const
        {
            double U=Recoil/.105;
            return {At.X+(HitAt.X-At.X)*U*U,At.Y+(HitAt.Y-At.Y)*U*U};
        }
    };
    struct Take { double Contact, End, Reach, Cone, Stun; };
    // Atlas order is sword, mace, greatsword, warhammer, Duchess.
    static constexpr Take Takes[]={{.115,.30,139,.39,1.5},{.13,.34,127,.64,2.6},
        {.155,.395,177,.04,1.9},{.18,.44,158,-.18,3.3},{.19,.53,98,.28,2}};
    static Take Swing(int Kind,bool Power)
    {
        auto T=Takes[Kind];
        if (!Power || Kind==4) return T;
        return {T.Contact+.18,T.End+.26,T.Reach+14,T.Cone-.1,T.Stun+.65};
    }
    static constexpr double WalkSpeed=272.;
    static constexpr double Depth=.588, DodgeTime=.38, Warning=1, ChargeTime=.4, LaneRadius=48, Knockout=1.05;
    static constexpr Point Post{695,444};
    Player Jack{{578,444},{1,0}}, Cat{{955,374},{-1,0}};
    Mob Mobs[10]={{Post,2.1},{{811,371},3.4},{{461,407},4.7},{{1110,595},5.4},
                 {{801,650},6.5},{{1067,333},2.8},{{712,557},2.26},
                 {{},0,0,0,-1,0},{{},0,0,0,-1,0},{{},0,0,0,-1,0}};
    bool StoryRoom=false, Live=true;
    Point Origin=Post, EchoAt{};
    double Decoy=0;
    static bool Cap(int I) { return I==5 || I==6; }
    enum Chamber { Intake, Nursery, Scales, Confluence, Gallery } Zone=Gallery;
    int Damage=0, Knockouts=0;
    enum Pack { Mixed, Brutes, Runners } Hunters=Mixed;
    int Baited=0, Scattered=0;
    static constexpr double SporeTime=.65, Pounce=.24;
    double Spores=0;
    enum Phase { Idle, Aiming, Charging, Down, Returning, OnSeal };
    Phase Rush=Idle;
    Point Lane, End, Impact;
    int Gear=0, Pending=0, Links=0, Tricks=0;
    int Unlocked=4, Socket=-1;
    bool PursuingOrder=false, Hearing=false;
    Point Order{};
    bool Infused() const { return Socket==Gear; }
    double Time=0, Together=0, Elapsed=0;
    bool Hidden=false, Contact=false, Connected=false, Landed=false;
    enum class PawSound { Tap, Swipe, Accent, Silent };
    PawSound Paw=PawSound::Silent;
    double Counter=0, CounterHit=0;
    static constexpr double CounterWindow=1.8, Timely=.28;
    static constexpr int StrideFrames=20, TravelPoses=6+3*StrideFrames;
    static constexpr int Poses=48*TravelPoses+24*44;

    static int Bearing(Point V,int Views=24)
    {
        return (int(std::round(.5*Views*std::atan2(V.X,V.Y)/3.141592653589793))+Views)%Views;
    }
    static constexpr int HeavyPoses=24*24;
    int HeavyPose() const
    {
        if (Gear<0 || Gear>3 || !Jack.Power || !Jack.Strike || Jack.Dodge) return -1;
        const auto T=Swing(Gear,true);
        // Keep the faster downswing in the artwork. Pose 12 lands exactly on the damage tick.
        const bool Rising=Jack.Strike<T.Contact;
        const double Beat=Rising ? Jack.Strike/T.Contact : (Jack.Strike-T.Contact)/(T.End-T.Contact);
        return Bearing(Jack.Look)*24+(Rising ? 0 : 12)+std::min(11,int(Beat*12));
    }
    static int JackIdle(Point V) { return Bearing(V,48)*TravelPoses; }
    static int JackPose(const Player& P,int Frame)
    {
        // The last 24 views hold just the strike and roll (frames 20–63).
        if (Frame>=20) return 48*TravelPoses+44*Bearing(P.Look)+Frame-20;
        if (P.Running)
            Frame=6+int(P.Pace)*StrideFrames+int(P.Stride*StrideFrames+.5)%StrideFrames;
        return JackIdle(P.Look)+Frame;
    }
    static Point To(Point A,Point B) { return {B.X-A.X,(B.Y-A.Y)/Depth}; }
    static double Gap(Point A,Point B) { return PumpRoom::Length(To(A,B)); }
    double Radius(int I) const { return Cap(I) ? 169 : Hunters==Brutes ? 156 : Hunters==Runners ? 93 : 132; }
    double Tell(int I) const { return Cap(I) ? Warning : Hunters==Brutes ? 1.32 : Hunters==Runners ? .76 : Warning; }
    int HunterMask(bool InRange) const
    {
        int Mask=0;
        for (int I=1; I<10; ++I)
            if (!Cap(I) && Mobs[I].Life && (!InRange || Gap(Mobs[I].At,Mobs[5].At)<=Radius(5))) Mask|=1<<I;
        return Mask;
    }
    // Remember the lure only for this windup. A human can roll clear,
    // but the same living hunter still has to be there on release.
    void TrackLure(bool Coop)
    {
        const auto& Fungus=Mobs[5];
        if (!Fungus.Life || Fungus.Pulse>Warning) { Baited=0; return; }
        bool Inside=Gap(Jack.At,Fungus.At)<=Radius(5) || (Coop && Gap(Cat.At,Fungus.At)<=Radius(5));
        int InsideNow=HunterMask(true);
        Baited=Inside ? InsideNow : Baited&InsideNow;
    }
    static Point Walk(Point P,Point V,double D)
    {
        auto Start=P;
        auto Step=[&](double Distance) {
            double X=std::clamp(Start.X+V.X*Distance,328.,1156.);
            return Point{X,std::clamp(Start.Y+V.Y*Distance*Depth,std::clamp(338-.26*(X-780),280.,389.),
                       std::min(716.,286+.40*X+.61*std::max(0.,X-516)))};
        };
        P=Step(D);
        // Follow the bends in the railing without gaining speed on slopes.
        if (Gap(Start,P)>D+.0001)
        {
            double Lo=0,Hi=D;
            for (int I=0; I<10; ++I)
            {
                double Mid=(Lo+Hi)/2;
                if (Gap(Start,Step(Mid))>D) Hi=Mid; else Lo=Mid;
            }
            P=Step(Lo);
        }
        // Slide around the angled stone divider.
        Point A{882,564}, Axis=To(A,{1027,498});
        double U=std::clamp(PumpRoom::Dot(To(A,P),Axis)/PumpRoom::LengthSq(Axis),0.,1.);
        Point Near{A.X+U*Axis.X,A.Y+U*Axis.Y*Depth};
        double Push=55-Gap(Near,P);
        if (Push>0)
        {
            auto N=PumpRoom::Unit(To(Near,P));
            P.X+=Push*N.X;
            P.Y+=Push*N.Y*Depth;
        }
        return P;
    }
    static Point Along(Point A,Point V,double D) { return {A.X+V.X*D,A.Y+V.Y*D*Depth}; }
    // Visual only. The striking face on pose 32 is 97.4 forward and
    // 2.1 to the side of the ground pivot, in both outfits.
    struct PowerStrike
    {
        Point Origin, Aim;
        double Since=0;
        bool Heavy=false, Landed=false;
        int Kind=3;
        static constexpr double Burn=7/6.;
        bool Burning(double Now) const { return Heavy && Now>=Since && Now<Since+Burn; }
        Point At(double Forward=0,double Across=0) const
        {
            auto P=Along(Origin,Aim,97.4+Forward);
            return Along(P,{Aim.Y,-Aim.X},2.1+Across);
        }
    } Blow, LastBlow;
    // Screen-space overlap is measured in the painting, without undoing
    // the camera tilt as we do for reach. Discard this layout every frame.
    struct Sightlines
    {
        const Spillway& Room;
        bool JackCrowded=false, CatCrowded=false;
        double ShowJack=0, ShowCat=0;
        Point Seals[2]{}, Bars[10]{};
        int Count=0;

        static double Coverage(Point Back,Point Front,double Width,double Height)
        {
            if (Front.Y<Back.Y) return 0;
            double Edge=std::min(Width-std::abs(Front.X-Back.X),Height-(Front.Y-Back.Y));
            return std::clamp(Edge/18,0.,1.);
        }
        explicit Sightlines(const Spillway& G) : Room(G)
        {
            if (!G.Live) return;
            // Use the rim light's range even with the HUD hidden. In a
            // clear lane the players keep their ordinary depth order.
            for (auto& E:G.Mobs)
                if (E.Life)
                {
                    if (Gap(G.Jack.At,E.At)<116) JackCrowded=true;
                    if (Gap(G.Cat.At,E.At)<116) CatCrowded=true;
                    if (JackCrowded && CatCrowded) break;
                }
            if (JackCrowded || CatCrowded)
                ShowCat=.76*Coverage(G.Cat.At,G.Jack.At,62,132);
        }
        double Enemy(Point Feet,double Scale,double Lift)
        {
            auto Amount=[&](Point P) { return Coverage(P,Feet,31+44*Scale,10+65*Scale+Lift); };
            double J=Amount(Room.Jack.At), C=Amount(Room.Cat.At);
            ShowJack=std::max(ShowJack,J);
            ShowCat=std::max(ShowCat,C);
            return std::max(J,C);
        }
        double MarkerY(bool Feline) const
        {
            auto& P=Feline ? Room.Cat : Room.Jack;
            double Y=P.At.Y-(Feline ? 66 : 139)-(P.Dodge ? 13 : 0);
            if (!Feline && !Room.Hearing && (JackCrowded || CatCrowded) && std::abs(P.At.X-Room.Cat.At.X)<25)
            {
                double Other=MarkerY(true);
                if (std::abs(Other-Y)<26) Y=Other-26;
            }
            return Room.StoryRoom ? std::max(Y,28.) : Y;
        }
        double ClearY(double X,double Y) const
        {
            // Clearing one marker can move the bar across the other one.
            // Each collision moves it strictly up.
            double Last;
            do
            {
                Last=Y;
                for (bool Feline:{false,true})
                {
                    auto Feet=(Feline ? Room.Cat : Room.Jack).At;
                    if (std::abs(X-Feet.X)<66 && Y<Feet.Y+10)
                        Y=std::min(Y,MarkerY(Feline)-24);
                }
                for (auto P:Seals)
                    if (P.X && std::abs(X-P.X)<54 && Y<P.Y+17)
                        Y=std::min(Y,P.Y-24);
                for (int I=0;I<Count;++I)
                    if (std::abs(X-Bars[I].X)<68 && std::abs(Y-Bars[I].Y)<14)
                        Y=std::min(Y,Bars[I].Y-14);
            } while (Y<Last);
            return Y;
        }
        Point Bar(double X,double Y)
        {
            Point Best{X,ClearY(X,Y)};
            // Prefer the center. Try either shoulder before stacking a
            // bar more than a whole creature above its owner.
            for (double Shift:{33.,66.})
            {
                if (Y-Best.Y<=Shift) break;
                for (double Side:{X-Shift,X+Shift})
                {
                    double Height=ClearY(Side,Y);
                    if (Height-Shift>Best.Y-std::abs(X-Best.X)) Best={Side,Height};
                }
            }
            Bars[Count++]=Best;
            return Best;
        }
    };
    // The only connection between floor and catwalk is the stone stair.
    static bool Deck(Point P)
    {
        auto [X,Y]=P;
        // The far end narrows under the arch. Keep feet inside the visible
        // railing with enough headroom for Jack and his player marker.
        if (X>=1000 && X<=1525 && Y>=157 && std::abs(Y-(.195*X-61))<=33) return true;
        if (Y>=216 && Y<=451 && std::abs(X-(1565-.48*Y))<=43) return true;
        double Back=std::max(287+.244*std::abs(X-841),
            X<510 ? 497.+(510-X)*.39 : X<608 ? 467. : X<706 ? 397. : 0.);
        return X>=268 && X<=1448 && Y>=Back && Y<=std::min({750.,546+.36*X,1470-.685*X});
    }
    // Raised mushroom beds and the mouths of two sluices split the flanks.
    Point Island(int Side) const
    {
        return Zone==Nursery ? Point{836.+Side*440,505} : Point{836.+Side*322,656};
    }
    double IslandRadius() const { return Zone==Nursery ? 83 : Zone==Confluence ? 105 : 0; }
    // Follow the nearer tangent around a raised bed or sluice.
    Point AroundIsland(Point From,Point Target) const
    {
        auto V=To(From,Target);
        auto Dir=PumpRoom::Unit(V);
        for (int Side:{-1,1})
        {
            auto C=To(From,Island(Side));
            double D=PumpRoom::Length(C), R=IslandRadius()+2;
            double Ahead=PumpRoom::Dot(C,Dir);
            if (Ahead<=0 || Ahead>=PumpRoom::Length(V) || D*D-Ahead*Ahead>=R*R) continue;
            auto N=PumpRoom::Unit(C);
            Point T{-N.Y,N.X};
            double Across=std::min(1.,R/D);
            double In=D<R ? -.12 : std::sqrt(1-Across*Across);
            if (PumpRoom::Dot(T,V)<0) Across=-Across;
            return PumpRoom::Unit({In*N.X+Across*T.X,In*N.Y+Across*T.Y});
        }
        return Dir;
    }
    bool Floor(Point P) const
    {
        if (Zone==Gallery) return Deck(P);
        if (IslandRadius())
            for (int D:{-1,1}) if (Gap(P,Island(D))<IslandRadius()) return false;
        double Side=std::abs(P.X-836);
        return Side<=565 && P.Y>=std::max(304.,191+.39*Side) && P.Y<=std::min(778.,976-.53*Side);
    }
    Point Travel(Point P,Point V,double D) const
    {
        if (!StoryRoom) return Walk(P,V,D);
        // Small axis steps allow sliding along the rails without tunnelling on a dodge.
        for (;D>0;D-=3)
        {
            Point Next=Along(P,V,std::min(D,3.));
            if (Floor({Next.X,P.Y})) P.X=Next.X;
            if (Floor({P.X,Next.Y})) P.Y=Next.Y;
        }
        return P;
    }
    bool DrawnByCat(bool Coop) const
    {
        return Coop && Gap(Origin,Cat.At)<Gap(Origin,Jack.At);
    }
    static constexpr double SealRadius=76;
    bool ReachesSeal(Point SealAt,Point Until) const
    {
        double D=std::clamp(PumpRoom::Dot(To(Origin,SealAt),Lane),0.,Gap(Origin,Until));
        return Gap(Along(Origin,Lane,D),SealAt)<SealRadius;
    }
    Point ChargeTarget(bool Coop) const
    {
        if (Decoy>0 && Gap(Origin,EchoAt)<360) return EchoAt;
        return DrawnByCat(Coop) ? Cat.At : Jack.At;
    }
    void Aim(bool Coop)
    {
        auto Goal=ChargeTarget(Coop);
        Lane=Gap(Origin,Goal)<.01 ? Point{0,1} : PumpRoom::Unit(To(Origin,Goal));
        // The preview and charge share a straight path. Stop at the first
        // obstruction instead of sliding along the railing like a player.
        End=Origin;
        double Limit=std::min(360.,Gap(Origin,Goal)+95);
        for (double D=4; D<=Limit; D+=4)
        {
            auto Next=Along(Origin,Lane,D);
            if (Gap(Next,Travel(Origin,Lane,D))>.01) break;
            End=Next;
        }
        Rush=Aiming;
    }
    void Pursue(double Dt)
    {
        for (int I=1; I<10; ++I)
        {
            auto& E=Mobs[I];
            if (!E.Landing.X) E.Heading={};
            if (!E.Life || Cap(I) || E.Pulse<=Tell(I)) continue;
            const auto& Mark=(I==2 || I==4 || I==8) ? Cat : Jack;
            if ((Hunters==Brutes && std::min(Gap(E.At,Jack.At),Gap(E.At,Cat.At))>Radius(I)-10) ||
                (Hunters==Runners && Gap(E.At,Mark.At)>225))
                E.Pulse=std::max(E.Pulse,Tell(I)+Dt+.001);
            if (E.Flash || E.Burst) continue;
            // Pursuers draw the pair forward. The second rank cuts across
            // their path, then commits to a fixed, interruptible windup.
            bool Bait=Decoy && Gap(E.At,EchoAt)<360;
            Point Goal=Bait ? EchoAt : Mark.At;
            if (!Bait && (I==3 || I==4 || I==9) && Gap(E.At,Goal)>153)
            {
                Goal=Along(Goal,Mark.Look,64);
                Goal=Along(Goal,{-Mark.Look.Y,Mark.Look.X},I==4 ? -105 : 105);
            }
            Point V=Zone==Nursery ? AroundIsland(E.At,Goal) : PumpRoom::Unit(To(E.At,Goal));
            if (Gap(E.At,Goal)<=(Hunters==Runners ? 136 : 84)) V={};
            for (const auto& Other:Mobs)
            {
                if (!Other.Life || &Other==&E) continue;
                double D=Gap(E.At,Other.At);
                if (D>=110) continue;
                auto Repel=PumpRoom::Unit(To(Other.At,E.At));
                V.X+=Repel.X*(110-D)/48;
                V.Y+=Repel.Y*(110-D)/48;
            }
            if (PumpRoom::Length(V)<.16) continue;
            auto Dir=PumpRoom::Unit(V);
            double Speed=Hunters==Brutes ? 134 : Hunters==Runners ? 217 : I>=7 ? 184 : 156;
            Point Next=Travel(E.At,Dir,Dt*Speed);
            if (Gap(E.At,Next)>.01) E.Heading=Dir;
            E.At=Next;
        }
    }
    void Hurt(Player& P,bool Coop)
    {
        if (StoryRoom && (P.Grace || P.Hurt)) return;
        if (StoryRoom && (&P==&Jack || Coop))
        {
            ++Damage;
            P.Grace=1.25;
        }
        P.Hurt=.43;
        P.Streak=0;
    }
    void MoveMaw(double Dt,bool Coop,Point SealAt)
    {
        auto& M=Mobs[0];
        if (!M.Life) return;
        M.Pulse-=Dt;
        if (Rush==Idle && M.Pulse<=Warning) Aim(Coop);
        if (Rush==Aiming && M.Pulse<=0)
        {
            Rush=Charging;
            Dt=-M.Pulse;
            M.Pulse+=4.8;
            Elapsed=0;
        }
        if (Rush==Charging)
        {
            Elapsed+=Dt;
            M.At=Along(Origin,Lane,Gap(Origin,End)*std::min(1.,Elapsed/ChargeTime));
            for (auto* P : {&Jack,&Cat})
                if (!P->Dodge && !P->Hurt && Gap(P->At,M.At)<=LaneRadius) Hurt(*P,Coop);
            // Check the swept segment before turning around. Even the last
            // fraction of the charge can catch the lip of the seal.
            if (Zone==Scales && ReachesSeal(SealAt,M.At))
            {
                // Pin the impact to the entry rim, even on a long frame.
                double D=PumpRoom::Dot(To(Origin,SealAt),Lane);
                double Side=Gap(Along(Origin,Lane,D),SealAt);
                M.At=Along(Origin,Lane,D-std::sqrt(std::max(0.,SealRadius*SealRadius-Side*Side)));
                Rush=OnSeal;
            }
            else if (Elapsed>=ChargeTime) Rush=Returning;
        }
        else if (Rush==Down)
        {
            Elapsed+=Dt;
            double Ease=std::max(0.,1-Elapsed/.18);
            if (!StoryRoom) M.At=Along(Impact,Lane,-std::min(66.,Gap(Origin,Impact))*(1-Ease*Ease));
            if (Elapsed>=Knockout) Rush=Returning;
        }
        else if (Rush==Returning)
        {
            double Back=Dt*275;
            if (Gap(Origin,M.At)>Back) M.At=Along(M.At,Lane,-Back);
            else { M.At=Origin; Rush=Idle; }
        }
    }
    bool CanTarget(const Mob& E,bool Companion) const
    {
        if (!Live || E.Life==0) return false;
        if (Hearing) return !Companion;
        // Keep the leader's finishing blow for a player. Otherwise the
        // companion can clear a whole intake wave while the human idles.
        if (Companion && Zone!=Gallery && &E==&Mobs[1] && E.Life==1) return false;
        if (StoryRoom && Companion && &E==&Mobs[5]) return false;
        // Leave the charge and lower pulse available for a human lure,
        // including when a companion pounce could catch a second creature.
        if (Companion && (&E==&Mobs[0] || &E==&Mobs[6])) return false;
        return &E!=&Mobs[0] || Rush!=Down;
    }
    static void BeginRoll(Player& P,Point Dir,bool Feline)
    {
        P.RollFrom=P.At;
        P.Look=Dir;
        P.Strike=P.Buffer=0;
        P.Rest=.85;
        P.Power=P.QueuedPower=P.RollQueued=false;
        P.Dodge=Feline ? DodgeTime : PumpRoom::DodgeTime;
    }
    void Act(Player& P,Input I,int Kind,double Dt,bool Coop)
    {
        const auto Current=Swing(Kind,P.Power);
        const bool Feline=Kind==4;
        auto Dir=PumpRoom::Unit(I.Stick);
        double Speed=std::min(1.,PumpRoom::Length(I.Stick));
        P.Rest=std::max(0.,P.Rest-Dt);
        P.Grace=std::max(0.,P.Grace-Dt);
        P.Hurt=std::max(0.,P.Hurt-Dt);
        // Reserve one deliberate strike even early in a quick swing.
        // A dodge cancels it. Held quick repeat has a shorter grace period.
        if (!Feline && I.Power && !P.Dodge) P.QueuedPower=true;
        if (I.Attack) P.Buffer=.12;
        else if (P.Strike || P.Dodge) P.Buffer=std::max(0.,P.Buffer-Dt);
        const bool Moving=P.Running;
        P.Running=false;
        // Store the direction at the press. Don't steal contact from a swing
        // and don't turn an early dodge or an expired cooldown into a repeat.
        if (!Feline && I.Dodge && !P.Rest && P.Strike && P.Strike<Current.Contact &&
            Current.Contact-P.Strike<=.09)
        {
            P.RollQueued=true;
            P.RollAim=Speed>0 ? Dir : P.Look;
        }
        if ((I.Dodge || P.RollQueued) && !P.Rest && (!P.Strike || P.Strike>=Current.Contact))
        {
            BeginRoll(P,!I.Dodge ? P.RollAim : Speed>0 ? Dir : P.Look,Feline);
        }
        if (P.Dodge)
        {
            auto Travel=[](double Left) {
                double U=std::clamp((1-Left/DodgeTime-.06)/.78,0.,1.);
                return U*U*(3-2*U);
            };
            double D=Feline ? 142*(Travel(P.Dodge-Dt)-Travel(P.Dodge)) :
                184*(PumpRoom::RollTravel(P.Dodge-Dt)-PumpRoom::RollTravel(P.Dodge));
            P.At=this->Travel(P.At,P.Look,D);
            P.Dodge=P.Dodge>Dt+1.e-9 ? P.Dodge-Dt : 0;
            return;
        }
        auto StepTo=[&](Point Next,double Duration,bool Striding) {
            const double Step=Gap(P.At,Next);
            P.Distance+=Step;
            P.At=Next;
            if (!Striding) return;
            double Sample=Step;
            // Rounding can leave a fraction of a tick at the end of a swing.
            // Probe a full recovery step for the gait only. Never add its distance.
            if (Duration<1.e-9 && Dt>Duration)
            {
                Duration=Dt;
                Sample=Gap(P.At,Travel(P.At,Dir,Speed*Dt*WalkSpeed*.70));
            }
            P.Running=Sample>.001;
            if (P.Running && !Feline && Duration>0)
            {
                // Start as the boots pass, nearest the staggered guard.
                // Keep the same leading foot when changing pace mid-step.
                if (!Moving) { P.Stride=.76; P.Pace=Gait::Walk; }
                // Use actual ground speed. A little hysteresis keeps stick
                // noise near either threshold from alternating between gaits.
                const double Rate=Sample/Duration;
                if (Rate>(P.Pace==Gait::Sprint ? 298 : 326)) P.Pace=Gait::Sprint;
                else if (Rate<(P.Pace==Gait::Walk ? 154 : 132)) P.Pace=Gait::Walk;
                else P.Pace=Gait::Jog;
                // Ground units per left-to-left cycle of the baked boots.
                constexpr double Cycle[]={100,154,194};
                P.Stride=std::fmod(P.Stride+Step/Cycle[int(P.Pace)],1.);
            }
        };
        if (!P.Strike && Speed>0) P.Look=Dir;
        if (!P.Strike && !P.Buffer && !P.QueuedPower)
        {
            StepTo(Travel(P.At,Dir,Speed*Dt*(Feline ? 276 : WalkSpeed)*(I.Sprint ? 1.5 : 1.)),Dt,true);
            return;
        }
        double Was=P.Strike;
        P.Strike+=Dt;
        if (!Was)
        {
            P.Power=P.QueuedPower;
            P.QueuedPower=false;
            P.Buffer=0;
        }
        const auto T=Swing(Kind,P.Power);
        if (!Feline && Speed && !P.RollQueued)
        {
            double Release=T.Contact+.36*(T.End-T.Contact);
            double Slide=std::min(T.End,P.Strike)-std::max(Release,Was);
            if (Slide>0)
            {
                // A moving recovery can flow straight into the next stride.
                // Keep the guard between chained strikes, even while steering.
                const bool Resume=P.Strike>=T.End && !P.Buffer && !P.QueuedPower;
                StepTo(Travel(P.At,Dir,Speed*Slide*WalkSpeed*.70),Slide,Resume);
            }
        }
        if (Feline && Was<T.Contact)
        {
            double Travel=315*std::min(Dt,T.Contact-Was);
            for (auto& E : Mobs)
            {
                if (!CanTarget(E,!Coop)) continue;
                auto V=To(P.At,E.At);
                double D=PumpRoom::Length(V);
                if (PumpRoom::Dot(V,P.Look)>.8*D) Travel=std::min(Travel,std::max(0.,D-78));
            }
            P.At=this->Travel(P.At,P.Look,Travel);
        }
        if (Was<T.Contact && P.Strike>=T.Contact)
        {
            if (!Feline)
            {
                // Match the baked view. Keep this point fixed through the recovery step.
                double A=Bearing(P.Look)*3.141592653589793/12;
                if (Blow.Heavy) LastBlow=Blow;
                Blow={P.At,{std::sin(A),std::cos(A)},Time,P.Power,false,Kind};
            }
            bool Hit=false;
            const bool Bonus=(!Feline || Coop) && (P.Streak+1)%3==0;
            for (auto& E : Mobs)
            {
                if (!CanTarget(E,Feline && !Coop)) continue;
                auto V=To(P.At,E.At);
                double D=PumpRoom::Length(V);
                bool Edge=!Feline && Infused() && !(Kind%2);
                bool Quake=!Feline && Infused() && Kind%2 && P.Power;
                double Reach=Quake ? 224 : T.Reach+(Edge ? 60 : 0);
                double Cone=Quake ? -1.01 : Edge ? -.22 : T.Cone;
                if (D>Reach || (D>40 && PumpRoom::Dot(V,P.Look)<D*Cone)) continue;
                Hit=true;
                E.HitAt=E.At;
                E.Recoil=.105;
                // Two humans tagging the same target earn an interrupt together.
                bool Team=Coop && E.Flash>0 && E.Last==int(!Feline);
                if (Team)
                {
                    ++Links;
                    Together=.68;
                    for (auto& Other : Mobs) Other.Interrupt(2.);
                }
                if (Team || &E==Mobs)
                {
                    if (Rush==Aiming) Rush=Idle;
                    if (Rush==Charging) Rush=Returning;
                }
                int DamageDealt=(P.Power ? 2 : 1)+int(Bonus);
                if (Hearing && Counter>0)
                {
                    Counter=0;
                    CounterHit=.48;
                    DamageDealt+=3;
                }
                E.Life=std::max(0,E.Life-DamageDealt);
                if (!E.Life)
                {
                    E.Fading=.32;
                    if (&E==Mobs) Rush=Idle;
                    if (!StoryRoom) { E.Respawn=2.8; ++Knockouts; }
                }
                if (StoryRoom && !Hearing && E.Life && &E!=Mobs && !Cap(int(&E-Mobs)))
                {
                    // A third hit pushes the pack out of its surround. The
                    // same shove can set up a jet or a puffball crossfire.
                    double Shove=Quake ? 170 : Bonus ? 120 : P.Power ? 86 : 38;
                    E.At=Travel(E.At,PumpRoom::Unit(V),Shove);
                }
                E.Last=Feline;
                E.Flash=.46;
                E.Interrupt(T.Stun);
            }
            if (Live) P.Streak=Hit ? P.Streak+1 : 0;
            // One cue per swing. Taking damage later in this step can reset the streak.
            if (Feline && Hit)
                Paw=Bonus ? PawSound::Accent : P.Streak%2 ? PawSound::Tap : PawSound::Swipe;
            if (!Feline) { Contact=true; Landed=Connected=Blow.Landed=Hit; }
        }
        if (P.Strike>=T.End) P.Strike=0;
    }
    void Advance(double Dt,Input One,Input Two,bool Coop,Point SealAt={})
    {
        Paw=PawSound::Silent;
        Time+=Dt;
        Spores=std::max(0.,Spores-Dt);
        for (auto& E:Mobs) E.Recoil=std::max(0.,E.Recoil-Dt);
        if (!StoryRoom)
            for (auto& E:Mobs)
            {
                E.Fading=std::max(0.,E.Fading-Dt);
                if (E.Respawn && (E.Respawn-=Dt)<=0)
                    E={&E==Mobs ? Post : E.At,2.5};
            }
        Contact=Connected=false;
        Together=std::max(0.,Together-Dt);
        if (!Jack.Strike && !Jack.Dodge)
        {
            Gear=(Gear+Pending+Unlocked)%Unlocked;
            Pending=0;
        }
        Act(Jack,One,Gear,Dt,Coop);
        if (!Coop) Two={};
        if (!Coop && StoryRoom)
        {
            // Follow the same stair as Jack. Never volunteer to spend the
            // charge or either puffball that the players may need for the plate.
            Point Target=PursuingOrder ? Order : Jack.At;
            auto Above=[](Point P){return P.Y<274 || (P.X>1280 && P.Y<417);};
            if (Zone==Gallery && (Above(Cat.At) || Above(Target)))
            {
                // A direct line across the water would strand her at the rail.
                auto Clear=[&](Point B) {
                    Point V=PumpRoom::Unit(To(Cat.At,B));
                    for(double D=4; D<Gap(Cat.At,B); D+=4)
                        if (!Deck(Along(Cat.At,V,D))) return false;
                    return true;
                };
                if (!Clear(Target))
                {
                    Point Bottom{1357,439}, Top{1450,228};
                    if (Target.Y<Cat.At.Y) Target=Clear(Top) ? Top : Bottom;
                    else Target=Clear(Bottom) ? Bottom : Top;
                }
            }
            else if (Live && !PursuingOrder)
            {
                double Nearest=225;
                for (auto& E:Mobs)
                    if (CanTarget(E,true) && Gap(Jack.At,E.At)<385 && Gap(Cat.At,E.At)<Nearest)
                    {
                        Target=E.At;
                        Nearest=Gap(Cat.At,E.At);
                    }
                Two.Attack=Nearest<120;
            }
            if (Gap(Cat.At,Target)>((!PursuingOrder && Target.X==Jack.At.X && Target.Y==Jack.At.Y) ? 100 : 9))
                Two.Stick=Zone==Nursery || (PursuingOrder && Zone==Confluence) ? AroundIsland(Cat.At,Target) : PumpRoom::Unit(To(Cat.At,Target));
        }
        else if (!Coop)
        {
            Mob* Goal=nullptr;
            for (auto& E : Mobs)
                if (CanTarget(E,true) && (!Goal || Gap(Cat.At,E.At)<Gap(Cat.At,Goal->At))) Goal=&E;
            Two={};
            if (Goal)
            {
                auto V=To(Cat.At,Goal->At);
                Two.Attack=PumpRoom::Length(V)<151 && Goal->Pulse<1.1;
                if (PumpRoom::Length(V)>=105 || Two.Attack) Two.Stick=PumpRoom::Unit(V);
            }
        }
        Act(Cat,Two,4,Dt,Coop);
        if (!Live || Hearing) return;
        if (StoryRoom) Pursue(Dt);
        if (Zone==Nursery) TrackLure(Coop);
        // Resolve the moving target at the instant each pulse lands, even
        // when both the charge and the pulse start in one long frame.
        while (Dt>0)
        {
            double Step=std::min(Dt,1./60);
            for (int I : {5,6}) if (Mobs[I].Life) Step=std::min(Step,Mobs[I].Pulse);
            MoveMaw(Step,Coop,SealAt);
            if (Rush==OnSeal) return;
            for (int I=0; I<(StoryRoom ? 10 : 7); ++I)
            {
                auto& E=Mobs[I];
                if (!E.Life) continue;
                E.Flash=std::max(0.,E.Flash-Step);
                E.Burst=std::max(0.,E.Burst-Step);
                if (Hunters==Runners && !Cap(I) && E.Pulse<=Tell(I)+Step)
                {
                    // Commit to one patch of ground. Never home in on a dodge
                    // or cut through the stone bed to reach a target.
                    if (!E.Landing.X)
                    {
                        Point Goal=(I%2 ? Jack : Cat).At;
                        E.Heading=PumpRoom::Unit(To(E.At,Goal));
                        E.Landing=E.At;
                        for (double D=3; D<=std::min(180.,Gap(E.At,Goal)-55); D+=3)
                        {
                            Point Next=Along(E.At,E.Heading,D);
                            if (!Floor(Next)) break;
                            E.Landing=Next;
                        }
                    }
                    if (E.Pulse<=Step) E.At=E.Landing;
                    else if (E.Pulse-Step<Pounce)
                        E.At=Along(E.At,To(E.At,E.Landing),1-(E.Pulse-Step)/std::min(E.Pulse,Pounce));
                }
                if (!I || (E.Pulse-=Step)>0) continue;
                E.Landing={};
                for (Player* P : {&Jack,&Cat})
                    if (!P->Dodge && Gap(P->At,E.At)<=Radius(I)) Hurt(*P,Coop);
                if (Zone==Nursery && I==5)
                {
                    bool Close=Gap(Jack.At,E.At)<236 || (Coop && Gap(Cat.At,E.At)<236);
                    Scattered=HunterMask(true);
                    if (!Close) Scattered&=Baited;
                    Baited=0;
                    Spores=SporeTime;
                }
                if (Cap(I) && Rush==Charging && Gap(Mobs[0].At,E.At)<=Radius(I))
                {
                    ++Tricks;
                    Rush=Down;
                    Impact=Mobs[0].At;
                    Elapsed=0;
                    Mobs[0].Last=-1;
                    Mobs[0].Flash=0;
                }
                E.Pulse=4.8;
                E.Burst=.2;
            }
            Dt-=Step;
        }
    }
};
