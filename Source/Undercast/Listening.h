#pragma once
#include <algorithm>
#include <cmath>

namespace Apartment
{
// Follow the Blender keys at frames 1, 47 and 113, with a longer exhale.
inline double Inhale(double Seconds)
{
    const double Frame = std::fmod(Seconds*24,112.);
    const double U = Frame < 46 ? Frame/46 : (112-Frame)/66;
    return U*U*(3-2*U);
}

struct FPose
{
    double Ear, Head, Breath, Lid, Gaze;
};

// The vehicle on the 19 s street loop is closest at 7 s. Eyes lead the chin.
inline FPose Listen(double Seconds)
{
    const double T = std::fmod(Seconds,19.);
    auto Ease = [T](double A, double B) {
        double U = std::clamp((T-A)/(B-A),0.,1.);
        return U*U*(3-2*U);
    };
    auto Pulse = [&](double A, double B, double C, double D) {
        return Ease(A,B)*(1-Ease(C,D));
    };
    const double Ear = Pulse(3.9,4.17,5.02,5.6) + .28*Pulse(7.6,7.73,7.81,8.1);
    const double Head = Pulse(4.68,5.65,8.1,10.25);
    const double Awake = Pulse(4.22,4.60,8.7,10.9);
    const double Blink = Pulse(1.1,1.18,1.22,1.47)+Pulse(12,12.08,12.12,12.36);
    const double Breath = std::sin(Seconds*2.24+.19*std::sin(Seconds*1.2));
    return {Ear, Head, Breath, (.26+.74*Awake)*(1-Blink), Awake-.68*Head};
}
}
