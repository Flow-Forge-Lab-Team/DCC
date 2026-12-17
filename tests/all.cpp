// Unified C++20 test runner combining unit, property, and formal-invariant suites (1 compile + 1 launch).
#include "ChapterSlot.h"
#include <chrono>
#include "ChapterCheckpoint.h"
#include "Listening.h"
#include "NightExercise.h"
#include "PumpExercise.h"
#include "Rescue.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <queue>
#include <set>
#include <tuple>
#define UNDERCAST_COMBINED_TESTS
#define main main_rescue
namespace SuiteRescue {
#include "rescue.cpp"
}
#undef main
#define main main_listening
namespace SuiteListening {
#include "listening.cpp"
}
#undef main
#define main main_snow
namespace SuiteSnow {
#include "snow.cpp"
}
#undef main
#define main main_night
namespace SuiteNight {
#include "night.cpp"
}
#undef main
#define main main_pump
namespace SuitePump {
#include "pump.cpp"
}
#undef main
#define main main_checkpoint
namespace SuiteCheckpoint {
#include "checkpoint.cpp"
}
#undef main
#include "spillway.cpp"
#include "finale.cpp"
#include "properties.cpp"
#include "invariants.cpp"
int main()
{
    SuiteRescue::main_rescue(); SuiteListening::main_listening(); SuiteSnow::main_snow();
    SuiteNight::main_night(); SuitePump::main_pump(); SuiteCheckpoint::main_checkpoint();
    TestSpillway();
    TestRecovery(); TestFieldKit(); TestCustodian();
    PropRescue(); PropListening(); PropSnowRescue(); PropQuietNight(); PropPumpRoom();
    ProveQuietNightStateSpace(); ProveSpatialConnectivity(); ProvePumpGeometryAndBounds();
    ProveAtlasAndOctantInvariants(); ProveListeningSmoothness();
    return 0;
}
