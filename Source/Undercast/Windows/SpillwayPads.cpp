#include "CoreMinimal.h"
#include "../SpillwayPads.h"
#include "HAL/PlatformTime.h"

#pragma pack (push,8)
#include "Windows/AllowWindowsPlatformTypes.h"
#include <XInput.h>
#include "Windows/HideWindowsPlatformTypes.h"
#pragma pack (pop)

static_assert(SpillwayPads::Slots==XUSER_MAX_COUNT && SpillwaySlot::TriggerRest==XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
static_assert(SpillwaySlot::Start==XINPUT_GAMEPAD_START && SpillwaySlot::LeftThumb==XINPUT_GAMEPAD_LEFT_THUMB &&
    SpillwaySlot::Down==XINPUT_GAMEPAD_DPAD_DOWN && SpillwaySlot::LB==XINPUT_GAMEPAD_LEFT_SHOULDER &&
    SpillwaySlot::RB==XINPUT_GAMEPAD_RIGHT_SHOULDER && SpillwaySlot::A==XINPUT_GAMEPAD_A &&
    SpillwaySlot::B==XINPUT_GAMEPAD_B && SpillwaySlot::X==XINPUT_GAMEPAD_X && SpillwaySlot::Y==XINPUT_GAMEPAD_Y);

// Unreal merges every pad into player one. Sample the slots separately for co-op.
void SpillwayPads::Read(int)
{
    // Polling an empty slot can stall a frame. Look for new pads once a second.
    static double Retry[Slots]={};
    const double Now=FPlatformTime::Seconds();
    SpillwaySlot Found[Slots];
    for (int I=0; I<Slots; ++I)
    {
        if (Now<Retry[I]) continue;
        XINPUT_STATE State={};
        if (XInputGetState(DWORD(I),&State)!=ERROR_SUCCESS)
        {
            Retry[I]=Now+1;
            continue;
        }
        const auto& G=State.Gamepad;
        auto& S=Found[I];
        S.Connected=true;
        S.Buttons=G.wButtons;
        S.RightTrigger=G.bRightTrigger;
        S.LeftX=G.sThumbLX;
        S.LeftY=G.sThumbLY;
    }
    Seat(Found);
}
