#include "SnowScene.h"
#include "PadLabels.h"
#include "Stage.h"
#include "Components/AudioComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeExit.h"
#include "Sound/SoundWave.h"
#include "RHI.h"
#include "UnrealClient.h"

using FNight = QuietNight;
using FBeat = SnowRescue::Beat;
// Reception staging, measured on Reception.png: the clerk stands inside the curved counter.
static constexpr float ClerkX = 1050, ClerkFeet = 357, ClerkSize = 289, LampX = 900, LampY = 200;

ASnowWalker::ASnowWalker()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Stage")));
}

void ASnowWalker::BeginPlay()
{
    Super::BeginPlay();
    StepSound = LoadObject<USoundWave>(nullptr,TEXT("/Game/Apartment/Surfaces/SnowStep.SnowStep"));
    LandSound = LoadObject<USoundWave>(nullptr,TEXT("/Game/Apartment/Surfaces/SnowLand.SnowLand"));
    auto* Road = LoadObject<USoundWave>(nullptr,TEXT("/Game/Apartment/Surfaces/Street.Street"));
    if (!StepSound || !LandSound || !Road) UE_LOG(LogTemp,Fatal,TEXT("Missing courtyard audio"));
    Chapter = !FParse::Param(FCommandLine::Get(),TEXT("SnowTest")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("Rescue"));
    Ambience = UGameplayStatics::SpawnSound2D(this,Road,Chapter ? .08f : .3f);
    if (!Chapter) return;
    const auto* Args=FCommandLine::Get();
    FString Directory;
    if (FParse::Param(Args,TEXT("SaveTest")) || FParse::Param(Args,TEXT("ResumeTest")) ||
        FParse::Param(Args,TEXT("FreshTest")))
        Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SaveExercise"));
    else if (!GIsEditor && !FApp::IsUnattended() && !FParse::Param(Args,TEXT("NightTest")) &&
             !FParse::Param(Args,TEXT("PumpTest")) && !FParse::Param(Args,TEXT("DrillTest")) &&
             !FParse::Param(Args,TEXT("DumpMovie")))
        Directory=FString(FPlatformProcess::UserSettingsDir())/TEXT("Undercast/Saved/SaveGames");
    if (!Directory.IsEmpty())
    {
        // Use Unreal's stable user location even when launched from a new staged app.
        const auto Session=FGuid::NewGuid().ToString();
#if PLATFORM_WINDOWS
        Slot.Open(*Directory,TCHAR_TO_UTF8(*Session));
#else
        Slot.Open(TCHAR_TO_UTF8(*Directory),TCHAR_TO_UTF8(*Session));
#endif
    }
    Effects.Add(nullptr);
    for (auto Name : {TEXT("CatCall"),TEXT("Slide"),TEXT("TapLow"),TEXT("TapHigh"),
                      TEXT("Miss"),TEXT("Answer"),TEXT("CityFall")})
    {
        auto Path = FString::Printf(TEXT("/Game/Apartment/Surfaces/%s.%s"),Name,Name);
        Effects.Add(LoadObject<USoundWave>(nullptr,*Path));
        if (!Effects.Last()) UE_LOG(LogTemp,Fatal,TEXT("Missing sound %s"),Name);
    }
}

void ASnowWalker::UpdateVoice(double Dt)
{
    bool Pause=Menu || Night.Screen==FNight::Inventory || (InDrill && Drill.Kit);
    if (Pause!=VoicePaused && IsValid(SpeechAudio)) SpeechAudio->SetPaused(Pause);
    VoicePaused=Pause;
    if (Pause) return;

    // Dialogue waits for Next. Room introductions run over gameplay, and
    // expire with the clip even during silent automated playthroughs.
    if (InDrill && !Drill.Preview && !Drill.Time && RoomLine==&NightCast::Intake)
        RoomLine=&NightCast::Gifts;
    if (RoomLine && Speaking==RoomLine && (CaptionTime-=Dt)<=0)
    {
        if (RoomLine==&NightCast::Bailiff && Drill.Hearing) RoomLine=&NightCast::Cistern;
        else if (RoomLine==&NightCast::Gifts && Drill.Zone==Spillway::Intake) RoomLine=&NightCast::Intake;
        else RoomLine=nullptr;
    }
    const CastLine* Next=InRoom || InDrill ? RoomLine :
        Night.Dialogue(Story);
    if (Next==Speaking) return;
    if (IsValid(SpeechAudio)) SpeechAudio->Stop();
    SpeechAudio=nullptr;
    Speaking=Next;
    if (!Speaking) return;

    FString Name=UTF8_TO_TCHAR(Speaking->Clip);
    auto Path=FString::Printf(TEXT("/Game/Apartment/Surfaces/%s.%s"),*Name,*Name);
    auto* Clip=LoadObject<USoundWave>(nullptr,*Path);
    if (!Clip)
    {
        UE_LOG(LogTemp,Warning,TEXT("Missing voice %s"),*Name);
        CaptionTime=4;
        return;
    }
    CaptionTime=Clip->GetDuration()+.25;
    SpeechAudio=UGameplayStatics::SpawnSound2D(this,Clip);
}

