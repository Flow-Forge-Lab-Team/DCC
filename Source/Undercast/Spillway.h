#pragma once
#include "PumpRoom.h"

// The camera looks down at 36 degrees. Store feet on the painting, measure
// travel and attack circles on the ground. The drill never owns a save slot.
struct Spillway
{
    using Point=PumpRoom::Point;
    struct Input { Point Stick{}; bool Attack=false, Dodge=false; };
    struct Player
    {
        Point At, Look;
        double Distance=0, Strike=0, Dodge=0, Rest=0, Hurt=0, Buffer=0;
        int Streak=0;
        bool Running=false;
    };
    struct Mob
    {
        Point At;
        double Pulse, Flash=0, Burst=0;
        int Last=-1;
    };
    struct Take { double Contact, End, Reach, Cone, Stun; };
    // Atlas order is sword, mace, greatsword, warhammer, Duchess.
    static constexpr Take Takes[]={{.14,.42,139,.39,1.5},{.21,.51,127,.64,2.6},
        {.28,.67,177,.04,1.9},{.37,.79,158,-.18,3.3},{.19,.53,98,.28,2}};
    static constexpr double Depth=.588, DodgeTime=.38, Warning=1;
    Player Jack{{578,444},{1,0}}, Cat{{955,374},{-1,0}};
    Mob Mobs[7]={{{695,444},2.1},{{811,371},3.4},{{461,407},4.7},{{1110,595},5.4},
                 {{801,650},6.5},{{1067,333},2.8},{{712,557},4.1}};
    int Gear=0, Pending=0, Links=0;
    double Time=0, Together=0;

    static Point To(Point A,Point B) { return {B.X-A.X,(B.Y-A.Y)/Depth}; }
    static double Gap(Point A,Point B) { return PumpRoom::Length(To(A,B)); }
    static double Radius(int I) { return I<5 ? 132 : 169; }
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
    void Act(Player& P,Input I,int Kind,double Dt,bool Coop)
    {
        const Take& T=Takes[Kind];
        const bool Feline=Kind==4;
        auto Dir=PumpRoom::Unit(I.Stick);
        double Speed=std::min(1.,PumpRoom::Length(I.Stick));
        P.Rest=std::max(0.,P.Rest-Dt);
        P.Hurt=std::max(0.,P.Hurt-Dt);
        if (I.Attack) P.Buffer=.12;
        else if (P.Strike || P.Dodge) P.Buffer=std::max(0.,P.Buffer-Dt);
        P.Running=false;
        if (I.Dodge && !P.Rest && (!P.Strike || P.Strike>=T.Contact))
        {
            P.Strike=P.Buffer=0;
            P.Rest=.85;
            P.Dodge=DodgeTime;
            if (Speed>0) P.Look=Dir;
        }
        if (P.Dodge)
        {
            auto Travel=[](double Left) {
                double U=std::clamp((1-Left/DodgeTime-.06)/.78,0.,1.);
                return U*U*(3-2*U);
            };
            P.At=Walk(P.At,P.Look,142*(Travel(P.Dodge-Dt)-Travel(P.Dodge)));
            P.Dodge=std::max(0.,P.Dodge-Dt);
            return;
        }
        if (!P.Strike && Speed>0) P.Look=Dir;
        if (!P.Strike && !P.Buffer)
        {
            auto Next=Walk(P.At,Dir,Speed*Dt*(Feline ? 276 : 231));
            double Step=Gap(P.At,Next);
            P.Distance+=Step;
            P.Running=Step>.001;
            P.At=Next;
            return;
        }
        double Was=P.Strike;
        P.Strike+=Dt;
        if (!Was) P.Buffer=0;
        if (Feline && Was<T.Contact)
        {
            double Travel=315*std::min(Dt,T.Contact-Was);
            for (auto& E : Mobs)
            {
                auto V=To(P.At,E.At);
                double D=PumpRoom::Length(V);
                if (PumpRoom::Dot(V,P.Look)>.8*D) Travel=std::min(Travel,std::max(0.,D-78));
            }
            P.At=Walk(P.At,P.Look,Travel);
        }
        if (Was<T.Contact && P.Strike>=T.Contact)
        {
            bool Hit=false;
            for (auto& E : Mobs)
            {
                auto V=To(P.At,E.At);
                double D=PumpRoom::Length(V);
                if (D>T.Reach || (D>40 && PumpRoom::Dot(V,P.Look)<D*T.Cone)) continue;
                Hit=true;
                // Two humans tagging the same target earn an interrupt together.
                if (Coop && E.Flash>0 && E.Last==int(!Feline))
                {
                    ++Links;
                    Together=.68;
                    for (auto& Other : Mobs) Other.Pulse=std::max(Other.Pulse,2.);
                }
                E.Last=Feline;
                E.Flash=.46;
                E.Pulse=std::max(E.Pulse,T.Stun);
            }
            P.Streak=Hit ? P.Streak+1 : 0;
        }
        if (P.Strike>=T.End) P.Strike=0;
    }
    void Advance(double Dt,Input One,Input Two,bool Coop)
    {
        Time+=Dt;
        Together=std::max(0.,Together-Dt);
        if (!Jack.Strike && !Jack.Dodge)
        {
            Gear=(Gear+Pending+4)%4;
            Pending=0;
        }
        Act(Jack,One,Gear,Dt,Coop);
        if (!Coop)
        {
            auto* Goal=&Mobs[0];
            for (auto& E : Mobs)
                if (Gap(Cat.At,E.At)<Gap(Cat.At,Goal->At)) Goal=&E;
            auto V=To(Cat.At,Goal->At);
            bool Near=PumpRoom::Length(V)<151;
            Two={PumpRoom::Unit(V),Near && Goal->Pulse<1.1};
            if (PumpRoom::Length(V)<105 && !Two.Attack) Two.Stick={};
        }
        Act(Cat,Two,4,Dt,Coop);
        for (int I=0; auto& E : Mobs)
        {
            E.Flash=std::max(0.,E.Flash-Dt);
            E.Burst=std::max(0.,E.Burst-Dt);
            E.Pulse-=Dt;
            if (E.Pulse<=0)
            {
                for (Player* P : {&Jack,&Cat})
                    if (!P->Dodge && Gap(P->At,E.At)<=Radius(I))
                    {
                        P->Hurt=.43;
                        P->Streak=0;
                    }
                E.Pulse=4.8;
                E.Burst=.2;
            }
            ++I;
        }
    }
};
