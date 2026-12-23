#include "SnowScene.h"
#include "PadLabels.h"
#include "Stage.h"
#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeExit.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"

void ASnowWalker::EnterDrill()
{
    InDrill=true;
    RoomLine=!Drill.StoryRoom ? &NightCast::Practice : Drill.Zone==Spillway::Intake ? &NightCast::Intake :
        Drill.Zone==Spillway::Gallery && Drill.Progress.Stage==Drainage::Cold ? &NightCast::Pump : nullptr;
    StartMachinery();
}

void ASnowWalker::StartMachinery()
{
    FocusX=1200; FocusY=680; Zoom=1;
    if (Ambience) Ambience->SetPaused(true);
    if (!PumpEffects.Num())
    {
        for (auto Name : {TEXT("Piston"),TEXT("Rush"),TEXT("Clank"),TEXT("Bruise"),TEXT("Chitter"),TEXT("Bloom")})
        {
            auto Path=FString::Printf(TEXT("/Game/Apartment/Surfaces/%s.%s"),Name,Name);
            PumpEffects.Add(LoadObject<USoundWave>(nullptr,*Path));
            if (!PumpEffects.Last()) UE_LOG(LogTemp,Fatal,TEXT("Missing sound %s"),Name);
        }
        Machinery=UGameplayStatics::SpawnSound2D(this,PumpEffects[0],.42f);
    }
    if (Machinery) Machinery->SetPaused(false);
}