void ASnowWalker::Tick(float Delta)
{
    Super::Tick(Delta);
    auto* PC = Cast<APlayerController>(Controller);
    if (!PC) return;
    const double Dt = FMath::Min(Delta,.08f);
    auto Press = [PC](FKey K){ return PC->WasInputKeyJustPressed(K); };
    auto Down = [PC](FKey K){ return double(PC->IsInputKeyDown(K)); };
    SpillwayPad Stick;
    Stick.Horizontal=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    Stick.Vertical=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
    Stick.FilterStick();
    double SX=Stick.Horizontal, SY=Stick.Vertical;
    if (SX || SY || Press(EKeys::Gamepad_FaceButton_Right) || Press(EKeys::Gamepad_FaceButton_Top) ||
        Press(EKeys::Gamepad_FaceButton_Bottom) || Press(EKeys::Gamepad_FaceButton_Left)) Pad = true;
    if (Press(EKeys::I) || Press(EKeys::R) || Down(EKeys::W) || Down(EKeys::S) ||
        Down(EKeys::A) || Down(EKeys::D) || Press(EKeys::E) || Press(EKeys::F)) Pad = false;
    if (Press(EKeys::Escape)) FPlatformMisc::RequestExit(false);
    FNight::Input I{Down(EKeys::D)-Down(EKeys::A)+SX, Down(EKeys::S)-Down(EKeys::W)-SY,
        Press(EKeys::E)||Press(EKeys::Gamepad_FaceButton_Bottom),
        Press(EKeys::F)||Press(EKeys::Gamepad_FaceButton_Left),
        Press(EKeys::R)||Press(EKeys::Gamepad_FaceButton_Top),
        Press(EKeys::I)||Press(EKeys::Gamepad_FaceButton_Right)};
    const bool Manual=Press(EKeys::F5) || Press(EKeys::Gamepad_LeftShoulder);
    if (Manual) Pad=Press(EKeys::Gamepad_LeftShoulder);
    ON_SCOPE_EXIT { if (Chapter) UpdateVoice(Dt); };
    const bool Paused=Night.Screen==FNight::Inventory;
    if (Chapter && !Paused && PumpTick(*PC,Dt,I)) return;
    const auto Before = Story;
    auto Previous = Night.Scene;
    if (Chapter)
    {
        double StepTime=Dt;
#if !UE_BUILD_SHIPPING
        auto LogProgress=[&](){
            const auto XP=Night.Progress();
            UE_LOG(LogTemp,Display,TEXT("Story progress Jack %d level %d next %d Duchess %d level %d next %d"),
                XP.Jack.Total(),XP.Jack.Level(),XP.Jack.Next(),XP.Duchess.Total(),XP.Duchess.Level(),XP.Duchess.Next());
        };
        const bool Fresh=FParse::Param(FCommandLine::Get(),TEXT("FreshTest"));
        const bool Maintenance=FParse::Param(FCommandLine::Get(),TEXT("MaintenanceRoute"));
        const bool Mechanical=FParse::Param(FCommandLine::Get(),TEXT("Mechanical"));
        const auto ExpectedRoute=Mechanical ? FNight::Bypassed : FNight::Scouted;
        const bool JacketOn=Night.Gear.Equipped() && Night.Gear.Constitution()==14;
        const bool RewardChecked=Mechanical ? Night.Gear.Decision()==Equipment::Offer::Declined && JacketOn :
            Night.Gear.Equipped(Equipment::Coat::Oilskin) && Night.Gear.Constitution()==16;
        if (Fresh || FParse::Param(FCommandLine::Get(),TEXT("ResumeTest")))
        {
            // Boot a second process and drive the actual title bindings. A
            // leaked resume press at the finished desk would enter combat.
            const bool TestPad=FParse::Param(FCommandLine::Get(),TEXT("NightPad"));
            const FKey Key=Fresh ? (TestPad ? EKeys::Gamepad_FaceButton_Left : EKeys::F)
                                 : (TestPad ? EKeys::Gamepad_FaceButton_Bottom : EKeys::E);
            ++Trial;
            if (Trial==5) FScreenshotRequest::RequestScreenshot(TEXT("SaveTitle"),false,true);
            if (Trial==10 || Trial==11 || (Fresh && (Trial==20 || Trial==21)))
                PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,
                    Trial%2 ? IE_Released : IE_Pressed,FPlatformTime::Cycles64()));
            if (Trial==16 && Fresh && Slot.ConfirmNew)
                FScreenshotRequest::RequestScreenshot(TEXT("SaveConfirm"),false,true);
            const bool Beyond=FParse::Param(FCommandLine::Get(),TEXT("GalleryResume"));
            if (Trial==15 && Beyond)
            {
                if (!Night.Achievement() || Night.Announcement())
                    FPlatformMisc::RequestExitWithStatus(false,1);
                FScreenshotRequest::RequestScreenshot(TEXT("NightGalleryResume"),false,true);
            }
            if (Beyond && (Trial==17 || Trial==18))
                PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,TestPad ? EKeys::Gamepad_FaceButton_Right : EKeys::I,
                    Trial==17 ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
            if (Trial==22 && Beyond) FScreenshotRequest::RequestScreenshot(TEXT("NightProgressResume"),false,true);
            if (Trial==26)
            {
                const bool Landing=FParse::Param(FCommandLine::Get(),TEXT("LandingResume"));
                const bool AtCheckpoint=Beyond ? Night.Scene==FNight::Landing && Night.PassageBy==ExpectedRoute &&
                    Paused && !Night.ShowGain &&
                    Night.Carry() && Night.Clear(Story.X,Story.Y) && !Night.Talking() && Night.Goal()==FNight::None
                    : Landing ? Night.Scene==FNight::Landing && Night.Clear(Story.X,Story.Y)
                    && !Night.Talking() && Night.HeardRequest==!Maintenance && Night.InspectedWheel==Maintenance
                                                : Night.Halted();
                const bool Passed=Slot.Status==ChapterSlot::State::Ready && Pad==TestPad &&
                    (Fresh ? Night.Scene==FNight::Escape && !Night.Registered && !Night.Gear.Equipped()
                           : AtCheckpoint && Night.Registered && Night.Companion==FNight::Contestant &&
                             Night.Choice==(Maintenance ? FNight::Alone : FNight::Together) && Night.Tester==!Maintenance &&
                             (Beyond ? RewardChecked : JacketOn));
                if (Passed)
                {
                    LogProgress();
                    UE_LOG(LogTemp,Display,TEXT("Save restart test passed (%s, %s)"),
                        Fresh ? TEXT("new game") : Beyond ? TEXT("gallery") : Landing ? TEXT("landing") : TEXT("desk"),TestPad ? TEXT("gamepad") : TEXT("keyboard"));
                    FPlatformMisc::RequestExit(false);
                }
                else FPlatformMisc::RequestExitWithStatus(false,1);
            }
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("NightTest")))
        {
            bool Film=FParse::Param(FCommandLine::Get(),TEXT("DumpMovie"));
            if (!Film && !FParse::Param(FCommandLine::Get(),TEXT("RealTime"))) StepTime=.08;
            const bool TestPad=FParse::Param(FCommandLine::Get(),TEXT("NightPad"));
            const auto Keys=I;
            Route.Help=!Maintenance;
            Route.Mechanical=Mechanical;
            I=Route.Next(Night,Story,StepTime);
            const bool Landing=Night.Scene==FNight::Landing;
            const bool Saving=FParse::Param(FCommandLine::Get(),TEXT("SaveTest"));
            const bool OneClue=Landing && !Night.Talking() && Night.HeardRequest!=Night.InspectedWheel;
            if (Night.Scene==FNight::Reception || Landing || Night.Scene==FNight::Underworks)
            {
                // Queue each action through the real binding for the next tick.
                auto Queue=[PC](FKey Key,bool Held){
                    if (PC->IsInputKeyDown(Key)!=Held)
                        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,
                            Held ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
                };
                Queue(TestPad ? EKeys::Gamepad_FaceButton_Bottom : EKeys::E,I.Use);
                Queue(TestPad ? EKeys::Gamepad_FaceButton_Left : EKeys::F,I.Alt);
                Queue(TestPad ? EKeys::Gamepad_FaceButton_Right : EKeys::I,I.Bag);
                if (Saving)
                {
                    const bool AtDesk=Night.Halted() && Route.Jacket==NightExercise::Finished;
                    Queue(TestPad ? EKeys::Gamepad_LeftShoulder : EKeys::F5,AtDesk || OneClue);
                }
                I.Use=Keys.Use;
                I.Alt=Keys.Alt;
                I.Bag=Keys.Bag;
            }
            const bool StopEarly=Saving && FParse::Param(FCommandLine::Get(),TEXT("ClueStop"));
            const bool Through=Landing && Night.PassageBy==ExpectedRoute && Night.Carry() && Night.Time>1;
            if (Pad==TestPad && Night.Registered && Night.Companion==FNight::Contestant &&
                (StopEarly ? OneClue && JacketOn && Slot.Message==ChapterSlot::Notice::Saved :
                    Through && RewardChecked && !Paused && (Film || LastShot==55)))
            {
                LogProgress();
                UE_LOG(LogTemp,Display,TEXT("Night test passed (%s, %s)"),
                    Pad ? TEXT("gamepad") : TEXT("keyboard"),StopEarly ? TEXT("first clue") : Mechanical ? TEXT("brake bypass") : TEXT("scout release"));
                FPlatformMisc::RequestExit(false);
            }
            TrialTime+=StepTime;
            // Allow the uninterrupted public route to finish the scout and crossing.
            if (TrialTime>330)
            {
                UE_LOG(LogTemp,Error,TEXT("Night timeout in %d"),int(Night.Scene));
                FPlatformMisc::RequestExitWithStatus(false,1);
            }
            if (!Film && Night.Time>.63)
            {
                auto Shot=[&](int Id,const TCHAR* Name){
                    if (LastShot<Id) { LastShot=Id; FScreenshotRequest::RequestScreenshot(Name,false,true); }
                };
                switch (Night.Scene)
                {
                case FNight::Prologue: Shot(0,TEXT("NightSleep")); break;
                case FNight::Home:
                    if (!Night.Talking()) Shot(1,TEXT("NightHome"));
                    if (Night.Dressed) Shot(2,TEXT("NightCoat"));
                    break;
                case FNight::Stairs: if (Story.EntryFrame()>46) Shot(3,TEXT("NightStair")); break;
                case FNight::Tree:
                    if (Story.X>550) Shot(4,TEXT("NightTree"));
                    if (Story.Stage==FBeat::Safe && Story.Time>.8) Shot(5,TEXT("NightSafe"));
                    break;
                case FNight::Collapse:
                    if (Night.Time>1.4) Shot(6,TEXT("NightCity"));
                    if (Night.Time>5.48 && Night.Time<=5.56)
                        FScreenshotRequest::RequestScreenshot(TEXT("NightRail"),false,true);
                    if (Night.Time>7) Shot(7,TEXT("NightWave"));
                    if (Night.Time>12) Shot(8,TEXT("NightImpact"));
                    break;
                case FNight::Ash:
                    if (!Night.Talking()) Shot(9,TEXT("NightAsh"));
                    if (!Night.Found && Night.Still>.5) Shot(10,TEXT("NightBench"));
                    if (Night.Found && !Night.Reunion) Shot(11,TEXT("NightFound"));
                    if (Night.Choice==FNight::Searching && Night.Screen==FNight::Walk)
                    {
                        // The route from the gate to the pipe crosses the trunk and the low branch.
                        if (TreeShot==0 && Story.X<1255)
                        {
                            FScreenshotRequest::RequestScreenshot(TEXT("NightFork"),false,true);
                            ++TreeShot;
                        }
                        if (TreeShot==1 && Story.X<1000)
                        {
                            FScreenshotRequest::RequestScreenshot(TEXT("NightBough"),false,true);
                            ++TreeShot;
                        }
                    }
                    if (Night.Screen==FNight::Echo) Shot(14,TEXT("NightEcho"));
                    break;
                case FNight::Crossing:
                    if (Story.X>360) Shot(12,TEXT("NightStreet"));
                    if (Night.Talking()) Shot(13,TEXT("NightTalk"));
                    break;
                case FNight::Station:
                    if (Story.X>665) Shot(15,TEXT("NightLift"));
                    if (!LiftShot && Night.Powered && !Night.Talking() && Night.Screen==FNight::Walk)
                    {
                        FScreenshotRequest::RequestScreenshot(TEXT("NightLiftReady"),false,true);
                        LiftShot=true;
                    }
                    break;
                case FNight::End: if (Night.Time>3) Shot(16,TEXT("NightEnd")); break;
                case FNight::Landing:
                {
                    if (OneClue && LastShot<31) Shot(31,TEXT("NightClueResume"));
                    else Shot(31,TEXT("NightLanding"));
                    if (Paused)
                    {
                        if (Night.Viewing==FNight::Page::Progress) Shot(51,TEXT("NightProgress"));
                        else if (Night.Gear.Decision()==Equipment::Offer::Pending) Shot(52,TEXT("NightOffer"));
                        else if (RewardChecked) Shot(54,Mechanical ? TEXT("NightDeclined") : TEXT("NightEquippedOilskin"));
                        else Shot(53,TEXT("NightStored"));
                    }
                    else if (RewardChecked) Shot(55,TEXT("NightOutfit"));
                    else if (Night.PassageBy!=FNight::Blocked)
                    {
                        if (LastShot<50 && !Night.Announcement())
                            FPlatformMisc::RequestExitWithStatus(false,1);
                        Shot(50,TEXT("NightGallery"));
                    }
                    else if (Night.Raising())
                    {
                        if (Night.Talking()) Shot(48,TEXT("NightOpen"));
                        else if (Story.Y<390) Shot(49,TEXT("NightCross"));
                        else if (Night.PuzzleTime>.68) Shot(47,TEXT("NightRising"));
                    }
                    else if (Night.Screen==FNight::ChoosePassage && !Night.Talking()) Shot(41,TEXT("NightChoose"));
                    else if (Night.Screen==FNight::Scouting && Night.PuzzleTime>.6) Shot(42,TEXT("NightScout"));
                    else if (Night.Screen==FNight::Returning)
                    {
                        if (Night.Talking()) Shot(43,TEXT("NightRing"));
                        else if (Night.PuzzleTime<.55) Shot(44,TEXT("NightReturn"));
                    }
                    else if (Night.Screen==FNight::PullRing) Shot(45,TEXT("NightChain"));
                    else if (Night.Screen==FNight::Wind)
                    {
                        if (Night.Talking()) Shot(43,TEXT("NightWinch"));
                        else Shot(45,TEXT("NightWind"));
                    }
                    else if (Night.Screen==FNight::Release) Shot(46,TEXT("NightBrake"));
                    const auto Here=Night.Nearby(Story);
                    const int Base=Night.HeardRequest && Night.InspectedWheel ? 36 : 32;
                    if (Night.Talking())
                    {
                        const auto Who=Night.Speech.front().Who;
                        if (Here==FNight::Resident)
                        {
                            if (Night.Speech.size()==3) Shot(Base+1,TEXT("NightRequest"));
                            if (Who==FNight::Jack) Shot(Base+2,TEXT("NightQuestion"));
                            if (Night.Speech.size()==1) Shot(Base+3,TEXT("NightBuckets"));
                        }
                        if (Here==FNight::Waterwheel)
                        {
                            if (Who==FNight::Duchess) Shot(Base+1,TEXT("NightStillWheel"));
                            if (Night.Speech.size()==1) Shot(Base+2,TEXT("NightBearing"));
                        }
                    }
                    else if (Here==FNight::Passage && Night.Goal()==Here) Shot(40,TEXT("NightGrate"));
                    else if (!GrateShot && Night.Screen==FNight::Walk && Night.Goal()==FNight::Passage)
                    {
                        FScreenshotRequest::RequestScreenshot(TEXT("NightGrateTrail"),false,true);
                        GrateShot=true;
                    }
                    else if (Here==Night.Goal() && Here==FNight::Resident) Shot(OneClue?36:32,TEXT("NightBridge"));
                    else if (Here==Night.Goal() && Here==FNight::Waterwheel) Shot(OneClue?36:32,TEXT("NightInspect"));
                    break;
                }
                case FNight::Reception:
                    Shot(17,TEXT("NightReception"));
                    if (!Night.Talking() && !Night.Scanning && Night.Nearby(Story)==FNight::Desk) Shot(18,TEXT("NightDesk"));
                    if (Night.Talking() && Night.Speech.size()==4 && Night.Scanning) Shot(19,TEXT("NightClerk"));
                    if (Night.Scanning && Night.Scan>1.6) Shot(20,TEXT("NightScan"));
                    if (Night.Companion==FNight::Property) Shot(21,TEXT("NightProperty"));
                    if (Night.Companion==FNight::Contestant && Night.Talking())
                    {
                        auto Who=Night.Speech.front().Who;
                        if (LastShot==21 && Who==FNight::Duchess) Shot(22,TEXT("NightDuchess"));
                        if (LastShot==22 && Who==FNight::Jack) Shot(23,TEXT("NightReaction"));
                        if (LastShot==23 && Who==FNight::Service) Shot(24,TEXT("NightIndependent"));
                    }
                    if (LastShot==24 && Night.Halted()) Shot(25,TEXT("NightRegistered"));
                    if (LastShot==25 && Paused && !Night.Gear.Equipped()) Shot(26,TEXT("NightInventory"));
                    if (LastShot==26 && Paused && Night.Gear.Equipped()) Shot(27,TEXT("NightEquipped"));
                    if (LastShot==27 && Paused && !Night.Gear.Equipped()) Shot(28,TEXT("NightRemoved"));
                    if (LastShot==28 && Paused && Night.Gear.Equipped()) Shot(29,TEXT("NightReequipped"));
                    if (LastShot==29 && !Paused && Night.Gear.Equipped()) Shot(30,TEXT("NightResumed"));
                    break;
                default: break;
                }
            }
            if (Route.Jacket==NightExercise::Finished && Route.StayedPaused && Night.Halted() &&
                !Paused && Night.Gear.Equipped() && Night.Time>Route.PausedAt && (Film || LastShot==30) &&
                Pad==TestPad) Done+=StepTime;
        }
