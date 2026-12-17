#pragma once
#include "PumpGallery.h"

// The packaged replay and portable tests use the same ordinary controls.
// No writes to the room, no teleports and no skipped encounters.
inline Spillway::Input DriveUnderworks(const PumpGallery& R,bool& Use,bool Combat=false)
{
    Spillway::Input I;
    Use=false;
    auto Steer=[&](Spillway::Point P) {
        return R.Zone==R.Nursery ? R.AroundIsland(R.Jack.At,P) : PumpRoom::Unit(R.To(R.Jack.At,P));
    };
    auto Go=[&](Spillway::Point P,double Stop=20.) {
        if (R.Gap(R.Jack.At,P)>Stop) I.Stick=Steer(P);
    };
    if (R.Cleared)
    {
        Go(R.Arch);
        Use=R.Available(R.Jack.At,false)==R.Cross;
    }
    else if (R.Choosing())
    {
        Go(R.Bed(R.Scout));
        Use=R.Available(R.Jack.At,false)!=R.None;
    }
    else if (Combat || (R.Zone==R.Nursery && (!R.Mobs[5].Life || !R.HunterMask(false))))
    {
        double Near=2000;
        for (auto& E:R.Mobs)
        {
            double D=R.Gap(R.Jack.At,E.At);
            if (!R.CanTarget(E,false) && (R.Live || !E.Life)) continue;
            if (D>=Near) continue;
            Near=D;
            I.Stick=Steer(E.At);
            I.Attack=D<116;
        }
    }
    else if (R.Zone==R.Intake)
    {
        Go(R.Valve(R.Seal==1));
        Use=R.Available(R.Jack.At,false)==R.Flush && R.Caught()>=2;
    }
    else if (R.Zone==R.Nursery)
    {
        auto P=R.Mobs[5].At;
        if (R.Mobs[5].Pulse<.22 && !R.Jack.Rest) I={{0,1},false,true};
        else Go({P.X,P.Y+48});
    }
    else if (R.Zone==R.Scales)
    {
        if (R.Rush==R.Aiming && R.Mobs[0].Pulse<.68 && !R.Jack.Rest)
            I={{R.Lane.Y,-R.Lane.X},false,true};
        else if (R.Rush!=R.Aiming && R.Rush!=R.Charging) Go(R.Mark());
    }
    else Go(R.Mark(R.Plates&1));
    return I;
}