#if !UE_BUILD_SHIPPING
// Exercise one or two seats through the menu, one missed lure and three catches.
// Only controller input changes. The game owns positions, timers and rewards.
static void CounterweightsExercise(ASnowWalker& W,APlayerController& PC,int Frame,int& Attempt)
{
    const auto& R=W.Drill;
    auto& P=W.Pads.One;
    auto& Q=W.Pads.Two;
    P={1};
    const bool Solo=FParse::Param(FCommandLine::Get(),TEXT("ScalesSolo"));
    Q=Solo ? SpillwayPad{} : SpillwayPad{2};
    const bool Keyboard=FParse::Param(FCommandLine::Get(),TEXT("Keyboard"));
    if (Frame==10) P.Pressed=P.Menu;
    if (Keyboard && (Frame==24 || Frame==25))
        PC.InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::Three,
            Frame==24 ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
    if (!Keyboard && Frame==24) P.Pressed=P.Left;
    if (!Solo && Frame==32) Q.Pressed=Q.Menu;
    if (Frame==36 && FParse::Param(FCommandLine::Get(),TEXT("ScalesHidden"))) P.Pressed=P.ToggleHUD;
    if (Frame==19) FScreenshotRequest::RequestScreenshot(TEXT("ScalesMenu"),false,true);
    if (Frame<40) return;
    if (Attempt==2 && !W.InDrill && W.Night.Drain==Drainage{})
    {
        UE_LOG(LogTemp,Display,TEXT("Counterweights test passed (%s, miss, three catches, exit)"),Solo ? TEXT("solo") : TEXT("pair"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (!W.InDrill || !R.Preview || W.Second==Solo || R.Defeated || Frame>2400 || (R.Clever && !Attempt) ||
        (R.Cleared && R.Clever!=3) || R.Hidden!=FParse::Param(FCommandLine::Get(),TEXT("ScalesHidden")) ||
        (R.Zone!=R.Scales && (R.Zone!=R.Confluence || R.Progress.Badges!=(1<<R.Scales))))
    {
        UE_LOG(LogTemp,Error,TEXT("Counterweights failed at frame %d room %d seal %d"),Frame,int(R.Zone),R.Seal);
        FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    if (R.Zone==R.Confluence) { P.Pressed=P.Y; Attempt=2; return; }
    if (FParse::Param(FCommandLine::Get(),TEXT("GalleryFilm")) && Frame%2==0)
        FScreenshotRequest::RequestScreenshot(TEXT("Counterweights"),false,true);
    if (!R.Seal && R.Rush==R.Returning) Attempt=1;
    if (Frame<66) return;
    for (bool Cat:{false,true})
    {
        if (Solo && Cat) continue;
        auto& Pad=Cat ? Q : P;
        const auto& Who=Cat ? R.Cat : R.Jack;
        bool Lead=Solo || Cat==(R.Seal==1);
        bool Bait=Attempt ? Lead : (Solo || Cat);
        auto Destination=Lead ? R.Mark() : Cat ? PumpRoom::Point{1240,576} : PumpRoom::Point{432,576};
        if (!Attempt && Bait) Destination={836,598};
        if (R.Cleared)
        {
            Destination=R.Arch;
            if ((Solo || Cat) && R.Available(Who.At,Cat)==R.Cross) Pad.Pressed=Pad.A;
        }
        auto V=PumpRoom::Unit(R.To(Who.At,Destination));
        if (R.Interval || R.Gap(Who.At,Destination)<15) V={};
        if (R.Rush==R.Aiming || R.Rush==R.Charging)
        {
            V={};
            if (R.Rush==R.Aiming && R.Mobs[0].Pulse<.62 && !Who.Rest && Bait)
            {
                V={R.Lane.Y,-R.Lane.X};
                Pad.Pressed=Pad.B;
            }
        }
        Pad.Horizontal=V.X;
        Pad.Vertical=V.Y;
    }
}
#endif

bool ASnowWalker::PumpTick(APlayerController& PC,double Dt,QuietNight::Input& Keys)
{
    // Check both exits and menu shortcuts. Keep the pump in the distance
    // among the mushrooms so the puffball is audible through a roll.
    auto InBeds=[&]{ return InDrill && Drill.Zone==Spillway::Nursery; };
    const bool WasInBeds=InBeds();
    ON_SCOPE_EXIT
    {
        if (Machinery && InBeds()!=WasInBeds) Machinery->AdjustVolume(.38f,InBeds() ? .36f : 1.f);
        // Freeze the jet or winch with the room's clock, including in the kit.
        if (IsValid(RoomAudio))
        {
            if (!InDrill || (!Drill.Spray && !Drill.Hoist))
            {
                RoomAudio->Stop();
                RoomAudio=nullptr;
            }
            else RoomAudio->SetPaused(Menu || Drill.Kit);
        }
    };
    auto Press=[&](FKey K){ return PC.WasInputKeyJustPressed(K); };
    if (Press(EKeys::Gamepad_Special_Right) || Press(EKeys::Gamepad_FaceButton_Right) ||
        Press(EKeys::Gamepad_LeftShoulder)) Pad=true;
    if (Press(EKeys::Tab) || Press(EKeys::SpaceBar) || Press(EKeys::Q)) Pad=false;
    const bool OnFloor=Night.Scene==QuietNight::Underworks;
    auto& Room=InRoom ? Practice : Night.Encounter;
#if !UE_BUILD_SHIPPING
    bool Toggle=Press(EKeys::Tab) || Press(EKeys::Gamepad_Special_Right);
    const bool Exercising=FParse::Param(FCommandLine::Get(),TEXT("DrillTest"));
    const bool Isolated=FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("SaveTest"));
    const bool ScalesTest=Isolated && FParse::Param(FCommandLine::Get(),TEXT("CounterweightsTest"));
    const bool Rehearse=ScalesTest || (Isolated && FParse::Param(FCommandLine::Get(),TEXT("GalleryTest")));
    if (Exercising) ++DrillStep;
    if (Rehearse)
    {
        ++GalleryStep;
        Dt=!ScalesTest && GalleryStep>110 && Drill.Zone!=Spillway::Gallery &&
            !FParse::Param(FCommandLine::Get(),TEXT("GalleryFilm")) ? .08 : 1./60;
    }
#else
    bool Toggle=false;
    constexpr bool Exercising=false, Rehearse=false;
    constexpr int DrillStep=0;
#endif
#if PLATFORM_MAC || PLATFORM_WINDOWS
    const auto Primary=Pads.One.Device;
    const bool HadPrimary=Primary!=0;
    if (Exercising || !FApp::IsUnattended()) Pads.Read(DrillStep);
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
    if (Rehearse && !ScalesTest && GalleryStep>=34 && GalleryStep<=71)
        Pads.Read(GalleryStep==71 ? 9 : GalleryStep==39 ? 30 : 20);
#endif
    if (Primary!=Pads.One.Device) Sprint=CatSprint=false;
    if (HadPrimary!=bool(Pads.One.Device) && (Menu || InDrill)) Pad=Pads.One.Device!=0;
#endif
#if !UE_BUILD_SHIPPING
    if (ScalesTest) CounterweightsExercise(*this,PC,GalleryStep,Journey);
    if (Exercising) DrillTest(PC);
#endif
    if (Second && !Pads.Two.Device) SetSecond(false);
    if (!Second) Pads.AssignSingle(false);
    const bool Focused=Exercising || Rehearse || FApp::HasFocus();
    const bool KeyboardPair=Focused && Pads.Single() && Press(EKeys::J);
    if (InDrill && KeyboardPair)
    {
        // The shortcut also works from a paused drill. Resume that room
        // instead of going through the fresh room selection below.
        bool Join=Menu || !Second;
        Pads.AssignSingle(Join);
        if (Join!=Second) SetSecond(Join);
    }
    if (Pads.One.Device || Pads.Two.Device)
    {
        using Button=SpillwayPad;
        const auto& P=Pads.One;
        Toggle=Focused && (Press(EKeys::Tab) || (P.Pressed & Button::Menu) || (Menu && InDrill && KeyboardPair));
        if (P.Pressed || P.Horizontal || P.Vertical) Pad=true;
        auto Down=[&](FKey K){ return double(PC.IsInputKeyDown(K)); };
        // Use the native unquantized sample throughout the chapter and Sump too.
        if (!Focused) return true;
        Keys.X=Down(EKeys::D)-Down(EKeys::A)+P.Horizontal;
        Keys.Y=Down(EKeys::S)-Down(EKeys::W)+P.Vertical;
        if (Menu || InDrill)
        {
            // A pad assigned to Duchess can still generate Unreal events for
            // player one. Rebuild Jack's input solely from his own devices.
            if (!P.Device) Pad=false;
            Keys={Keys.X,Keys.Y,
                Press(EKeys::E)||bool(P.Pressed&Button::A),Press(EKeys::F)||bool(P.Pressed&Button::X),
                Press(EKeys::R)||bool(P.Pressed&Button::Y),Press(EKeys::I)||bool(P.Pressed&Button::B)};
        }
    }
#if !UE_BUILD_SHIPPING
    if (Rehearse && !ScalesTest) GalleryTest(PC,Keys);
    const bool NightTest=OnFloor && !InRoom && !InDrill && FParse::Param(FCommandLine::Get(),TEXT("NightTest"));
    const bool Test=NightTest || FParse::Param(FCommandLine::Get(),TEXT("PumpTest"));
    const bool Film=Test && FParse::Param(FCommandLine::Get(),TEXT("DumpMovie"));
    if (Test)
    {
        if (!Film && !FParse::Param(FCommandLine::Get(),TEXT("RealTime"))) Dt=.08;
        TrialTime+=Dt;
        if (TrialTime>480 || (!NightTest && ((MenuStep<4 && TrialTime>5) || (MenuStep>=5 && WinTime>2))))
        {
            UE_LOG(LogTemp,Error,TEXT("Pump test timeout in wave %d"),Room.Wave);
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
    }
    if (Test && !NightTest)
    {
        // Drive the menu through the player controller. Check that the same
        // chapter frame comes back after a loss, a retry and a successful run.
        auto Key=[&](FKey K,bool Held) {
            PC.InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,
                Held ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
            ++MenuStep;
        };
        if (MenuStep>=5) WinTime+=Dt;
        switch (MenuStep)
        {
        case 0: if (TrialTime>.45) Key(EKeys::Tab,true); break;
        case 1:
            ChapterTime=Night.Time;
            Key(EKeys::Tab,false);
            break;
        case 2: if (Menu && TrialTime>1.2) Key(EKeys::Gamepad_FaceButton_Bottom,true); break;
        case 3: Key(EKeys::Gamepad_FaceButton_Bottom,false); break;
        case 4:
            if (Practice.State==PumpRoom::Won && (WinTime+=Dt)>1.5) Key(EKeys::Gamepad_Special_Right,true);
            break;
        case 5: Key(EKeys::Gamepad_Special_Right,false); break;
        case 6: if (Menu) Key(EKeys::F,true); break;
        case 7: Key(EKeys::F,false); break;
        case 8:
            if (!InRoom && !Menu && Night.Scene==QuietNight::Prologue && Night.Time==ChapterTime &&
                Night.Encounter.State==PumpRoom::Arrival && !Night.Encounter.Scrap && !Night.Registered)
                Key(EKeys::E,true);
            break;
        case 9: Key(EKeys::E,false); break;
        case 10:
            if (Night.Scene==QuietNight::Escape && Painted && PumpRoute.Retried &&
                Practice.Scrap==35 && Practice.Wave==PumpRoom::Waves)
            {
                UE_LOG(LogTemp,Display,TEXT("Pump test passed (six waves, 35 scrap, story untouched)"));
                FPlatformMisc::RequestExit(false);
            }
            break;
        }
    }
    const bool HasPad=Pads.One.Device || Pads.Two.Device;
    const bool Scales=Menu && (Press(EKeys::Three) || (HasPad ?
        bool(Pads.One.Pressed&SpillwayPad::Left) : Press(EKeys::Gamepad_LeftShoulder)));
    const bool Preview=Menu && (Scales || Press(EKeys::G) || (HasPad ?
        bool(Pads.One.Pressed&SpillwayPad::Right) : Press(EKeys::Gamepad_RightShoulder)));
    if (Toggle || Menu)
    {
        Sprint=CatSprint=false;
        if (Toggle) Menu=!Menu;
        else if (Preview || KeyboardPair || Keys.Alt || Keys.Use || Keys.Bag)
        {
            Menu=false;
            InDrill=Preview || Keys.Bag || KeyboardPair;
            Pads.AssignSingle(KeyboardPair);
            Second=KeyboardPair;
            if (KeyboardPair) Pad=false;
            if (Preview)
            {
                PreviewGear={};
                PreviewGear.SetEquipped(Equipment::Owner,true);
                Drainage Start;
                if (Scales) Start.Rooms=Spillway::Scales;
                Drill.Enter(true,Start,true);
            }
            else if (InDrill) Drill={};
            InRoom=Keys.Use && !InDrill;
            RoomLine=nullptr;
            if (InDrill) EnterDrill();
            else if (InRoom)
            {
                Practice=PumpRoom();
                RoomLine=&NightCast::Sump;
                StartMachinery();
            }
            else if (OnFloor)
            {
                FocusX=Night.Encounter.Jack.X; FocusY=Night.Encounter.Jack.Y-42; Zoom=1;
            }
            if (RoomLine && Speaking==RoomLine) Speaking=nullptr; // Fresh visit, even to the same room.
        }
        const bool Fighting=InRoom || InDrill || OnFloor || Night.Scene==QuietNight::Landing;
        if (Ambience) Ambience->SetPaused(Menu || Fighting);
        if (Disaster) Disaster->SetPaused(Menu || Fighting);
        if (Machinery) Machinery->SetPaused(Menu || !Fighting);
        if (Test && Menu && TrialTime>.9 && PumpShot<0 && !Film)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("PumpMenu"),false,true);
            PumpShot=0;
        }
        return true;
    }
#else
    if (Toggle && InDrill) Keys.Retry=true;
#endif
    const bool Native=Pads.One.Device || Pads.Two.Device;
    const bool Click=Native ? bool(Pads.One.Pressed&SpillwayPad::Sprint) : Press(EKeys::Gamepad_LeftThumbstick);
    const bool Trigger=Native ? bool(Pads.One.Pressed&SpillwayPad::Power) : Press(EKeys::Gamepad_RightTrigger);
    if (Keys.Retry || (!InDrill && !InRoom && !OnFloor && (Night.Talking() || Night.Screen!=QuietNight::Walk)))
        Sprint=CatSprint=false;
    else if (Click) Sprint=!Sprint;
    if (InDrill && Second && (Pads.Two.Pressed&SpillwayPad::Sprint)) CatSprint=!CatSprint;
    Keys.Sprint=Sprint || PC.IsInputKeyDown(EKeys::LeftShift) || PC.IsInputKeyDown(EKeys::RightShift);
    Keys.Power=Trigger || Press(EKeys::G);
    if (Click || Trigger) Pad=true;
    if (Press(EKeys::G) || Press(EKeys::LeftShift) || Press(EKeys::RightShift)) Pad=false;
    if (!InDrill && !InRoom && Night.Scene==QuietNight::Landing && Night.PassageBy!=QuietNight::Blocked
        && Night.Screen==QuietNight::Walk && !Night.ShowGain && !Night.Talking() && Keys.Use && !Keys.Retry)
    {
        Drill.Enter(Night.PassageBy==QuietNight::Scouted,Night.Drain);
        EnterDrill();
        return true;
    }
#if !UE_BUILD_SHIPPING
    if (FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("StrikeTest"))) StrikeTest(PC,Keys,Dt);
#endif
    if (InDrill)
    {
        if (Drill.StoryRoom && Keys.Retry)
        {
            SetSecond(false);
            InDrill=false;
            RoomLine=nullptr;
            if (Machinery) Machinery->SetPaused(!OnFloor && Night.Scene!=QuietNight::Landing);
            if (Ambience && !OnFloor && Night.Scene!=QuietNight::Landing) Ambience->SetPaused(false);
            Zoom=1;
            return true;
        }
        DrillTick(PC,Exercising ? 1./60 : Dt,Keys);
        return true;
    }

    if (!OnFloor && !InRoom) return false;
    PumpRoom::Input Input{Keys.X,Keys.Y,
        Keys.Alt || PC.IsInputKeyDown(EKeys::F) || PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Left),
        Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Right),Keys.Use,
        Press(EKeys::Q)||Press(EKeys::Gamepad_LeftShoulder),Keys.Retry,Keys.Power,Keys.Sprint};
