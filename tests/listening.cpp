#include "Listening.h"
#include <cassert>
#include <cmath>

int main()
{
    using namespace Apartment;
    const auto Drowsy = Listen(3.5), Ear = Listen(4.2), Eyes = Listen(4.6), Alert = Listen(6);
    assert(Ear.Ear > .9 && Ear.Lid == Drowsy.Lid && Ear.Head == 0);
    assert(Eyes.Lid > .9 && Eyes.Head == 0 && Eyes.Gaze > .9);
    assert(Alert.Head > .95 && Alert.Lid > .95 && Alert.Gaze < Eyes.Gaze);
    assert(Listen(12.08).Lid < .01 && Listen(12.4).Lid == Drowsy.Lid);
    assert(std::abs(Listen(1).Breath - Listen(2).Breath) > .15);
    for (int I=0; I<1900; ++I)
    {
        auto P = Listen(.01*I), Q = Listen(19+.01*I);
        assert(std::abs(P.Head-Q.Head) < .001 && std::abs(P.Lid-Q.Lid) < .001);
        assert(P.Lid >= 0 && P.Lid <= 1 && std::abs(P.Breath) <= 1);
    }
}
