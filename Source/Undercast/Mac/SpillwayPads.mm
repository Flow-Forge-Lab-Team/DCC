#include "../SpillwayPads.h"
#include "Mac/MacSystemIncludes.h"
#import <GameController/GameController.h>

#if !UE_BUILD_SHIPPING
static NSString* SampleCurrent;
static NSString* SampleFirst;
#endif

static bool IsPlayStation(NSString* Category)
{
    return [Category isEqualToString:GCProductCategoryDualSense] ||
           [Category isEqualToString:GCProductCategoryDualShock4];
}

bool SpillwayPad::CurrentPlayStation()
{
    @autoreleasepool
    {
        NSString* Active=nil;
        NSString* First=nil;
#if !UE_BUILD_SHIPPING
        Active=SampleCurrent;
        First=SampleFirst;
        if (!First)
#endif
        {
            Active=GCController.current.productCategory;
            if (!Active) First=GCController.controllers.firstObject.productCategory;
        }
        return IsPlayStation(Active ?: First);
    }
}

// The engine's Mac backend swaps a shared pair of button buffers once per
// device in UE 5.8.2. Sample each extended pad separately for local co-op.
void SpillwayPads::Read(int Frame)
{
    @autoreleasepool
    {
        using Pad=SpillwayPad;
        NSArray<GCController*>* Devices;
#if !UE_BUILD_SHIPPING
        if (Frame)
        {
            // Writable Apple snapshots exercise the same profile and edge
            // detection as connected controllers, including a held Menu.
            static GCController* First=[[GCController controllerWithExtendedGamepad] retain];
            static GCController* Other=[[GCController controllerWithExtendedGamepad] retain];
            auto* P=First.extendedGamepad;
            auto* Q=Other.extendedGamepad;
            [P.buttonMenu setValue:(Frame>=6 && Frame<=9) || Frame==600 || (Frame>=671 && Frame<674)];
            [P.rightTrigger setValue:Frame>=708 && Frame<=733];
            [P.leftThumbstickButton setValue:(Frame>=738 && Frame<742) || Frame==746];
            [P.buttonB setValue:Frame==748 || Frame==14 || Frame==324 || Frame==466 || Frame==648];
            [P.dpad.yAxis setValue:(Frame>=55 && Frame<=57) || Frame==643 ? -1 : 0];
            [P.leftThumbstick.xAxis setValue:Frame>=738 && Frame<750 ? -1 : (Frame>=34 && Frame<42) || (Frame>=362 && Frame<430) ||
                (Frame>=466 && Frame<500) ? 1 : Frame>=613 && Frame<624 ? -1 : 0];
            [P.leftThumbstick.yAxis setValue:Frame>=738 && Frame<750 ? -.34 : Frame>=34 && Frame<42 ? -.16 : Frame>=362 && Frame<430 ? -1 : 0];
            [P.buttonX setValue:Frame==65 || Frame==136 || Frame==205 || Frame==284 || Frame==626 || Frame==789];
            [P.buttonY setValue:Frame==644];
            [P.rightShoulder setValue:Frame==117 || Frame==186 || Frame==265 || Frame==645];
            [Q.buttonMenu setValue:(Frame>=30 && Frame<=33) || Frame==351 || Frame==571];
            [Q.leftThumbstick.xAxis setValue:Frame>=34 && Frame<49 ? -1 : Frame>=163 && Frame<190 ? -.8 : Frame>=242 && Frame<285 ? 1 : 0];
            [Q.leftThumbstick.yAxis setValue:Frame>=34 && Frame<49 ? -.16 : Frame>=163 && Frame<190 ? -1 : Frame>=242 && Frame<285 ? .55 : 0];
            [Q.buttonX setValue:Frame==65 || Frame==205];
            if (Frame==9 || (Frame>=691 && Frame<700)) Devices=@[];
            else if (Frame<9 || Frame>=578) Devices=@[First];
            else Devices=Frame<50 ? @[First,Other] : @[Other,First];
        }
        else
#endif
            Devices=GCController.controllers;
        Pad A,B;
#if !UE_BUILD_SHIPPING
        SampleCurrent=SampleFirst=nil;
#endif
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
            NSString* Category=C.productCategory;
#if !UE_BUILD_SHIPPING
            // Generic writable snapshots have no manufacturer. Exercise the
            // same classification with a mixed pair, then a lone DualShock.
            if (Frame)
            {
                Category=Frame>=578 ? GCProductCategoryDualShock4 :
                    Primary ? GCProductCategoryXboxOne : GCProductCategoryDualSense;
                if (!SampleFirst) SampleFirst=Category;
                // The second pad is current while both are connected. A
                // lone pad exercises the fallback when there is no current pad.
                if (Devices.count==2 && !Primary) SampleCurrent=Category;
            }
#endif
            Next.PlayStation=IsPlayStation(Category);
            Next.Horizontal=P.leftThumbstick.xAxis.value;
            Next.Vertical=-P.leftThumbstick.yAxis.value;
            Next.FilterStick();
            Next.Held=Pad::Menu*P.buttonMenu.pressed | Pad::A*P.buttonA.pressed | Pad::B*P.buttonB.pressed |
                Pad::X*P.buttonX.pressed | Pad::Y*P.buttonY.pressed | Pad::Left*P.leftShoulder.pressed |
                Pad::Right*P.rightShoulder.pressed | Pad::ToggleHUD*P.dpad.down.pressed |
                Pad::Sprint*P.leftThumbstickButton.pressed | Pad::Power*P.rightTrigger.pressed;
            Next.Pressed=Next.Held & ~Prev.Held;
        }
        One=A;
        Two=B;
    }
}
