#include "../SpillwayPads.h"
#if !UE_BUILD_SHIPPING
#include "Mac/MacSystemIncludes.h"
#import <GameController/GameController.h>

// The engine's Mac backend swaps a shared pair of button buffers once per
// device in UE 5.8.2. Sample each extended pad separately for this drill.
void SpillwayPads::Read(int Frame)
{
    @autoreleasepool
    {
        using Pad=SpillwayPad;
        NSArray<GCController*>* Devices;
        if (Frame)
        {
            // Writable Apple snapshots exercise the same profile and edge
            // detection as connected controllers, including a held Menu.
            static GCController* First=[[GCController controllerWithExtendedGamepad] retain];
            static GCController* Other=[[GCController controllerWithExtendedGamepad] retain];
            auto* P=First.extendedGamepad;
            auto* Q=Other.extendedGamepad;
            [P.buttonMenu setValue:Frame>=6 && Frame<=9];
            [P.buttonB setValue:Frame==14 || Frame==324 || Frame==466];
            [P.dpad.yAxis setValue:Frame>=55 && Frame<=57 ? -1 : 0];
            [P.leftThumbstick.xAxis setValue:(Frame>=34 && Frame<42) || (Frame>=362 && Frame<430) ||
                (Frame>=466 && Frame<500) ? 1 : 0];
            [P.leftThumbstick.yAxis setValue:Frame>=362 && Frame<430 ? -1 : 0];
            [P.buttonX setValue:Frame==65 || Frame==136 || Frame==205 || Frame==284];
            [P.rightShoulder setValue:Frame==117 || Frame==186 || Frame==265];
            [Q.buttonMenu setValue:(Frame>=30 && Frame<=33) || Frame==351 || Frame==571];
            [Q.leftThumbstick.xAxis setValue:Frame>=34 && Frame<49 ? -1 : Frame>=163 && Frame<190 ? -.67 : Frame>=242 && Frame<285 ? 1 : 0];
            [Q.leftThumbstick.yAxis setValue:Frame>=163 && Frame<190 ? -1 : Frame>=242 && Frame<285 ? .55 : 0];
            [Q.buttonX setValue:Frame==65 || Frame==205];
            if (Frame==9) Devices=@[];
            else if (Frame<9 || Frame>=578) Devices=@[First];
            else Devices=Frame<50 ? @[First,Other] : @[Other,First];
        }
        else Devices=GCController.controllers;
        Pad A,B;
        for (GCController* C in Devices)
        {
            auto* P=C.extendedGamepad;
            if (!P) continue;
            uintptr_t Id=reinterpret_cast<uintptr_t>(C);
            bool Primary=Id==One.Device || (Id!=Two.Device && !One.Device && !A.Device);
            auto& Next=Primary ? A : B;
            const auto& Prev=Primary ? One : Two;
            if (Next.Device || (Prev.Device && Id!=Prev.Device)) continue;
            Next.Device=Id;
            Next.Horizontal=P.leftThumbstick.xAxis.value;
            Next.Vertical=-P.leftThumbstick.yAxis.value;
            Next.Held=Pad::Menu*P.buttonMenu.pressed | Pad::A*P.buttonA.pressed | Pad::B*P.buttonB.pressed |
                Pad::X*P.buttonX.pressed | Pad::Y*P.buttonY.pressed | Pad::Left*P.leftShoulder.pressed |
                Pad::Right*P.rightShoulder.pressed | Pad::ToggleHUD*P.dpad.down.pressed;
            Next.Pressed=Next.Held & ~Prev.Held;
        }
        One=A;
        Two=B;
    }
}
#endif