#if !UE_BUILD_SHIPPING
    if (Test && (Input.X!=Expected.X || Input.Y!=Expected.Y || Input.Attack!=Expected.Attack ||
        Input.Dodge!=Expected.Dodge || Input.Use!=Expected.Use || Input.Heal!=Expected.Heal ||
        Input.Retry!=Expected.Retry))
    {
        UE_LOG(LogTemp,Error,TEXT("Pump input mismatch in wave %d at %.2f: %.2f %.2f %d%d%d%d%d"),
            Room.Wave,Room.Time,Input.X,Input.Y,int(Input.Attack),int(Input.Dodge),
            int(Input.Use),int(Input.Heal),int(Input.Retry));
        FPlatformMisc::RequestExitWithStatus(false,1);
        return true;
    }
#endif
    // Let the chapter consume a fresh victory press and autosave on that same tick.
    if (!InRoom && Night.LeavingFloor(Keys)) return false;
    const auto Was=Room;
    Room.Advance(Dt,Input);
    if (InRoom && (Input.Retry || Room.State!=PumpRoom::Playing)) RoomLine=nullptr;

    // Ease towards the player while leaving room for the approach from the far lane.
    double Follow=Input.Retry ? 1. : 1-exp(-5.8*Dt);
    FocusX+=(Room.Jack.X-FocusX)*Follow;
    FocusY+=(Room.Jack.Y-42-FocusY)*Follow;
    Zoom+=((Room.Alive()>=3 ? .89 : Room.Alive() ? .94 : 1.01)-Zoom)*(1-exp(-1.9*Dt));

    auto Sound=[&](USoundWave* Clip,float Volume,float Pitch=1){
        UGameplayStatics::PlaySound2D(this,Clip,Volume,Pitch);
    };
    if (Room.Dodge>Was.Dodge || Room.Strike>Was.Strike) Sound(PumpEffects[1],.48f,Room.Dodge>0 ? .76f : Room.Power ? .85f : 1.18f);
    if (Room.Hurt>Was.Hurt) Sound(PumpEffects[3],.95f);
    if (Room.Evade>0 && Was.Evade<=0) Sound(PumpEffects[1],.36f,1.6f);
    if (Room.Healing>Was.Healing) Sound(Effects[QuietNight::High],.6f);
    if (Room.Pickup>Was.Pickup) Sound(Effects[QuietNight::High],.52f,1.4f);
    if (Room.Lure>Was.Lure) Sound(Effects[QuietNight::Cry],.83f);
    if (Room.Wave>Was.Wave) Sound(PumpEffects[2],.88f,.57f);
    if (Room.State!=Was.State && (Room.State==PumpRoom::Won || Room.State==PumpRoom::Lost))
        Sound(Effects[Room.State==PumpRoom::Won ? QuietNight::Chord : QuietNight::Wrong],1);
    for (int J=0; J<int(Room.Enemies.size()); ++J)
    {
        const auto& E=Room.Enemies[J];
        const auto& Old=Was.Enemies[J];
        if (E.HP<Old.HP && E.Flash>0) Sound(PumpEffects[2],.51f,E.HP ? 1.f : .7f);
        if (E.Action==PumpRoom::Warn && Old.Action!=E.Action)
            Sound(PumpEffects[E.Type==PumpRoom::Cindermaw ? 4 : 5],.56f);
    }

