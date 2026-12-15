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
    enum Action { None, Pull, Wind, Find, Fit, Recover, Finish } Last=None;

    void Enter(bool Scouted,Drainage Saved,bool Practice=false)
    {
        *this=PumpGallery{};
        StoryRoom=true;
        Preview=Practice;
        Scout=Scouted;
        Progress=Saved;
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
        if (!Duchess && Progress.Gem==Drainage::Loose) return Fit;
        return None;
    }
    void Play(double Dt,Input One,Input Two,bool Pair,bool Use,bool Assist,Equipment& GearBag)
    {
        Notice=std::max(0.,Notice-Dt);
        auto A=Use ? Available(Jack.At,false) : None;
        if (A==None && Pair && Assist) A=Available(Cat.At,true);
        if (A!=None)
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
        Decoy=std::max(0.,Decoy-Dt);
        Point From=Jack.At;
        bool Rolling=Jack.Dodge>0;
        Advance(Dt,One,Two,Pair);
        if (!Rolling && Jack.Dodge && Progress.Active(GearBag))
        {
            EchoAt=From;
            EchoLook=Jack.Look;
            EchoGear=Gear;
            Decoy=2.6;
        }
        if (Progress.Stage==Drainage::Running) RestoredFor+=Dt;
        if (!Live) return;
        bool Ghost=Decoy>0 && Gap(EchoAt,Plate)<90;
        bool Heavy=Rush==Down && Gap(Mobs[0].At,Plate)<90;
        auto Holding=[](const Player& P) { return !P.Hurt && !P.Dodge && Gap(P.At,Plate)<90; };
        if (Ghost) Progress.Learned=true;
        bool Held=Ghost || Heavy || Holding(Jack) || (Pair && Holding(Cat));
        Pressure=Held ? std::min(1.,Pressure+Dt/(Heavy ? .75 : 1.65)) : 0;
        if (Pressure>=1)
        {
            Progress.Stage=Drainage::Running;
            Live=false;
            Rush=Idle;
            Last=Finish;
            Notice=4;
            for (auto& E:Mobs) E.Flash=E.Burst=0;
        }
    }
};