#endif
        Slot.Advance(Night,Story,StepTime,I);
        Slot.Save(Night,Manual);
        if (Manual && Slot.Message==ChapterSlot::Notice::Saved && ChapterCheckpoint::Safe(Night))
        {
            SavedFor=2;
#if !UE_BUILD_SHIPPING
            if (FParse::Param(FCommandLine::Get(),TEXT("SaveTest")) && Night.Halted() && Night.Gear.Equipped())
                UE_LOG(LogTemp,Display,TEXT("Manual save test passed"));
            if (FParse::Param(FCommandLine::Get(),TEXT("SaveTest")) && Night.Scene==FNight::Landing)
                UE_LOG(LogTemp,Display,TEXT("Landing manual save test passed"));
#endif
        }
        else SavedFor=FMath::Max(0.,SavedFor-Dt);
        const bool InBag=Night.Screen==FNight::Inventory;
        if (Paused!=InBag)
        {
            if (Night.Scene==FNight::Landing)
            {
                if (Machinery) Machinery->SetPaused(InBag);
            }
            else if (Ambience) Ambience->SetPaused(InBag);
        }
        if (Previous!=Night.Scene || (I.Retry && !Paused && !InBag))
        {
            if (Disaster) { Disaster->Stop(); Disaster=nullptr; }
            if (Ambience) Ambience->SetVolumeMultiplier(Night.Scene==FNight::Home ||
                Night.Scene==FNight::Prologue || Night.Scene==FNight::Collapse ||
                Night.Scene==FNight::Reception ? .08f : .32f);
        }
        if (Night.Sound==FNight::Impact) Disaster=UGameplayStatics::SpawnSound2D(this,Effects[Night.Sound]);
        else if (Night.Sound!=FNight::Silent) UGameplayStatics::PlaySound2D(this,Effects[Night.Sound],.68f);
        if (Night.Scene==FNight::Underworks || (Night.Scene==FNight::Landing && Previous==FNight::Prologue))
            StartMachinery();
        if (Paused || InBag) return;
    }
    else if (I.Retry) Story={};
    else Story.Advance(Dt,I.X,I.Y,I.Use,I.Alt);
    Clock += Dt;
    if (I.Retry || Previous!=Night.Scene) Tracks.Reset();
    else
    {
        if (Before.Stage == FBeat::Jump && Story.Stage == FBeat::Safe)
            UGameplayStatics::PlaySound2D(this,LandSound,.62f);
        if (Story.Opening && Story.EntryFrame()/8 > Before.EntryFrame()/8)
        {
            const int Contact = Story.EntryFrame()/8;
            UGameplayStatics::PlaySound2D(this,StepSound,Contact < 12 ? .32f : .42f,
                (Contact < 12 ? .87f : 1.f) + (Contact%2)*.08f);
        }
        int Step = int(Story.Distance/76);
        if (Step > int(Before.Distance/76))
        {
            double A = Story.Facing*PI/4, Side = Step%2 ? 12. : -12.;
            if (Tracks.Num() == 26) Tracks.RemoveAt(0);
            Tracks.Emplace(Story.X-Side*sin(A),Story.Y+Story.Depth*Side*cos(A),Story.Facing*45.);
            UGameplayStatics::PlaySound2D(this,StepSound,.42f,Step%2 ? 1.08f : .92f);
        }
    }
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("SnowTest"))) Exercise(*PC);
#endif
}

