#pragma once
#include "PumpRoom.h"

// Exercise defeat, then play an entire new run using only player inputs.
struct PumpExercise
{
    using R=PumpRoom;
    bool Retried=false;
    double Pause=0;
    R::Input Next(const R& N,double Dt)
    {
        R::Input I;
        if (N.State==R::Arrival)
        {
            Pause+=Dt;
            if (Pause>=2) { I.Use=true; Pause=0; }
            return I;
        }
        if (N.State==R::Lost && !Retried)
        {
            Pause+=Dt;
            if (Pause>=1.5) { Retried=true; I.Retry=true; Pause=0; }
            return I;
        }
        if (!Retried || N.State!=R::Playing) return I;
        auto HeadFor=[&](R::Point Goal) {
            R::Point V=R::Steer(N.Jack,Goal);
            I.X=V.X; I.Y=V.Y;
        };
        I.Heal=N.Health<=55 && N.Tonics && !N.Healing;
        if (!N.Alive())
        {
            for (auto& D:N.Loot)
                if (D.Active) { HeadFor(D.Pos); return I; }
            int Pick=N.Wave==R::Waves ? 3 : (N.Health<=55 && !N.Tonics ? 1 : N.Wave%3);
            if (N.Nearby()!=Pick) HeadFor(Pick==3 ? R::Chest : R::Pumps[Pick]);
            else
            {
                Pause+=Dt;
                if (Pause>=1.2) { I.Use=true; Pause=0; }
            }
            return I;
        }
        double Best=1.e5;
        for (auto& E:N.Enemies)
        {
            if (!E.HP) continue;
            double D=R::Gap(N.Jack,E.Pos);
            if (E.Action==R::Warn && E.Timer<.20 && !N.DodgeWait)
            {
                R::Point V=R::Unit(R::Delta(E.Pos,E.Target));
                if (E.Type==R::Puffball && R::Gap(N.Jack,E.Target)<R::Splash)
                {
                    HeadFor(E.Pos);
                    I.Dodge=true;
                    return I;
                }
                if (E.Type==R::Cindermaw && D<440)
                {
                    I.X=-V.Y; I.Y=V.X;
                    I.Dodge=true;
                    return I;
                }
            }
            if (D>=Best) continue;
            Best=D;
            I.Attack=D<=R::Reach-8;
            if (D>120) HeadFor(E.Pos);
            else I.X=I.Y=0;
        }
        return I;
    }
};