#if !UE_BUILD_SHIPPING
    if (Test)
    {
        // Queue real controller events for the next tick. Alternate devices
        // by wave and use the eight keyboard directions on both.
        Expected=PumpRoute.Next(Room,Dt);
        auto Axis=[](double V){ return V>.38268 ? 1. : V<-.38268 ? -1. : 0.; };
        Expected.X=Axis(Expected.X);
        Expected.Y=Axis(Expected.Y);
        bool Stick=NightTest ? FParse::Param(FCommandLine::Get(),TEXT("NightPad")) : Room.Wave%2==0;
        auto Hold=[&](FKey K,bool Down){
            if (PC.IsInputKeyDown(K)!=Down)
                PC.InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,
                    Down ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
        };

        Hold(EKeys::W,!Stick && Expected.Y<0);
        Hold(EKeys::S,!Stick && Expected.Y>0);
        Hold(EKeys::A,!Stick && Expected.X<0);
        Hold(EKeys::D,!Stick && Expected.X>0);
        auto Tilt=[&](FKey K,float V){
            PC.InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,Stick ? V : 0.f,
                float(Dt),1,FPlatformTime::Cycles64()));
        };
        Tilt(EKeys::Gamepad_LeftX,Expected.X);
        Tilt(EKeys::Gamepad_LeftY,-Expected.Y);
        auto Action=[&](FKey Keyboard,FKey Button,bool Active){
            Hold(Keyboard,!Stick && Active);
            Hold(Button,Stick && Active);
        };
        Action(EKeys::R,EKeys::Gamepad_FaceButton_Top,Expected.Retry);
        Action(EKeys::F,EKeys::Gamepad_FaceButton_Left,Expected.Attack);
        Action(EKeys::SpaceBar,EKeys::Gamepad_FaceButton_Right,Expected.Dodge);
        Action(EKeys::Q,EKeys::Gamepad_LeftShoulder,Expected.Heal);
        if (NightTest && Room.State==PumpRoom::Won && (WinTime+=Dt)>1 && Done>1 && Painted &&
            PumpRoute.Retried && Night.Registered && Night.Companion==QuietNight::Contestant &&
            Night.Choice==(Route.Help ? QuietNight::Together : QuietNight::Alone) && Night.Gear.Equipped() && Room.IsStory() &&
            !Room.Scrap && !Room.Alive() && (Film || PumpShot==62))
            Expected.Use=true;
        Action(EKeys::E,EKeys::Gamepad_FaceButton_Bottom,Expected.Use);
        // Each capture fires the first time its moment happens, in any order.
        auto Shot=[&](int Id,const TCHAR* Name) {
            if (Film || (PumpShot>0 && ((PumpShot>>Id)&1))) return;
            PumpShot=FMath::Max(PumpShot,0)|(1<<Id);
            FScreenshotRequest::RequestScreenshot(Name,false,true);
        };
        if (NightTest)
        {
            if (Room.State==PumpRoom::Arrival) Shot(1,TEXT("NightUnderworks"));
            if (Room.State==PumpRoom::Lost) Shot(2,TEXT("NightDefeat"));
            if (Room.Lure>0) Shot(3,TEXT("NightAssist"));
            for (const auto& E:Room.Enemies)
                if (E.Action==PumpRoom::Warn) Shot(4,TEXT("NightWarning"));
            if (Room.State==PumpRoom::Won) Shot(5,TEXT("NightClear"));
            if (Room.State==PumpRoom::Playing && Room.Time>1 && FParse::Param(FCommandLine::Get(),TEXT("CombatQuit")))
            {
                UE_LOG(LogTemp,Display,TEXT("Quit during story combat"));
                FPlatformMisc::RequestExit(false);
            }
            return true;
        }
        if (Room.State!=Was.State || Input.Retry || Was.Wave!=Room.Wave)
            UE_LOG(LogTemp,Display,TEXT("Sump t=%.1f wave=%d hp=%d scrap=%d retry=%d state=%d"),
                Room.Time,Room.Wave,Room.Health,Room.Scrap,int(Input.Retry),int(Room.State));
        if (Room.Time>1.3) Shot(1,TEXT("PumpFirst"));
        if (Room.State==PumpRoom::Lost) Shot(2,TEXT("PumpLoss"));
        if (PumpRoute.Retried && Room.Run>0)
        {
            if (Room.Dodge>.10 && Room.Dodge<=.21) Shot(3,TEXT("PumpDodge"));
            if (!Room.Alive() && Room.Wave==1) Shot(4,TEXT("PumpChoice"));
            if (Room.Wave>=2 && Room.Lure>0) Shot(5,TEXT("PumpCat"));
            if (Room.Wave>=3 && Room.Impact>0 && Was.Impact<=0 && Room.Strike>0) Shot(6,TEXT("PumpAttack"));
            if (Room.Wave>=4 && Room.Hurt>.9) Shot(7,TEXT("PumpHit"));
            if (Room.Nearby()==3) Shot(8,TEXT("PumpReward"));
            if (Room.State==PumpRoom::Won) Shot(9,TEXT("PumpWin"));
            if (Room.Evade>0 && Was.Evade<=0) Shot(10,TEXT("PumpEvade"));
            if (Room.Wave>=2 && Room.Strike>Room.StrikeContact && Room.Strike<Room.StrikeTime-.05)
                Shot(11,TEXT("PumpWindup"));
        }
    }
