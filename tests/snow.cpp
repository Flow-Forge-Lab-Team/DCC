#include "SnowRescue.h"
#include <cassert>

int main()
{
    using Beat = SnowRescue::Beat;
    SnowRescue r;
    auto move = [&](double x, double y, int frames) {
        while (frames-- > 0) r.Advance(1./60,x,y,false,false);
    };
    r.Advance(.01,0,0,true,true);
    assert(r.Opening);
    auto intro = r;
    for (int i=0; i<240; ++i) intro.Advance(1./60,0,0,false,false);
    assert(!intro.Opening && intro.Stage == Beat::Search && intro.Distance == 0);
    move(0,-1,120);
    assert(!r.Opening);
    assert(r.Stage == Beat::Search && r.Y >= 622);
    move(1,0,110);
    move(0,-1,28);
    assert(r.Near() && !r.CanCatch());
    r.Advance(.01,0,0,false,true);
    assert(r.Stage == Beat::Search);
    auto direct = r;
    r.Advance(.01,0,0,true,false);
    assert(r.Stage == Beat::Calling && r.Branch() == 984);
    move(1,1,80);
    assert(r.X == direct.X && r.Branch() < 984);
    move(0,0,300);
    assert(r.Stage == Beat::Waiting && r.CanCatch());
    r.Advance(.01,0,0,true,false);
    move(0,0,55);
    assert(r.Stage == Beat::Jump);
    move(0,0,45);
    assert(r.Stage == Beat::Safe);
    move(1,0,200);
    assert(r.X <= 1016 && r.X > 960);
    r.Advance(.01,0,0,true,true);
    assert(r.Stage == Beat::Safe);
    r = direct;
    move(1,0,34);
    r.Advance(.01,0,0,false,true);
    assert(r.Stage == Beat::Reaching);
    move(0,0,120);
    assert(r.Stage == Beat::Safe && !r.Called);
    r = {};
    assert(r.Opening && !r.Near() && !r.Called && r.Distance == 0 && r.Stage == Beat::Search);
}
