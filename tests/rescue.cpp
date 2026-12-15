#include "Rescue.h"
#include <cassert>

int main()
{
    Rescue encounter;
    assert(!encounter.Try(Rescue::Reach + 1));
    assert(!encounter.Complete());
    assert(encounter.Try(Rescue::Reach));
    assert(encounter.Complete());
    assert(!encounter.Try(0));
    encounter.Reset();
    assert(!encounter.Complete());
    assert(encounter.Try(0));
    return 0;
}