#endif
    return true;
}

FVector3f ASnowHUD::Framing(const ASnowWalker& Walker,float Width,float Height)
{
    const float S=FMath::Min(Width/1672.f,Height/941.f);
    if (Walker.InDrill && !Walker.Menu)
    {
        const float K=S*float(Walker.Zoom);
        return {(Width-1672*S)/2+800*(S-K),(Height-941*S)/2+441*(S-K),K};
    }
    const float K=FMath::Max(S*float(Walker.Menu ? .77 : Walker.Zoom),FMath::Max(Width/2400.f,Height/1500.f));
    return {FMath::Clamp(Width*.5f-K*float(Walker.Menu ? 1200 : Walker.FocusX),Width-2400*K,0.f),
        FMath::Clamp(Height*.5f-K*float(Walker.Menu ? 600 : Walker.FocusY),Height-1500*K,0.f),K};
}

void ASnowHUD::DrawPump(const ASnowWalker& Walker)
{
    constexpr int ShadowStride=51*4;
    if (Art.Num()==19)
    {
        const FString File=FPaths::ProjectContentDir()/TEXT("Cast/Rescue/Fight.bin");
        if (!FFileHelper::LoadFileToArray(FightShadows,*File) || FightShadows.Num()!=384*ShadowStride)
            UE_LOG(LogTemp,Fatal,TEXT("Missing or invalid run poses"));
        LoadIllustration(TEXT("Fight"));
        LoadIllustration(TEXT("Sump"));
        LoadIllustration(TEXT("Works"),520);
        LoadIllustration(TEXT("Duchess"),824);
        LoadIllustration(TEXT("Voice"),144);
        LoadIllustration(TEXT("ThermalFight"));
        LoadIllustration(TEXT("Tumble"));
        LoadIllustration(TEXT("ThermalTumble"));
    }
    const auto& G=Walker.InRoom ? Walker.Practice : Walker.Night.Encounter;
    const bool Story=G.IsStory() && !Walker.Menu;
    const bool Menu=Walker.Menu, Pad=Walker.Pad, InRoom=Walker.InRoom;
    const double T=G.Time;
    const FLinearColor White=FLinearColor::White, Ink(.006,.005,.018,.96), Gold(1,.48,.11), Ice(.25,.94,1);
    const float Safe=FMath::Min(Canvas->SizeX/1672.f,Canvas->SizeY/941.f);
    const auto Framed=Framing(Walker,Canvas->SizeX,Canvas->SizeY);
    float S=Framed.Z, X0=Framed.X, Y0=Framed.Y;
    auto Tile=[&](int Index,float X,float Y,float W,float H,FLinearColor Color,
                  float U=0,float V=0,float DU=1,float DV=1,float Angle=0) {
        DrawTexture(Art[Index],X0+S*X,Y0+S*Y,S*W,S*H,U,V,DU,DV,Color,BLEND_Translucent,
            1,false,Angle,FVector2D(.5,.5));
    };
    auto Box=[&](float X,float Y,float W,float H,FLinearColor C) {
        DrawRect(C,X0+S*X,Y0+S*Y,S*W,S*H);
    };
    auto Soft=[&](float X,float Y,float W,float H,FLinearColor C) {
        Tile(4,X-W/2,Y-H/2,W,H,C);
    };
    auto Line=[&](float X,float Y,float X2,float Y2,float Width,FLinearColor C) {
        DrawLine(X0+S*X,Y0+S*Y,X0+S*X2,Y0+S*Y2,C,S*Width);
    };
    auto Piece=[&](int Id,float X,float Y,float W,float H,bool Mirror=false,
                   FLinearColor C=FLinearColor::White,float Angle=0) {
        // Keep the paws, base ring and chest registered at the bottom of each cutout.
        const float Bounds[][4]={{10,3,610,600},{659,3,586,614},{10,627,598,626},{638,704,605,450}};
        const float* B=Bounds[Id];
        Tile(21,X-W/2,Y-H,W,H,C,(B[0]+Mirror*B[2])/1254,B[1]/1254,
            (Mirror ? -1 : 1)*B[2]/1254,B[3]/1254,Angle);
    };
    Tile(20,0,0,2400,1500,White);
    for (int Side : {-1,1})
    {
        Soft(1200+Side*353,86,266,350,{1,.39,.03,float(.31+.06*sin(6*T+Side))});
        Soft(1200+Side*655,238,243,242,{.07,.91,1,float(.25+.05*sin(4*T))});
        for (int J=0;J<44;++J)
        {
            double Age=fmod(J*.173+T*.76,1.);
            Soft(1200+Side*(654+60*sin(J*331.)+Age*12),252-56*Age*(1-Age),6,10,
                {.64,1,1,float(1-Age)});
        }
    }
    const bool Clear=!G.Alive(), Last=G.Wave==G.Waves;
    auto DrawPumpBase=[&](int Id) {
        const auto [X,Y]=G.Pumps[Id];
        Soft(X+28,Y+20,409,268,{.002,.001,.015,.95});
        Soft(X,Y,340,212,{.005,.001,.016,1});
        auto Behind=[&](PumpRoom::Point A) {
            return A.Y<Y && A.Y>Y-198 && FMath::Abs(A.X-X)<167;
        };
        bool Hidden=Behind(G.Jack) || Behind(G.Cat);
        for (const auto& E:G.Enemies) Hidden|=E.HP && Behind(E.Pos);
        Piece(2,X,Y+83,271,261,false,{1,1,1,!Menu && Hidden ? .45f : 1.f});
        if (Clear && !Last && !Menu && !Story)
        {
            Soft(X,Y-121,228,159,{1,.45,.015,float(.58+.18*sin(5*T))});
            Soft(X,Y-121,35,25,White);
        }
        for (int J=0; J<9; ++J)
        {
            float Age=fmod(.32*T+J*.13,1.);
            Soft(X+93+16*sin(J+Age*4),Y-115-124*Age,24+78*Age,30+65*Age,
                 {.58,.88,1,.11f*(1-Age)});
        }
    };
    auto Chest=[&] {
        const auto [X,Y]=G.Chest;
        const bool Ready=Clear && Last;
        Soft(X,Y,241,76,{.008,.005,.018,1});
        if (Ready) Soft(X,Y-55,326,212,Gold);
        Piece(3,X,Y+15,144,106,false,Ready ? White : FLinearColor(.67,.7,.73));
        if (Ready)
        {
            Soft(X,Y-35,90,90,Gold);
            for (int J=0; J<20; ++J)
                Soft(X+60*sin(J*34.),Y-63-135*fmod(.5*T+J*.11,1.),12,17,White);
        }
    };
    if (!Menu)
    {
        // The early floor uses eight painted poses. Show the precise stick
        // bearing at Jack's feet so a dodge can be lined up between them.
        if (Pad && G.Moving && !G.Strike)
        {
            auto Tip=G.Offset(G.Jack,G.Heading,66);
            auto Heel=G.Offset(G.Jack,G.Heading,51);
            for (int Width:{8,4}) for (int Side:{-1,1})
            {
                auto Wing=G.Offset(Heel,{-G.Heading.Y,G.Heading.X},Side*12);
                Line(Wing.X,Wing.Y,Tip.X,Tip.Y,Width,Width==8 ? Ink : Gold);
            }
        }
#include "PumpActors.inl"
        const float K=S;
#include "StrikeFX.inl"
        Ready(1);
        Burst(G.Blow,1.8f);
        Gather();

        for (const auto& D:G.Loot)
        {
            if (!D.Active) continue;
            const auto [X,Y]=D.Pos;
            float H=Y-25+4*sin(T*4+X);
            Soft(X,Y,57,29,Shade);
            Soft(X,H,89,89,D.Tonic ? Ice : Gold);
            if (D.Tonic)
            {
                Box(X-14,H-4,28,9,White);
                Box(X-4,H-14,9,29,White);
            }
            else
            {
                Arc(X,H,14,0,2*PI,8,Ink);
                Arc(X,H,14,0,2*PI,5,Gold);
                Arc(X,H,14,PI,PI,3,White);
            }
        }

        // Sort every grounded sprite together. The cat crosses behind Jack
        // on the upper half of a pass, including when he is crouching.
        enum Layer { Pump, Cache, Player, Duchess, Creature, Blast };
        struct Item { double Feet; Layer Kind; int Id; };
        TArray<Item,TInlineAllocator<16>> Order;
        for (int J=0;J<3;++J) Order.Add(Item{G.Pumps[J].Y,Pump,J});
        if (!Story) Order.Add(Item{G.Chest.Y,Cache,0});
        Order.Add(Item{G.Cat.Y,Duchess,0});
        Order.Add(Item{G.Jack.Y,Player,0});
        for (int J=0;J<int(G.Enemies.size());++J)
            if (G.Enemies[J].HP || G.Enemies[J].Flash) Order.Add(Item{G.Enemies[J].Pos.Y,Creature,J});
        if (Staging) Order.Add(Item{G.Blow.At().Y,Blast,0});
        // Equal feet resolve by layer, then index, so a crowd never flickers.
        Order.Sort([](const Item& A,const Item& B){
            if (A.Feet!=B.Feet) return A.Feet<B.Feet;
            return A.Kind!=B.Kind ? A.Kind<B.Kind : A.Id<B.Id;
        });
        auto Stand=[&](PumpRoom::Point P) { if (Staging) Set->Ground({X0+float(P.X)*K,Y0+float(P.Y)*K}); };
        for (auto It:Order)
        {
            Fly(It.Feet);
            switch (It.Kind)
            {
                case Pump: Stand(G.Pumps[It.Id]); DrawPumpBase(It.Id); break;
                case Cache: Stand(G.Chest); Chest(); break;
                case Player: Stand(G.Jack); DrawJack(); break;
                case Duchess: Stand(G.Cat); DrawCat(); break;
                case Creature: Stand(G.Enemies[It.Id].Pos); DrawEnemy(G.Enemies[It.Id]); break;
                case Blast: Set->Release(); Billow(G.Blow); break;
            }
        }
        Fly(1e6);
        if (Staging) Set->Release();
    }
    else
    {
        for (int J=0;J<3;++J) DrawPumpBase(J);
        Chest();
    }

    Interface=true;
    S=Safe;
    X0=(Canvas->SizeX-1672*S)/2;
    Y0=(Canvas->SizeY-941*S)/2;
    auto Label=[&](FString Text,float Left,float Top,float Size,float Limit,FLinearColor C,bool Center=false){
        auto* Font=GEngine->GetLargeFont();
        float W,H;
        GetTextSize(Text,W,H,Font,1);
        float K=FMath::Min(Size/FMath::Max(H,1.f),Limit/FMath::Max(W,1.f));
        PadLabels::Draw(*this,Text,C,X0+S*(Left-(Center ? K*W/2 : 0)),Y0+S*Top,Font,K*S);
    };
    auto Veil=[&](float Alpha){ DrawRect({.002,.003,.011,Alpha},0,0,Canvas->SizeX,Canvas->SizeY); };
#include "PumpHUD.inl"
}
