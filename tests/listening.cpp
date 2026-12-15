#include "Listening.h"
#include <cassert>
#include <cmath>

int main()
{
    using namespace Apartment;
    assert(Inhale(0) == 0 && Inhale(46./24) == 1 && Inhale(112./24) == 0);
    for (int I=1; I<=112; ++I)
    {
        const double Rise = Inhale(I/24.)-Inhale((I-1)/24.);
        assert((I<=46 ? Rise>0 : Rise<0) && std::abs(Rise) < .034);
    }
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
    return 0;
}