#if !UE_BUILD_SHIPPING
void ASnowWalker::Exercise(APlayerController& PC)
{
    if (Clock > 25)
    {
        UE_LOG(LogTemp,Error,TEXT("Snow test timed out at %d"),Trial);
        FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    auto Key = [&PC](FKey K,bool Held){
        PC.InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,Held ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
    };
    auto Shot = [](const TCHAR* Name) {
        if (!FParse::Param(FCommandLine::Get(),TEXT("DumpMovie")))
            FScreenshotRequest::RequestScreenshot(Name,false,true);
    };
    double T = Clock-Since;
    switch (Trial)
    {
    case -3:
        if (Story.Time < .31) return;
        Shot(TEXT("Sill")); break;
    case -2:
        if (Story.Time < 1.13) return;
        Shot(TEXT("EscapeLeap")); break;
    case -1:
        if (Story.EntryFrame() < 64) return;
        Shot(TEXT("Stairs")); break;
    case 0:
        if (!Painted || Story.Opening || Story.Time < .55) return;
        Shot(TEXT("Arrival")); Key(EKeys::D,true); break;
    case 1:
        if (Story.X < 818) return;
        Key(EKeys::D,false); Key(EKeys::W,true); break;
    case 2:
        if (Story.Y > 552) return;
        Key(EKeys::W,false); break;
    case 3:
        if (!Story.Near() || T < 1.6) return;
        Shot(TEXT("OneSock")); Key(EKeys::E,true); break;
    case 4:
        if (Story.Stage != FBeat::Calling) return;
        Key(EKeys::E,false); break;
    case 5:
        if (Story.Stage != FBeat::Waiting || T < 2.35) return;
        Key(EKeys::E,true); break;
    case 6:
        if (Story.Stage != FBeat::Reaching || T < .6) return;
        Shot(TEXT("Reaching")); Key(EKeys::E,false); break;
    case 7:
        if (Story.Stage != FBeat::Jump || Story.Time < .29) return;
        Shot(TEXT("Leap")); break;
    case 8:
        if (Story.Stage != FBeat::Safe || Story.Time < 1.4) return;
        Shot(TEXT("Shoulder")); Key(EKeys::A,true); break;
    case 9:
        if (Story.X > 495 || Story.Stage != FBeat::Safe) return;
        Key(EKeys::A,false); Key(EKeys::S,true); break;
    case 10:
        if (Story.Y < 665 || Story.Stage != FBeat::Safe) return;
        Key(EKeys::S,false); break;
    case 11:
        if (T < .55) return;
        Shot(TEXT("CarryFront")); Key(EKeys::D,true); break;
    case 12:
        if (Story.X < 672 || Story.Stage != FBeat::Safe) return;
        Shot(TEXT("CarrySide")); Key(EKeys::D,false); Key(EKeys::R,true); break;
    case 13:
        if (Story.Stage != FBeat::Search || Story.Distance || Tracks.Num()) return;
        Key(EKeys::R,false);
        UE_LOG(LogTemp,Display,TEXT("Snow test passed"));
        FPlatformMisc::RequestExit(false); break;
    }
    Since = Clock;
    ++Trial;
}
#endif

// Each pose has 51 four-byte samples (X, Y, height, radius) from rescue-poses.py.
static constexpr int ShadowStride = 51 * 4;

void ASnowHUD::BeginPlay()
{
    Super::BeginPlay();
    const FString Folder = FPaths::ProjectContentDir()/TEXT("Cast/Rescue");
    if (!FFileHelper::LoadFileToArray(Shadows,*(Folder/TEXT("Shadows.bin"))) || Shadows.Num()!=176*ShadowStride)
        UE_LOG(LogTemp,Fatal,TEXT("Missing or invalid rescue shadow poses"));
    for (auto Name : {TEXT("Court"), TEXT("Jack"), TEXT("Duchess"), TEXT("Voice"), TEXT("Soft"), TEXT("Lines"), TEXT("Ride"),
                      TEXT("Sleep"), TEXT("Room"), TEXT("Hooks"), TEXT("Sky"), TEXT("Silence"), TEXT("Aftermath"),
                      TEXT("Crossing"), TEXT("Lift"), TEXT("Neighbors"), TEXT("Thermal"), TEXT("Overhead"), TEXT("Branch")})
        LoadIllustration(Name);
    Hall = Painting(TEXT("Reception"));
    Clerk = Painting(TEXT("Clerk"));
}

void ASnowHUD::LoadIllustration(const TCHAR* Name,int Size)
{
    Art.Add(Painting(Name,Size));
}

UTexture2D* ASnowHUD::Painting(const TCHAR* Name,int Size,const TCHAR* Coverage)
{
    const FString Folder = FPaths::ProjectContentDir()/TEXT("Cast/Rescue");
    const FString File = Folder/(FString(Name)+TEXT(".png"));
    FImage Image;
    if (!FImageUtils::LoadImage(*File,Image)) UE_LOG(LogTemp,Fatal,TEXT("Missing illustration %s"),Name);
    if (Coverage)
    {
        // Use the painting's own colors right through the translucent edges.
        FImage Mask;
        if (!FImageUtils::LoadImage(*(Folder/(FString(Coverage)+TEXT(".png"))),Mask) ||
            Mask.SizeX!=Image.SizeX || Mask.SizeY!=Image.SizeY || Mask.Format!=ERawImageFormat::G8)
            UE_LOG(LogTemp,Fatal,TEXT("Invalid coverage %s"),Coverage);
        Image.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        auto Pixels=Image.AsBGRA8();
        const auto Alpha=Mask.AsG8();
        for (int64 I=0; I<Pixels.Num(); ++I) Pixels[I].A=Alpha[I];
    }
    // Filter fine ink and whiskers before drawing the cat at 70–112 pixels.
    if (Size) FImageCore::ResizeImageInPlace(Image,Size,Size);
    else if (FString(Name) == TEXT("Duchess") || FString(Name) == TEXT("Ride")) FImageCore::ResizeImageInPlace(Image,288,288);
    else if (FString(Name) == TEXT("Voice")) FImageCore::ResizeImageInPlace(Image,640,640);
    auto* T = FImageUtils::CreateTexture2DFromImage(Image);
    if (!T) UE_LOG(LogTemp,Fatal,TEXT("Missing painted asset %s"),Name);
    return T;
}

// Independently compressed frames let the story clock skip straight to the
// next visible image. The directory holds little-endian offsets and a final end offset.
UTexture2D* ASnowHUD::CityImage(int Frame)
{
    if (Frame==CityIndex) return CityTexture;
    constexpr int Header=(FNight::CityFrames+1)*4;
    if (!CityData.Num())
    {
        FString File=FPaths::ProjectContentDir()/TEXT("Cast/Rescue/CityFall.bin");
        if (!FFileHelper::LoadFileToArray(CityData,*File) || CityData.Num()<=Header)
            UE_LOG(LogTemp,Fatal,TEXT("Missing collapse frames"));
    }
    auto Offset=[&](int Index) {
        uint32 Value;
        FMemory::Memcpy(&Value,CityData.GetData()+Index*4,4);
        return Value;
    };
    uint32 Start=Offset(Frame), End=Offset(Frame+1);
    constexpr int Width=1152, Height=648;
    auto Image=MakeShared<FImage,ESPMode::ThreadSafe>();
    if (Start>=End || End>uint32(CityData.Num()-Header) ||
        !FImageUtils::DecompressImage(CityData.GetData()+Header+Start,End-Start,*Image) ||
        Image->SizeX!=Width || Image->SizeY!=Height || Image->Format!=ERawImageFormat::BGRA8)
        UE_LOG(LogTemp,Fatal,TEXT("Invalid collapse frame %d"),Frame);
    if (!CityTexture)
    {
        CityTexture=FImageUtils::CreateTexture2DFromImage(*Image);
        if (!CityTexture) UE_LOG(LogTemp,Fatal,TEXT("Missing collapse texture"));
    }
    else
    {
        // The RHI keeps the source pixels until the upload completes.
        static const FUpdateTextureRegion2D Region(0,0,0,0,Width,Height);
        CityTexture->UpdateTextureRegions(0,1,&Region,Width*4,4,Image->RawData.GetData(),
            [Image](uint8*,const FUpdateTextureRegion2D*) {});
    }
    CityIndex=Frame;
    return CityTexture;
}

ASnowHUD::ASnowHUD()
{
    PrimaryActorTick.TickGroup=TG_PostPhysics;
}

void ASnowHUD::Tick(float Delta)
{
    Super::Tick(Delta);
    auto* P=Cast<ASnowWalker>(GetOwningPawn());
    auto* PC=GetOwningPlayerController();
    if (!P || !PC) return;
    const auto& G=P->Drill;
    FIntPoint Size=FIntPoint::ZeroValue;
    bool Fresh=false, Burning=false;
    if ((P->InDrill || P->InRoom || P->Night.Scene==FNight::Underworks) && !P->Menu)
    {
        if (!Set) Set=GetWorld()->SpawnActor<AStage>();
        static const TCHAR* Rooms[]={TEXT("RunIntake"),TEXT("RunNursery"),TEXT("RunScales"),TEXT("RunConfluence"),TEXT("GalleryCold")};
        const auto& Sump=P->InRoom ? P->Practice : P->Night.Encounter;
        Fresh=P->InDrill ? Set->Load(G.StoryRoom ? Rooms[G.Zone] : TEXT("Spillway")) : Set->Load(TEXT("Sump"),{2400,1500},50);
        Burning=P->InDrill ? G.Blow.Burning(G.Time) || G.LastBlow.Burning(G.Time) : Sump.Blow.Burning(Sump.Time);
        if (Fresh || Burning) PC->GetViewportSize(Size.X,Size.Y);
    }
    Staged=Size.X>0 && Size.Y>0;
    if (Set) Set->Show(*PC,Staged);
    if (!Staged) return;
    const TGuardValue<TObjectPtr<UCanvas>> Screen(Canvas,Set->Open(Size,Framing(*P,Size.X,Size.Y)));
    if (Fresh) for (int I=0; I<AStage::Flares; ++I) Set->Flare(I,FVector2f(Size)/2,50,FLinearColor::White,.001f,600);
    Staging=true;
    DrawHUD();
    Staging=false;
    Set->Close();
    Staged=Burning;
}

void ASnowHUD::DrawTexture(UTexture* Texture,float X,float Y,float W,float H,float U,float V,float DU,float DV,
                          FLinearColor Color,EBlendMode Mode,float Scale,bool ScalePosition,float Angle,FVector2D Pivot)
{
    if (!Shows()) return;
    Super::DrawTexture(Texture,X,Y,W,H,U,V,DU,DV,Color,Mode,Scale,ScalePosition,Angle,Pivot);
    if (Staging && Texture!=Art[4]) Set->Cut(Texture,{X,Y},{W,H},FVector4f(U,V,DU,DV),Angle);
}

void ASnowHUD::DrawHUD()
{
    if (!Staging) Super::DrawHUD();
    Interface=false;
    auto* P = Cast<ASnowWalker>(GetOwningPawn());
    if (!P || !Canvas || Art.Num() < 19 || !Hall || !Clerk) return;
    if (CityTexture && P->Night.CityFrame()<0)
    {
        CityTexture=nullptr;
        CityData.Empty();
        CityIndex=-1;
    }
    if (P->RoomLine && !P->Menu && !(P->InDrill && (P->Drill.Hidden || P->Drill.Kit)))
    {
        // Draw after the room, above the playfield and clear of both HUDs.
        if (P->InDrill) DrawDrill(*P); else DrawPump(*P);
        auto* Cue=P->RoomLine;
        FString Caption=FString::Printf(TEXT("%s    /    %s"),UTF8_TO_TCHAR(Cue->Role),UTF8_TO_TCHAR(Cue->Words));
        float Scale=FMath::Min(Canvas->SizeX/1672.f,Canvas->SizeY/941.f);
        auto* Font=GEngine->GetLargeFont();
        float W,H;
        GetTextSize(Caption,W,H,Font,1);
        float FontScale=Scale*FMath::Min(27.f/H,1200.f/W);
        float Left=(Canvas->SizeX-W*FontScale)/2, Top=(Canvas->SizeY-941*Scale)/2+146*Scale;
        DrawRect({.006,.006,.019,.90},Left-18*Scale,Top-8*Scale,W*FontScale+36*Scale,H*FontScale+16*Scale);
        DrawText(Caption,FLinearColor(1,.94,.79),Left,Top,Font,FontScale);
        return;
    }
    if (P->InDrill && !P->Menu) return DrawDrill(*P);
    if (!P->InDrill && DrillArt.Num()) DrillArt.Reset();
    if (P->Menu || P->InRoom || P->Night.Scene==FNight::Underworks)
    {
        DrawPump(*P);
        return;
    }
    const auto Buttons=PadLabels::Current();
    const TCHAR* ConfirmKey=P->Pad ? Buttons.A : TEXT("E");
    const TCHAR* OtherKey=P->Pad ? Buttons.X : TEXT("F");
    const TCHAR* RetryKey=P->Pad ? Buttons.Y : TEXT("R");
    const auto& R = P->Story;
    const double T = P->Clock;
    const auto Stage = R.Stage;
    const bool Calling = Stage == FBeat::Calling;
    const bool Jump = Stage == FBeat::Jump;
    const bool Reaching = Stage == FBeat::Reaching;
    const float S = FMath::Min(Canvas->SizeX/1672.f,Canvas->SizeY/941.f);
    const float X0 = (Canvas->SizeX-1672*S)*.5f, Y0 = (Canvas->SizeY-941*S)*.5f;
    const FLinearColor White = FLinearColor::White, Ink(.006,.005,.018,.96), Gold(1,.48,.11);
    auto Paint = [&](UTexture2D* Texture,float X,float Y,float W,float H,FLinearColor Color,
                     float U=0,float V=0,float DU=1,float DV=1,float Angle=0) {
        DrawTexture(Texture,X0+S*X,Y0+S*Y,S*W,S*H,U,V,DU,DV,Color,BLEND_Translucent,
            1,false,Angle,FVector2D(.5,.5));
    };
    auto Tile = [&](int Index,float X,float Y,float W,float H,FLinearColor Color,
                    float U=0,float V=0,float DU=1,float DV=1,float Angle=0) {
        Paint(Art[Index],X,Y,W,H,Color,U,V,DU,DV,Angle);
    };
    auto Box = [&](float X,float Y,float W,float H,FLinearColor C) {
        DrawRect(C,X0+S*X,Y0+S*Y,S*W,S*H);
    };
    auto Soft = [&](float X,float Y,float W,float H,FLinearColor C,float Angle=0) {
        Tile(4,X-W/2,Y-H/2,W,H,C,0,0,1,1,Angle);
    };
    auto Hint = [&](const FString& Label,float X,float Y) {
        auto* Font = GEngine->GetLargeFont();
        float W,H;
        GetTextSize(Label,W,H,Font,1);
        const float Scale = 29.f/FMath::Max(H,1.f);
        W *= Scale;
        Box(X-W/2-21,Y-24,W+42,48,Ink);
        Box(X-W/2-21,Y-24,3,48,Gold);
        PadLabels::Draw(*this,Label,White,X0+S*(X-W/2),Y0+S*(Y-15),Font,Scale*S);
    };

    const auto& N=P->Night;
    const auto Scene=N.Scene;
    const bool Chapter=P->Chapter;
    const bool Tree=!Chapter || Scene==FNight::Tree;
    const bool High=Chapter && (Scene==FNight::Home || Scene>=FNight::Tree);
    const bool Indoor=Chapter && Scene==FNight::Home;
    const bool Falling=Chapter && Scene==FNight::Collapse;
    const bool Landing=Chapter && Scene==FNight::Landing;
    const bool Office=Chapter && Scene==FNight::Reception;
    const bool Safe=Stage==FBeat::Safe || (Chapter && N.Carry());
    const bool Inside=Landing && N.PassageBy!=FNight::Blocked;
    const float Scale=N.Raising() ? .86f-.35f*SnowRescue::Ease((477-R.Y)/197) : High ? .86f : 1.f;
    const FLinearColor Ice(.25,.94,1);
    auto Label=[&](FString Text,float Left,float Top,float Size,float Limit,FLinearColor C,bool Center=false){
        auto* Font=GEngine->GetLargeFont();
        float W,H;
        GetTextSize(Text,W,H,Font,1);
        float K=FMath::Min(Size/FMath::Max(H,1.f),Limit/FMath::Max(W,1.f));
        PadLabels::Draw(*this,Text,C,X0+S*(Left-(Center ? K*W/2 : 0)),Y0+S*Top,Font,K*S);
    };
    auto Veil=[&](float Alpha){
        Box(0,0,1672,941,{.002,.003,.011,FMath::Clamp(Alpha,0.f,1.f)});
    };
    DrawRect(FLinearColor::Black,0,0,Canvas->SizeX,Canvas->SizeY);
    P->Painted=true;
    if (Chapter && Scene==FNight::Prologue)
    {
        Tile(7,0,0,1672,941,White);
        Soft(426,504,900,755,{.1,.32,1,float(.09+.04*sin(9*T)+.02*sin(22*T))});
        for (int I=0; I<80; ++I)
            Soft(1295+fmod(127*I+T*14,326.),6+fmod(49*I+T*(18+I%9),288.),5,5,{.82,.9,1,.8});
        Box(0,752,1672,189,{.006,.005,.018,.83});
        Box(78,794,4,102,Gold);
        Label(TEXT("UNDERCAST      /      02:17"),112,787,27,850,Gold);
        Label(TEXT("The Last Quiet Night"),108,821,64,950,White);
        using State=ChapterSlot::State;
        if (P->Slot.Status==State::Ready)
        {
            if (P->Slot.ConfirmNew)
            {
                Label(TEXT("Replace your save at the next checkpoint?"),1280,793,28,680,White,true);
                Hint(FString::Printf(TEXT("E / %s    Cancel         F / %s    Replace"),Buttons.A,Buttons.X),1280,870);
            }
            else Hint(FString::Printf(TEXT("E / %s    Resume         F / %s    New game"),Buttons.A,Buttons.X),1280,846);
        }
        else if (P->Slot.Status!=State::Disabled && !P->Slot.Writable())
        {
            Label(P->Slot.Status==State::Unsupported ? TEXT("Save needs another game version") :
                  P->Slot.Status==State::Damaged ? TEXT("Save damaged   /   File kept") :
                  TEXT("Cannot read save   /   Check access"),1280,793,28,680,White,true);
            Hint(FString::Printf(TEXT("E / %s    Play without saving"),Buttons.A),1280,870);
        }
        else Hint(FString::Printf(TEXT("%s    Wake up"),ConfirmKey),1450,846);
        return;
    }
    if (Falling && !N.ShowRuins())
    {
        Paint(CityImage(N.CityFrame()),0,0,1672,941,White);
        Hint(FString::Printf(TEXT("%s    Skip"),OtherKey),1530,867);
        return;
    }
    int Background=High ? 18 : 0;
    if (Indoor) Background=N.Dressed ? 9 : 8;
    if (Chapter && N.ShowRuins()) Background=12;
    if (Chapter && Scene==FNight::Crossing) Background=13;
    if (Chapter && (Scene==FNight::Station || Scene==FNight::End)) Background=14;
    if (Office || Landing) Background=-1;
    if (Landing && !Gallery) Gallery=Painting(TEXT("Gallery"));
    if (Inside)
    {
        Paint(Gallery,0,0,1672,941,White);
        for (float Lamp : {176.f,997.f,1540.f})
            Soft(Lamp,106,170,195,{1,.38,.04,float(.25+.045*sin(T*4+Lamp))});
    }
    else if (Landing)
    {
        if (!Quay) Quay=Painting(TEXT("Landing"));
        if (!PumpKeeper) PumpKeeper=Painting(TEXT("Keeper"));
        Paint(Quay,0,0,1672,941,White);
        // Water still pours over the stalled wheel. A hot bearing smokes at the hub.
        Soft(81,288,126,103,{1,.09,.006,float(.62+.1*sin(T*3))});
        Soft(79,288,38,28,{1,.42,.04,.95});
        for (int J=0; J<19; ++J)
        {
            const float Age=fmod(T*.46+J/19.,1.);
            const float Size=32+Age*76;
            Soft(84+Age*(41+19*sin(T*2+Age*6)),278-143*Age,Size,Size*1.3f,
                {.67,.63,.57,.39f*(1-Age)});
        }
        Soft(1370,486,106,33,{.01,.007,.026,.95});
        Soft(1374,496,96,54,{.012,.016,.034,.61});
        Paint(PumpKeeper,1310,304,120,180,White);
        // Lantern spill and drifting foam at the wheel and sluice.
        for (float Lamp : {1222.f,1468.f})
            Soft(Lamp,249,160,186,{1,.38,.04,float(.25+.045*sin(T*4+Lamp))});
        for (int J=0; J<54; ++J)
        {
            const double Age=fmod(J*.137+T*.73,1.);
            const float Fall=J%2 ? 882 : 396;
            const float Surface=J%2 ? 326 : 369;
            Soft(Fall+41*sin(J*47.)+Age*65,Surface+9*sin(31.*J)-53*Age*(1-Age),
                7+11*Age,6,{.56,1,1,float(.78*(1-Age))});
        }
        // A narrow pipe runs to the release. The red handwheel and pull
        // chain share the quay end of the same lifting mechanism.
        if (!Winch) Winch=Painting(TEXT("Works"),520);
        Soft(650,461,165,54,{.007,.012,.026,.96});
        Paint(Winch,592,338,120,126,White,10.f/1254,627.f/1254,598.f/1254,626.f/1254);
        if (N.Screen==FNight::Wind || N.Screen==FNight::Release)
            Soft(649,367,118,70,N.Screen==FNight::Wind ? FLinearColor(1,.35,.035,.67) : FLinearColor(.22,1,1,.67));
        Paint(Quay,961,278,31,163,White,750.f/1672,89.f/941,45.f/1672,181.f/941);
        for (int J=0; J<9; ++J)
            Paint(Quay,967,402+J*6,18,9,White,871.f/1672,220.f/941,20.f/1672,13.f/941);
        const bool FoundRing=N.Screen==FNight::Returning || N.Screen==FNight::PullRing;
        if (FoundRing)
        {
            const float RingX=N.Away() ? 916 : 976, RingY=N.Away() ? 228 : 453;
            Soft(RingX,RingY,95,95,{1,.32,.016,.69});
            for (int J=0;J<28;++J)
                Soft(RingX+11*cos(J*PI/14),RingY+11*sin(J*PI/14),7,7,Gold);
        }
        if (N.Raising())
        {
            const float Open=SnowRescue::Ease(N.PuzzleTime/FNight::RaiseSeconds);
            // Clip the rising bars to the stone arch. Reveal the gallery
            // through it and run out the deck over the canal.
            for (int J=0; J<108; ++J)
            {
                const float Half=J<62 ? sqrt(62*62-(62-J)*(62-J)) : 62;
                const float Lift=108*Open;
                if (J+Lift<108)
                    Paint(Quay,881-Half,170+J,2*Half,1.2,White,(881-Half)/1672,(170+J+Lift)/941,2*Half/1672,1.f/941);
                else
                    Paint(Gallery,881-Half,170+J,2*Half,1.2,White,(936-4*Half)/1672,(4*J+30.f)/941,8*Half/1672,4.f/941);
            }
            Soft(881,265,235,164,{1,.37,.04,.6f*Open});
            const float Length=163*Open;
            Paint(Quay,820,278,122,Length,White,1262.f/1672,244.f/941,119.f/1672,Length/941);
            for (float Edge : {812.f,937.f})
                Paint(Quay,Edge,278,13,Length,White,489.f/1672,0,19.f/1672,Length/941);
        }
    }
    else if (Office) Paint(Hall,0,0,1672,941,White);
    else Tile(Background,0,0,1672,941,White);
    if (Indoor) Soft(303,239,460,413,{.09,.26,1,float(.25+.09*sin(T*8))});
    if (Background==0 || Background==18)
        Soft(High ? 446 : 412,High ? 418 : 326,252,252,{1,.48,.09,float(.14+.035*sin(4*T))});
    if (Background==14)
    {
        float Open=Scene==FNight::End ? SnowRescue::Ease(N.Time/2.) : 0;
        Soft(1185,218,214+300*Open,375+275*Open,{.035,.95,1,float(.24+.06*sin(T*2)+.6*Open)});
        if (Open>0)
        {
            for (int I=0; I<144*Open; ++I)
            {
                float Offset=I-72*Open;
                float Base=273+Offset*.38;
                Box(1184+Offset,Base-119,2,119,{.01,.09,.12,.93});
                Box(1184+Offset,Base-5,2,5,Ice);
            }
            Soft(1184,256,228*Open,80,{0,.8,1,.82});
        }
    }
    auto People=[&](bool Front){
        if (Background!=13) return;
        for (int J=0; J<2; ++J)
        {
            float Feet=J ? 414 : 475;
            if ((Feet>R.Y)!=Front) continue;
            float X=J ? 1010 : 459;
            Soft(X,Feet,98,32,{.006,.004,.02,.88});
            Tile(15,X-86,Feet-158+sin(T*2+J),172,172,White,J*.5,0,.5,.5);
        }
    };
    People(false);
    if (Background==13) Soft(363,382,287,271,{1,.29,.02,float(.31+.09*sin(T*15))});
    for (const auto& Mark : P->Tracks)
    {
        if (Indoor || Office || Landing || Background==14) break;
        Soft(Mark.X+1,Mark.Y+3,36,16,{.92,.78,.68,.46},Mark.Z);
        Soft(Mark.X,Mark.Y,36,17,{.065,.038,.13,.72},Mark.Z);
    }
    if (Office)
    {
        // The circle fills as the scan holds. The clerk keeps stamping throughout.
        const float Fill=N.Registered ? 1.f : float(N.Scan/FNight::ScanSeconds);
        const float RX=FNight::RingX, RY=FNight::RingY, RR=FNight::RingRadius;
        if (N.Scanning || N.Registered) Soft(RX,RY,2.3f*RR,1.8f*RR,{.035,.95,1,float(.2+.06*sin(T*5))});
        for (int I=0; I<40; ++I)
        {
            const double A=I*PI/20-PI/2;
            const bool Lit=I<40*Fill;
            Soft(RX+RR*cos(A),RY+.766f*RR*sin(A),Lit ? 22 : 12,Lit ? 15 : 8,Lit ? Ice : FLinearColor(.55,.9,1,.3));
        }
        const int Stamp=fmod(T,1.7)>1.32;
        Paint(Clerk,ClerkX-ClerkSize/2,ClerkFeet-ClerkSize,ClerkSize,ClerkSize,White,Stamp*.5f,0,.5,.5);
        // Restore the counter over the clerk's legs along its sloped back edge.
        for (int U=1000; U<1120; U+=2)
        {
            const float V=262+.41f*(U-1000);
            Paint(Hall,U,V,2,370-V,White,U/1672.f,V/941,2/1672.f,(370-V)/941);
        }
    }
    // The opening is skippable. Keep the actual spawn on the playable snow.
    const auto Entry = R.Descent();
    const float X = R.Opening ? Entry.X : R.X;
    const float Y = R.Opening ? Entry.Y : R.Y;
    if (Tree && !R.Opening && R.Free() && !Safe && !R.CanCatch())
    {
        float GX = R.Branch()-66;
        for (int I=0; I<28; ++I)
        {
            double A = I*PI/14+.19*T;
            float MarkX=GX+62*cos(A), MarkY=554+(High ? 42 : 29)*sin(A);
            if (High)
            {
                Soft(MarkX,MarkY+2,28,22,{.025,.009,.045,.92});
                Soft(MarkX,MarkY,18,14,{1,.58,.09,1});
                Soft(MarkX,MarkY,10,9,{1,.93,.6,float(.82+.16*sin(T*3))});
            }
            else Soft(MarkX,MarkY,13,9,{1,.67,.19,float(.6+.22*sin(T*3))});
        }
    }
    // The atlas contains a full stride, a raised hand and two stages of crouch.
    int Cell = R.Moving ? 1+int(R.Distance*10/152)%10 : 0;
    if (Calling) Cell = R.Time < .14 || R.Time > 1.42 ? 14 : 15;
    if (Reaching) Cell = R.Time < .12 ? 0 : 11+FMath::Min(2,int((R.Time-.12)*6));
    if (Jump) Cell = R.Time < .27 ? 13 : (R.Time < .39 ? 12 : (R.Time < .49 ? 11 : 0));
    if (Falling || (Chapter && N.Reunion>.24)) Cell=15;
    float Breath = R.Opening || R.Moving || !R.Free() ? 0 : 1.4f*sin(2.6*T);
    const int Index = R.Opening ? Entry.Index : R.Facing*16+Cell;
    const uint8* PoseData = Shadows.GetData()+Index*ShadowStride;
    const bool Riding = (Safe && !N.Reunion) || (Jump && R.Time > .57);
    const bool Behind = R.Facing >= 3 && R.Facing <= 5;
    // The first sample of the second arm is the right shoulder. Attach the
    // chest there, letting the paws overlap the sleeve and the tail hang free.
    const uint8* Joint = PoseData+34*4;
    const float ShoulderX = X+Scale*1.28f*(Joint[0]-128);
    const float ShoulderY = Y+Scale*((High ? .98f : .558f)*(Joint[1]-128)-(High ? .823f : 1.152f)*Joint[2])-Breath;
    auto Carry = [&]() {
        const int View[] = {1,0,0,0,1,2,3,2};
        int V = View[R.Facing];
        bool Left = Behind;
        float Settle = Safe ? 4*FMath::Exp(-10*R.Time)*sin(19*R.Time) : 0;
        float Anchor = ShoulderX + (R.Facing == 4 ? 22 : R.Facing == 0 ? -4 : 0);
        float Rest = ShoulderY + (R.Facing == 0 ? 2 : -4) + Settle;
        Soft(ShoulderX,Rest+6,48,16,{.015,.008,.034,.74});
        Tile(6,Anchor-34*Scale,Rest-34*Scale,68*Scale,68*Scale,White,(V%2+int(Left))*.5f,V/2*.5f,Left ? -.5f : .5f,.5);
    };
    const bool BenchBehind=Chapter && N.BenchCatBehind(R.Y);
    using Coat=Equipment::Coat;
    using Offer=Equipment::Offer;
    using Page=FNight::Page;
    auto Oilskin=[&](float Left,float Top,float K,int Facing,int Frame){
        if (!OilskinWalk) OilskinWalk=Painting(TEXT("Oilskin"));
        Paint(OilskinWalk,Left,Top,256*K,320*K,White,Frame/16.f,Facing/24.f,1/16.f,1/24.f);
    };
    // At the desk Jack stands still. Both chapter sheets share the idle
    // pose. Row 224 falls between cuffs and clogs in all eight views.
    auto Contestant=[&](float Left,float Top,float K,int Facing) {
        const float Split=N.Gear.Equipped() ? 0.f : 224.f/320;
        if (Split) Tile(16,Left,Top,256*K,320*K*Split,White,0,Facing/24.f,1/16.f,Split/24);
        Tile(17,Left,Top+320*K*Split,256*K,320*K*(1-Split),White,
            0,(Facing+Split)/24,1/16.f,(1-Split)/24);
    };
    auto DrawJack = [&]() {
        if (N.Halted())
        {
            Contestant(X-128*Scale,Y-259*Scale-Breath,Scale,R.Facing);
            return;
        }
        if (Landing && N.Gear.Equipped(Coat::Oilskin))
        {
            Oilskin(X-128*Scale,Y-259*Scale-Breath,Scale,R.Row(),Cell);
            return;
        }
        if (Landing && !N.Gear.Equipped())
        {
            if (!ThermalWalk) ThermalWalk=Painting(TEXT("ThermalWalk"));
            Paint(ThermalWalk,X-128*Scale,Y-259*Scale-Breath,256*Scale,320*Scale,White,
                  Cell/16.f,R.Row()/24.f,1/16.f,1/24.f);
            return;
        }
        float Rows=High || Indoor ? 24.f : 11.f;
        int PoseRow=High || Indoor ? R.Row() : Index/16;
        int Sheet=Indoor && !N.Dressed ? 16 : High || Indoor ? 17 : 1;
        Tile(Sheet,X-128*Scale,Y-259*Scale-Breath,256*Scale,320*Scale,White,
             Index%16/16.f,PoseRow/Rows,1/16.f,1/Rows);
    };
    if (!R.Opening || R.Time >= R.Stairs)
    {
        // Project from the warm lamp. Broaden the penumbra with height and
        // keep the sole contact tight, including during the lifted foot phase.
        const float DX = X-(Landing ? 1345 : Background==14 ? 1184 : Office ? LampX : Indoor ? 523 :
            Background==12 ? 195 : 412);
        const float DY = Y-(Landing ? 249 : Background==14 ? 276 : Office ? LampY : Indoor ? 262 : 578);
        const float Range = FMath::Sqrt(DX*DX+4*DY*DY);
        const float CastScale = (High ? .61f : 1.45f)/FMath::Max(300.f,Range);
        if (High)
        {
            // Join the moving sole contacts to the longer projected shadow.
            Soft(X,Y+2,132,60,{.015,.008,.045,.68});
            for (int J=1; J<=4; ++J)
                Soft(X+DX*CastScale*J*17,Y+DY*CastScale*J*17,100,56,{.021,.012,.062,.32});
        }
        float Strength = FMath::Clamp(1.3f-Range/860.f,.23f,1.f);
        const bool OnStairs = Index >= 128 && Index < 144;
        if (!OnStairs) Soft(X,Y+2,123,33,{.032,.018,.08,.46});
        for (int I=0; I<ShadowStride; I+=4)
        {
            float H = int(PoseData[I+2])-(Index>=128 ? 32 : 0);
            if (OnStairs)
            {
                // Two individual treads receive the shoes at different elevations.
                if (I < 12 || (I >= 84 && I < 96))
                {
                    bool Planted = (I < 12) == (Index < 136);
                    float Weight = Planted ? .72f : .60f*FMath::Max(0.f,1.f-(Index%8)*.42f);
                    Soft(X+1.28f*(PoseData[I]-128),Y+.558f*(PoseData[I+1]-128)-1.152f*H,24,10,
                        {.018,.007,.052,Weight});
                }
                continue;
            }
            float D = 3.2f*PoseData[I+3]+H*.18f;
            float SX = X+Scale*1.28f*(PoseData[I]-128)+DX*CastScale*H;
            float SY = Y+Scale*(High ? .98f : .558f)*(PoseData[I+1]-128)+DY*CastScale*H;
            float Alpha = H==0 ? .68f : Strength*(.30f-.00115f*H);
            if (High && H>0) Alpha*=.69f;
            Soft(SX,SY,D,D*(High ? .68f : .46f),{.026,.015,.085,Alpha});
        }
        if (Riding && Behind) Carry();
        if (!BenchBehind) DrawJack();
    }

    if (R.Opening && X < 224 && R.Time >= R.Stairs)
    {
        // Restore the near balusters and sloped handrail from the painting
        // over the silhouette, leaving the gaps between the bars transparent.
        auto Rail = [&](float U, float V, float W, float H) {
            Tile(0,U,V,W,H,White,U/1672,V/941,W/1672,H/941);
        };
        for (int Post : {6,21,36,49,65,82,97,111,126,141,159})
        {
            float Width = Post==159 ? 9 : 4;
            Rail(Post-Width/2,232+1.6f*Post,Width,105);
        }
        for (int U=FMath::Max(0,int(X)-82); U<FMath::Min(160,int(X)+55); ++U)
            Rail(U,218+1.63f*U,1,18);
    }

    // A seated height of 56 pixels from paws to ears against about 220 for Jack.
    const double A = Jump ? FMath::Min(R.Time/.63,1.) : 0.;
    const float Perch = R.Branch();
    float CX = Perch, CY = High ? 280 : 281-(Perch-886)*.105f;
    int Pose = 0;
    if ((Calling && R.Time > .34) || (Reaching && R.Time > .37) || fmod(T,6.) > 5.44) Pose = 1;
    float Size = Pose ? 100 : 80;
    // Out of the open sash first, then settle and turn to watch the stairs.
    const bool Outward = R.Opening && R.Time < 1.48;
    bool Hidden=Chapter && Scene==FNight::Ash && !N.Found;
    if (Hidden || N.Reunion)
    {
        float Arc=N.Reunion ? 1-N.Reunion/FNight::LeapSeconds : 0;
        CX=FNight::BenchX+(ShoulderX-FNight::BenchX)*Arc;
        CY=FNight::BenchY+(ShoulderY-FNight::BenchY)*Arc-245*Arc*(1-Arc);
        Pose=Hidden ? 1 : 2;
        Size=Hidden ? 74 : 81;
        Soft(FNight::BenchX,FNight::BenchY,56,15,{.018,.007,.052,.8});
    }
    else if (Outward)
    {
        double Arc = FMath::Clamp((R.Time-.75)/.73,0.,1.);
        CX = 694 + (Perch-694)*Arc;
        CY = 99 + (CY-99)*Arc;
        Pose = R.Time < .49 ? 0 : (Arc == 0 ? 1 : 2);
        Size = Pose == 0 ? 80 : Pose == 1 ? 100 : 109;
        if (Pose == 2) CY -= 27+260*Arc*(1-Arc);
        else Soft(CX,CY,63,12,{.025,.01,.06,.8});
    }
    else if (Safe || Jump)
    {
        // The jump starts while the arm is still lifted. Aim at its resting
        // position, then follow the live shoulder once the paws touch.
        CX += (X+21-CX)*A;
        CY += ((High ? ShoulderY : Y-160)-CY)*A-82*A*(1-A);
        Pose = 2;
        Size = 102;
    }
    else if (!Indoor && !N.Away())
    {
        if (High) { Size*=.88; CX+=N.Fright ? 10*sin(12*T)*N.Fright : 0; }
        Soft(CX+9,CY-1,85,16,{.035,.017,.08,.55});
        Soft(CX-3,CY,49,9,{.025,.01,.06,.88});
        if (Calling)
        {
            double Hop = FMath::Clamp((R.Time-.55)/.92,0.,1.);
            CY -= 22*sin(PI*Hop);
        }
    }
    if (N.Away())
    {
        // Two bounds along the pipe. Reverse the same path on a recall,
        // including one made before the first landing.
        const float U=N.PuzzleTime/FNight::ScoutSeconds;
        const bool Back=N.Screen!=FNight::Scouting;
        const float Leg=U<.55f ? U/.55f : (U-.55f)/.45f;
        const float PawX=U<.55f ? ShoulderX+(976-ShoulderX)*Leg : 976-13*Leg;
        const float PawY=U<.55f ? ShoulderY+(399-ShoulderY)*Leg : 399-119*Leg;
        const float Arc=4*Leg*(1-Leg);
        const bool Left=U<.55f ? (ShoulderX>976)!=Back : !Back;
        const bool Perched=U>=.999f;
        Soft(PawX,PawY+2,67,19,{.006,.01,.029,.84f*(1-Arc)});
        Soft(PawX,PawY-22,112,103,{.08,.84,1,.35});
        if (Perched) Tile(2,PawX-42,PawY-56,84,84,White,.5,0,.5,.5);
        else Tile(2,PawX-48,PawY-47-Arc*(U<.55f ? 83 : 35),96,96,White,Left ? 0 : .5,.5,Left ? .5 : -.5,.5);
    }
    else if (Riding)
    {
        if (!Behind) Carry();
    }
    else if (!Indoor)
    {
        // Pivot on paws, then the chest in flight.
        const float PivotX[] = {.49f,.48f,.38f};
        const float PivotY[] = {.714f,.69f,.45f};
        float Anchor = Outward ? 1-PivotX[Pose] : PivotX[Pose];
        Tile(2,CX-Anchor*Size,CY-PivotY[Pose]*Size,Size,Size,White,
            (Pose%2+int(Outward))*.5f,Pose/2*.5f,Outward ? -.5f : .5f,.5);
    }

    if (BenchBehind) DrawJack();
    if (Chapter && N.BehindBranches(R.Y))
    {
        if (!Canopy) Canopy=Painting(TEXT("Aftermath"),0,TEXT("Canopy"));
        Paint(Canopy,0,0,1672,941,White);
    }
    People(true);
    int Flakes=Indoor || Office || Landing || Background==14 ? 0 : 155;
    for (int I=1; I<=Flakes; ++I)
    {
        float FX = fmod(I*733.+T*19+21*sin(I+T*.88)+50,1654.)+9;
        float FY = fmod(I*331.+T*(24+I%6*9),923.)+9;
        float D = I%7==0 ? 8 : 4;
        Soft(FX,FY,D,D,{.9,.94,1,.78});
    }
    if (X0 > 0)
    {
        Box(-X0/S,0,X0/S,941,FLinearColor::Black);
        Box(1672,0,X0/S,941,FLinearColor::Black);
    }
    if (Chapter && N.Fade>0) Veil(N.Fade/.38);
    if (Falling)
    {
        Veil(.6+.4*SnowRescue::Ease((N.Time-14.5)/1.8));
        if (N.Time<12) Box(0,0,1672,941,{.76,.93,1,float((12-N.Time)*1.48)});
        Hint(FString::Printf(TEXT("%s    Skip"),OtherKey),1530,867);
        return;
    }
    if (Chapter && Scene==FNight::Stairs)
    {
        Hint(P->Pad ? TEXT("Hold stick down    Descend") : TEXT("Hold S    Descend"),836,861);
        return;
    }
    if (Chapter && Scene==FNight::End)
    {
        if (N.Time>1.8)
        {
            Box(0,694,1672,247,Ink);
            Box(0,694,1672,2,Ice);
            Label(TEXT("THE THRESHOLD"),836,723,34,1200,Ice,true);
            Label(N.Choice==FNight::Together ? TEXT("The gate stays open. Behind you, three sets of footsteps.")
                : TEXT("The gates close behind you. Only the sound of her purring."),836,772,43,1510,White,true);
            Label(FString::Printf(TEXT("End of chapter     /     %s   Continue     /     %s   Play again"),ConfirmKey,RetryKey),836,860,27,1100,Gold,true);
        }
        return;
    }
    if (Chapter && P->Slot.Status!=ChapterSlot::State::Disabled && ChapterCheckpoint::Safe(N))
    {
        const TCHAR* SaveKey=P->Pad ? Buttons.LB : TEXT("F5");
        FString Save=FString::Printf(TEXT("%s   Save"),SaveKey);
        if (!P->Slot.Writable()) Save=TEXT("Saving disabled");
        else if (P->Slot.Message==ChapterSlot::Notice::Failed)
            Save=FString::Printf(TEXT("Save failed   /   %s   Retry"),SaveKey);
        else if (P->SavedFor>0 && P->Slot.Message==ChapterSlot::Notice::Saved) Save=TEXT("Saved");
        Hint(Save,1445,N.Halted() || N.Time>=5 ? 67 : 128);
    }
    if (N.Screen==FNight::Inventory && N.Viewing!=Page::Progress)
    {
        const bool Oil=N.Viewing==Page::Oilskin;
        const auto Item=Oil ? Coat::Oilskin : Coat::Jacket;
        const bool Worn=N.Gear.Equipped(Item);
        const bool Pending=Oil && N.Gear.Decision()==Offer::Pending;
        const TCHAR* Bag=P->Pad ? Buttons.B : TEXT("I");
        const TCHAR* Other=OtherKey;
        Veil(.63f);
        Box(272,161,1128,619,Ink);
        Box(272,161,1128,3,Ice);
        Label(Pending ? TEXT("PUMP KEEPER’S OFFER") : TEXT("INVENTORY"),328,200,32,560,Ice);
        Label(TEXT("PAUSED"),1268,202,26,150,Gold,true);
        Box(328,258,1016,1,{.14,.22,.28});
        Soft(515,462,428,455,{.03,.31,.43,.45});
        Soft(515,625,201,40,{.04,.69,.86,.53});
        if (Pending || N.Gear.Equipped(Coat::Oilskin)) Oilskin(515-128*1.85f,625-259*1.85f,1.85f,1,0);
        else Contestant(515-128*1.85f,625-259*1.85f,1.85f,1);
        Label(Oil ? TEXT("JACK    /    UNCOMMON") : TEXT("JACK    /    COMMON"),745,306,27,580,Ice);
        Label(Oil ? TEXT("Keeper’s oilskin") : TEXT("Winter jacket"),742,353,52,600,White);
        if (Pending)
            Label(TEXT("You opened the grate. Take this. It keeps the spray off."),745,425,26,599,Gold);
        else
            Label(Worn ? TEXT("EQUIPPED") : TEXT("IN INVENTORY"),745,424,27,580,Gold);
        Box(745,492,599,1,{.14,.22,.28});
        Label(TEXT("Constitution"),745,562,33,245,White);
        Label(TEXT("Now"),1060,520,24,120,White,true);
        Label(Worn ? TEXT("After removal") : TEXT("After equip"),1252,520,24,184,Ice,true);
        Label(FString::FromInt(N.Gear.Constitution()),1060,555,48,130,White,true);
        Label(FString::FromInt(N.Gear.Constitution(true,Item)),1252,555,48,130,Ice,true);
        Box(328,665,1016,1,{.14,.22,.28});
        Label(FString::Printf(TEXT("%s    %s"),ConfirmKey,
            Pending ? TEXT("Accept") : Worn ? TEXT("Remove") : TEXT("Equip")),328,702,31,300,Gold);
        if (Pending || N.Gear.Decision()==Offer::Accepted)
            Label(FString::Printf(TEXT("%s    %s"),Other,Pending ? TEXT("Decline") :
                Oil ? TEXT("Compare jacket") : TEXT("Compare oilskin")),702,702,31,395,White);
        Label(FString(Bag)+(Pending ? TEXT("    Later") : TEXT("    Close")),1252,702,31,184,White,true);
        return;
    }
    if (Landing && N.CanInspect())
    {
        const TCHAR* Bag=P->Pad ? Buttons.B : TEXT("I");
        const auto XP=N.Progress();
        const bool Scout=N.PassageBy==FNight::Scouted;
        if (N.Screen==FNight::Inventory)
        {
            Veil(.52f);
            Box(236,167,1200,607,Ink);
            Box(236,167,1200,3,Ice);
            Label(TEXT("CONTESTANT PROGRESS"),298,208,33,465,Ice);
            if (const char* Name=N.Achievement())
                Label(FString(TEXT("Achievement   /   "))+UTF8_TO_TCHAR(Name),812,211,26,403,Gold);
            Label(TEXT("PAUSED"),1308,211,26,150,Gold,true);
            auto Row=[&](float Top,bool Jack,const Progression::Record& Record){
                Box(296,Top,1080,1,{.14,.22,.28});
                if (Jack) Tile(3,268,Top+6,188,188,White);
                else Tile(2,268,Top+8,188,188,White,.5,0,-.5,.5);
                Label(Jack ? TEXT("Jack") : TEXT("Duchess"),482,Top+23,43,260,White);
                Label(FString::Printf(TEXT("LEVEL %d"),Record.Level()),779,Top+33,28,158,Ice);
                Label(FString::Printf(TEXT("%d XP    /    Next at %d XP"),Record.Total(),Record.Next()),
                    1002,Top+33,28,374,White);
                Box(482,Top+87,894,6,{.09,.12,.17});
                Box(482,Top+87,894.f*Record.Total()/Record.Next(),6,Ice);
                Label(FString::Printf(TEXT("%s   +%d XP"),Jack ? TEXT("Cleared the pump floor") :
                    TEXT("Drew the creatures away"),Record.Fight),482,Top+119,26,407,White);
                if (Record.Passage)
                {
                    const TCHAR* Task=Jack ? (Scout ? TEXT("Pulled the chain") : TEXT("Released the brake")) :
                        TEXT("Found the release ring");
                    Label(FString::Printf(TEXT("%s   +%d XP"),Task,Record.Passage),951,Top+119,26,425,Gold);
                }
            };
            Row(270,true,XP.Jack);
            Row(465,false,XP.Duchess);
            Box(296,660,1080,1,{.14,.22,.28});
            if (N.Drain.Rooms)
                Label(FString::Printf(TEXT("Underworks    %d / 5        Tideglass    %d        Guard bonus    +%d"),
                    N.Drain.Rooms+int(N.Drain.Stage==Drainage::Running),N.Drain.Shards(),N.Drain.Shards()),
                    298,665,23,794,Ice);
            if (N.Drain.Badges)
            {
                FString Honors;
                for (int J=0; J<5; ++J)
                    if (N.Drain.Badges&(1<<J))
                    {
                        if (!Honors.IsEmpty()) Honors+=TEXT("    /    ");
                        Honors+=UTF8_TO_TCHAR(Drainage::Honors[J]);
                    }
                Label(Honors,298,738,22,1070,Gold);
            }
            if (XP.Jack.Pump)
                Label(TEXT("Lower houses drained    +40 XP each"),298,698,29,665,Gold);
            else if (XP.Jack.GainedLevel() || XP.Duchess.GainedLevel())
                Label(FString::Printf(TEXT("%s reached level %d in the service passage."),
                    XP.Jack.GainedLevel() ? TEXT("Jack") : TEXT("Duchess"),
                    XP.Jack.GainedLevel() ? XP.Jack.Level() : XP.Duchess.Level()),298,698,29,665,Gold);
            if (Inside)
                Label(FString::Printf(TEXT("%s    %s"),OtherKey,
                    N.Gear.Decision()==Offer::Pending ? TEXT("View offer") : TEXT("Equipment")),1090,698,29,205,Ice,true);
            Label(FString(Bag)+TEXT("    Close"),1300,698,29,152,White,true);
            return;
        }
        const TCHAR* Options=!Inside ? TEXT("Progress") : N.Gear.Decision()==Offer::Pending ?
            TEXT("Progress   /   Keeper’s offer") : TEXT("Progress   /   Equipment");
        Hint(FString::Printf(TEXT("%s   %s"),Bag,Options),878,67);
        if (N.ShowGain)
        {
            const auto* Reaction=N.Announcement();
            const float Top=Reaction ? 707 : 762;
            Box(306,Top,1060,897-Top,Ink);
            Box(306,Top,1060,2,Ice);
            if (Reaction)
            {
                Label(TEXT("PUBLIC SERVICE    /    ACHIEVEMENT"),350,728,26,432,Ice);
                Label(UTF8_TO_TCHAR(N.Achievement()),804,724,33,320,Gold);
                Label(UTF8_TO_TCHAR(Reaction->Words),350,774,31,972,White);
            }
            else Label(TEXT("PUMP FLOOR CLEARED"),350,783,26,665,Ice);
            auto Gain=[](const TCHAR* Name,const Progression::Record& Record,bool Passage){
                const int Amount=Passage ? Record.Passage : Record.Fight;
                if (!Amount) return FString();
                FString Line=FString::Printf(TEXT("%s   +%d XP"),Name,Amount);
                if (Record.GainedLevel()) Line+=FString::Printf(TEXT("     Level %d reached"),Record.Level());
                return Line;
            };
            Label(Gain(TEXT("Jack"),XP.Jack,Inside),350,830,32,440,XP.Jack.GainedLevel() ? Gold : White);
            Label(Gain(TEXT("Duchess"),XP.Duchess,Inside),837,830,32,485,XP.Duchess.GainedLevel() ? Gold : White);
            Label(FString::Printf(TEXT("%s   Continue"),ConfirmKey),1154,Top+21,25,174,White);
        }
    }
    if (Office && N.Halted())
    {
        const TCHAR* Bag=P->Pad ? Buttons.B : TEXT("I");
        Box(0,694,1672,247,Ink);
        Box(0,694,1672,2,Ice);
        Paint(Clerk,12,624,317,317,White,0,.5,.5,.5);
        Label(TEXT("REGISTRATION CLERK     /     JACK AND DUCHESS REGISTERED"),354,725,28,1200,Ice);
        Label(UTF8_TO_TCHAR(N.Dialogue(R)->Words),354,778,36,1240,White);
        Label(FString::Printf(TEXT("%s   Underworks       /       %s   Inventory       /       %s   Play again"),
            ConfirmKey,Bag,RetryKey),
            354,862,28,780,Gold);
        Label(FString::Printf(TEXT("Jack    /    Constitution   %d"),N.Gear.Constitution()),1190,862,28,413,White);
        return;
    }
    if (Chapter && Scene!=FNight::Tree && Scene!=FNight::Escape)
    {
        const TCHAR* Use=ConfirmKey;
        const TCHAR* Alt=OtherKey;
        if (N.Talking())
        {
            auto [Who,Words,Hold,Voice]=N.Speech.front();
            bool Portrait=Who<=FNight::Operator || Who==FNight::Registrar || Who==FNight::Duchess || Who==FNight::Keeper;
            float Left=Portrait ? 354 : 80;
            const TCHAR* Speakers[]={TEXT("JACK"),TEXT("WOMAN BY THE FIRE"),TEXT("DRIVER"),TEXT("PUBLIC SERVICE"),TEXT("BROADCAST"),
                TEXT("REGISTRATION CLERK"),TEXT("DUCHESS"),TEXT("PUMP KEEPER")};
            auto Color=Who==FNight::Service || Who==FNight::Registrar ? Ice : Gold;
            Box(0,733,1672,208,Ink);
            Box(0,733,1672,2,Color);
            if (Who==FNight::Jack) Tile(3,4,610,331,331,White);
            if (Who==FNight::Duchess) Tile(2,10,646,331,331,White,.5,0,-.5,.5);
            if (Who==FNight::Woman || Who==FNight::Operator)
                Tile(15,12,624,317,317,White,Who==FNight::Woman ? 0 : .5,.5,.5,.5);
            if (Who==FNight::Keeper) Paint(PumpKeeper,-64,625,448,316,White,0,0,1,316.f/672);
            if (Who==FNight::Registrar) Paint(Clerk,12,624,317,317,White,0,.5,.5,.5);
            Label(Speakers[Who],Left,759,29,890,Color);
            FString Line=UTF8_TO_TCHAR(Words);
            int Split=Line.Len();
            if (Split>62)
            {
                Split=61;
                while (Split>0 && Line[Split]!=' ') --Split;
            }
            Label(Line.Left(Split),Left,804,36,1600-Left,White);
            if (Split<Line.Len()) Label(Line.Mid(Split+1),Left,852,36,1400-Left,White);
            if ((Office || Landing) && N.Companion!=FNight::Unregistered)
                Label(FString(Alt)+TEXT("   Skip"),1470,845,25,160,Color);
            if (!N.Reunion && !Hold) Label(FString(Use)+TEXT("   Next"),1470,887,25,160,Color);
        }
        else if (Landing && N.Screen!=FNight::Walk)
        {
            const TCHAR* First=nullptr;
            const TCHAR* Second=nullptr;
            switch (N.Screen)
            {
            case FNight::ChoosePassage: First=TEXT("Send Duchess under the grate"); Second=TEXT("Try the winch"); break;
            case FNight::Scouting: Hint(TEXT("Duchess is looking for the latch"),836,67); Second=TEXT("Call her back"); break;
            case FNight::Returning: case FNight::Recalling: Hint(TEXT("Duchess is coming back"),836,868); break;
            case FNight::PullRing: Hint(TEXT("Release found"),976,326); First=TEXT("Pull the chain"); Second=TEXT("Use the winch"); break;
            case FNight::Wind: First=TEXT("Turn the red wheel"); Second=TEXT("Back"); break;
            case FNight::Release: Second=TEXT("Trip the brake"); break;
            default: break;
            }
            if (First && Second) Hint(FString::Printf(TEXT("%s   %s         %s   %s"),Use,First,Alt,Second),836,868);
            else if (Second) Hint(FString::Printf(TEXT("%s   %s"),Alt,Second),836,868);
        }
        else if (N.Screen==FNight::Decide)
        {
            Hint(FString::Printf(TEXT("%s   Check the pipe        %s   Leave with Duchess"),Use,Alt),836,848);
        }
        else if (N.Screen==FNight::Echo || N.Screen==FNight::Balance)
        {
            bool Echo=N.Screen==FNight::Echo;
            Box(339,640,994,265,Ink);
            Box(339,640,994,3,Ice);
            Label(Echo ? (N.Note()<0 ? TEXT("Try again") : N.Note()<4 ? TEXT("Listen to the taps") :
                TEXT("Tap the rhythm back")) : TEXT("Match the punch marks"),836,662,34,895,White,true);
            int Count=Echo ? 4 : 3;
            for (int J=0; J<Count; ++J)
            {
                float Mid=836+160*(J-(Count-1)*.5f);
                bool Lit=Echo ? N.Note()==J || J<N.EchoIndex : N.Dial==J;
                FString Word;
                if (Echo) Word=FNight::Pattern[J] ? TEXT("HIGH") : TEXT("LOW");
                else Word=N.Tester ? FString::Printf(TEXT("%d / %d"),N.Wheels[J],FNight::Targets[J])
                                   : FString::FromInt(N.Wheels[J]);
                Box(Mid-65,727,130,66,Lit ? Ice : FLinearColor(.04,.058,.093));
                Label(Word,Mid,743,32,116,Lit ? Ink : White,true);
            }
            Label(Echo ? FString::Printf(TEXT("%s    High          %s    Low"),Use,Alt) :
                FString::Printf(TEXT("%s    Turn dial          %s    Next dial       /       2   1   3"),Use,Alt),
                836,833,30,875,Gold,true);
        }
        else
        {
            Hint(UTF8_TO_TCHAR(N.Objective()),350,67);
            if (Inside && !N.ShowGain)
                Hint(FString::Printf(TEXT("%s    %s"),Use,N.Drain.Stage==Drainage::Running ?
                    (N.Drain.Result==Drainage::Pending ? TEXT("Face the Custodian in the gallery") : TEXT("Revisit the gallery and audience report")) :
                    N.Drain.Rooms==4 ? TEXT("Enter pump gallery") :
                    N.Drain.Rooms ? TEXT("Continue the Underworks") : TEXT("Enter the Intake")),836,868);
            if (N.Time<5) Hint(FString::Printf(TEXT("%s   Walk      %s   Retry"),P->Pad ? TEXT("Stick") : TEXT("WASD"),RetryKey),1445,67);
            auto Here=N.Nearby(R);
            for (auto Spot:N.Spots())
            {
                if (Spot.Id==Here)
                {
                    if (Here==FNight::Panel && N.Goal()==FNight::Lift)
                    {
                        Hint(TEXT("Walk up and left to the lift doors"),836,868);
                        continue;
                    }
                    if (Landing && N.Goal()==FNight::Passage && Here!=FNight::Passage)
                    {
                        Hint(Here==FNight::Resident ? TEXT("Walk left to the gap beside the red wheel") :
                            TEXT("Walk right to the gap beside the red wheel"),836,868);
                        continue;
                    }
                    const char* Prompt=Spot.Name;
                    if (Here==FNight::Bench && !N.Found && N.Still<1.25) Prompt="Stand still and call softly";
                    Hint(FString::Printf(TEXT("%s    %s"),Use,UTF8_TO_TCHAR(Prompt)),836,868);
                    continue;
                }
                bool Goal=Spot.Id==N.Goal();
                float D=Goal ? 26+4*sin(T*4) : 11;
                Soft(Spot.X,Spot.Y,3*D,2*D,{.007,.004,.014,.98});
                Tile(4,Spot.X-D/2,Spot.Y-D/2,D,D,Goal ? Gold : White);
                if (Goal) Soft(Spot.X,Spot.Y,D*.45f,D*.45f,{1,.96,.7,1});
                const bool Guide=Goal && (Spot.Id==FNight::Lift || Landing);
                if (Guide)
                {
                    // Gold chevrons need a dark edge against the teal pool.
                    double DX=Spot.X-R.X,DY=Spot.Y-R.Y,Len=std::hypot(DX,DY);
                    double VX=DX/Len,VY=DY/Len;
                    for (double Along=64+fmod(T*35.,51.); Along<Len-25; Along+=51)
                    {
                        float TipX=X0+S*(R.X+VX*Along),TipY=Y0+S*(R.Y+VY*Along);
                        for (int Width:{8,4}) for (int Wing:{-1,1})
                            DrawLine(TipX,TipY,TipX-S*(11*VX+Wing*8*VY),TipY-S*(11*VY-Wing*8*VX),
                                Width==8 ? Ink : Gold,Width*S);
                    }
                }
                if (Guide || (Goal && N.Idle>4))
                    Hint(UTF8_TO_TCHAR(Spot.Name),FMath::Clamp(float(Spot.X),220.f,1452.f),Spot.Y-65);
            }
        }
        return;
    }
    if (R.Opening) return;
    if (R.Free() && !Safe && !R.Near())
    {
        Hint(TEXT("Bring Duchess down"),276,79);
        if (R.Distance < 155) Hint(P->Pad ? TEXT("Left stick   Move") : TEXT("W A S D    Move"),835,867);
    }
    else if (!Safe || R.Time < 3.2)
    {
        const int Line=R.Caption();
        Box(0,739,1672,202,Ink);
        Box(0,739,1672,2,Gold);
        Tile(3,5,575,366,366,White);
        Tile(5,396,748,945,59,White,0,5.f/6,1,1.f/6);
        Tile(5,396,801,1260,79,White,0,Line/6.f,1,1.f/6);
        if (R.Free() && !Safe)
        {
            if (N.Fright) Hint(FString::Printf(TEXT("Slow down    /    %s   Coax"),ConfirmKey),837,692);
            else if (!R.Called)
                Hint(R.CanCatch() ? (FString::Printf(TEXT("%s   Coax      %s   Reach"),ConfirmKey,OtherKey))
                                   : (FString::Printf(TEXT("%s   Coax    /    Move closer to reach"),ConfirmKey)),837,692);
            else
                Hint(R.CanCatch() ? (FString::Printf(TEXT("%s   Catch Duchess"),ConfirmKey))
                                   : TEXT("Stand in the light beneath her"),837,692);
        }
    }
    if (Safe && !Chapter) Hint(FString::Printf(TEXT("Duchess is safe     %s   Replay"),RetryKey),276,79);
}
