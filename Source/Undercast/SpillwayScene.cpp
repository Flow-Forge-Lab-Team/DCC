#include "SnowScene.h"
#include "PadLabels.h"
#include "Stage.h"
#include "Async/Async.h"
#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Misc/FileHelper.h"
#include "TextureResource.h"
#include "UnrealClient.h"

void ASnowWalker::SetSecond(bool Enabled)
{
    Second=Enabled;
    Sprint=CatSprint=false;
    if (!Second && Pads.Two.Device && !Pads.One.Device)
    {
        Pads.AssignSingle(false);
        Pad=true;
    }
    Drill.Cat.Strike=Drill.Cat.Buffer=0;
    Drill.Cat.Streak=0;
    for (auto& M : Drill.Mobs) M.Last=-1;
}

static int PawClip(Spillway::PawSound Hit)
{
    // The three paw contacts follow the four weapons, spores and water.
    return 6+int(Hit);
}

void ASnowWalker::DrillTick(APlayerController& PC,double Dt,QuietNight::Input Keys)
{
    using Button=SpillwayPad;
    if (!DrillEffects.Num())
        for (auto Name : {TEXT("Silver"),TEXT("Knock"),TEXT("Bronze"),TEXT("Hammer"),TEXT("Spores"),TEXT("Undertow"),
            TEXT("PawTap"),TEXT("PawSwipe"),TEXT("PawAccent"),TEXT("PowerSword"),TEXT("PowerMace"),
            TEXT("PowerGreatsword"),TEXT("PressImpact"),TEXT("SealStrike"),TEXT("Hoist")})
        {
            auto Path=FString::Printf(TEXT("/Game/Apartment/Surfaces/%s.%s"),Name,Name);
            DrillEffects.Add(LoadObject<USoundWave>(nullptr,*Path));
            if (!DrillEffects.Last()) UE_LOG(LogTemp,Fatal,TEXT("Missing sound %s"),Name);
        }
    const auto P=Pads.One;
    const auto Q=Pads.Two;
    if (Q.Pressed&Button::Menu) SetSecond(!Second);
    if (Keys.Retry)
    {
        RoomLine=nullptr;
        int Gear=Drill.Gear;
        bool Hidden=Drill.Hidden;
        Drill={};
        Drill.Gear=Gear;
        Drill.Hidden=Hidden;
        return;
    }
    auto Press=[&](FKey K){ return PC.WasInputKeyJustPressed(K); };
    const bool Native=P.Device || Q.Device;
    if (!Drill.Kit && !Drill.Page && (Press(EKeys::H) || (Native ? P.Pressed&Button::ToggleHUD : Press(EKeys::Gamepad_DPad_Down))))
        Drill.Hidden=!Drill.Hidden;
    bool Right=Native ? P.Pressed&Button::Right : Press(EKeys::Gamepad_RightShoulder);
    bool Cycle=Press(EKeys::Q) || (Native ? P.Pressed&Button::Left : Press(EKeys::Gamepad_LeftShoulder));
    Spillway::Input One{{Keys.X,Keys.Y},Keys.Alt || PC.IsInputKeyDown(EKeys::F) ||
        (Native ? P.Held&Button::X : PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Left)),
        (Native ? bool(P.Pressed&Button::B) : Press(EKeys::Gamepad_FaceButton_Right)) ||
        Press(EKeys::SpaceBar) || (!Drill.StoryRoom && Keys.Bag),Keys.Power,Keys.Sprint};
    Spillway::Input Two{{Q.Horizontal,Q.Vertical},
        bool(Q.Held&Button::X),bool(Q.Pressed&Button::B),false,CatSprint};
    const auto Was=Drill;
    if (Drill.StoryRoom)
    {
        if (!Drill.KitInput(Press(EKeys::I) || Right,Cycle,Keys.Use,Keys.Power))
        {
            if (Cycle && !Drill.Page) Drill.Pending=1;
            Drill.Play(Dt,One,Two,Second,Keys.Use,Q.Pressed&Button::A,Drill.Preview ? PreviewGear : Night.Gear);
        }
        if (Drill.Zone!=Was.Zone)
            RoomLine=Drill.Zone==Spillway::Gallery ? &NightCast::Pump : nullptr;
        if (Drill.Progress.Stage==Drainage::Running && Was.Progress.Stage!=Drainage::Running)
            RoomLine=&NightCast::Win;
        if (Drill.Hearing && (!Was.Hearing || Was.Defeated)) RoomLine=&NightCast::Bailiff;
        if (Drill.Page!=Was.Page)
        {
            bool SavedDrive=Drill.Progress.Result==Drainage::Diverted;
            RoomLine=Drill.Page==1 ? (SavedDrive ? &NightCast::Flow : &NightCast::Crank) :
                Drill.Page==2 ? &NightCast::Viewers : Drill.Page==3 ? &NightCast::Crown : nullptr;
        }
        if (Drill.Defeated) RoomLine=nullptr;
        if (!Drill.Preview)
        {
            Night.Drain=Drill.Progress;
            Slot.Save(Night,Press(EKeys::F5));
        }
    }
    else
    {
        if (Keys.Use || Right) Drill.Pending=1;
        if (Cycle) Drill.Pending=-1;
        Drill.Advance(Dt,One,Two,Second);
    }
    if (Drill.Kit || Was.Kit) return;
    double Close=std::clamp((655-Drill.Gap(Drill.Jack.At,Drill.Cat.At))/445,0.,1.);
    // Hold the full composition for steps, exits and warnings.
    if (Drill.StoryRoom) Close=Drill.Live || Drill.Zone==Drill.Scales ||
        std::min(Drill.Jack.At.Y,Drill.Cat.At.Y)<310 ? 0. : std::min(Close,.32);
    Zoom+=(1+.14*Close-Zoom)*(1-exp(-3*Dt));
    auto Sound=[&](int Index,float Pitch) { UGameplayStatics::PlaySound2D(this,PumpEffects[Index],.54f,Pitch); };
    if (Drill.LockedOn && !Was.LockedOn) Sound(2,1.42f);
    if (Drill.Counter>Was.Counter) Sound(5,1.56f);
    if (Drill.CounterHit>Was.CounterHit) Sound(4,.82f);
    if (Drill.Shock>Was.Shock || (Drill.Page && !Was.Page))
        UGameplayStatics::PlaySound2D(this,DrillEffects[12],.64f);
    if (Drill.PhaseIndex!=Was.PhaseIndex) Sound(1,.68f);
    if (Drill.Hoist>Was.Hoist)
    {
        if (Drill.SealStrike) UGameplayStatics::PlaySound2D(this,DrillEffects[13],.85f);
        RoomAudio=UGameplayStatics::SpawnSound2D(this,DrillEffects[14],.73f);
    }
    else if (Was.Hoist && !Drill.Hoist)
    {
        Sound(2,.74f);
        UGameplayStatics::PlaySound2D(this,DrillEffects[1],.67f,.62f);
    }
    else if (Drill.Spores>Was.Spores) UGameplayStatics::PlaySound2D(this,DrillEffects[4],Drill.Scattered ? .91f : .67f);
    else if (Drill.Progress.Badges!=Was.Progress.Badges || Drill.Clever>Was.Clever) Sound(5,1.32f);
    if (Drill.Hunters!=Spillway::Mixed)
        for (int I=1; I<=4; ++I)
            if (Drill.Mobs[I].Burst>Was.Mobs[I].Burst)
                UGameplayStatics::PlaySound2D(this,DrillEffects[Drill.Hunters==Spillway::Brutes ? 1 : 6],.55f,.73f);
    if (Drill.Spray>Was.Spray || Drill.Plates>Was.Plates) Sound(2,.88f);
    if (Drill.Spray>Was.Spray)
        RoomAudio=UGameplayStatics::SpawnSound2D(this,DrillEffects[5],Drill.SweptMask ? .72f : .36f);
    if (Drill.Notice>Was.Notice) Sound(Drill.Last==PumpGallery::Finish ? 5 : 2,1.1f);
    if (Drill.Pressure && !Was.Pressure) Sound(2,.72f);
    if (Drill.Decoy>Was.Decoy) Sound(5,1.47f);
    if (Drill.Jack.Dodge>Was.Jack.Dodge || Drill.Cat.Dodge>Was.Cat.Dodge) Sound(1,.84f);
    if (Drill.Jack.Strike && !Was.Jack.Strike) Sound(1,(Drill.Jack.Power ? 1.1f : 1.38f)-.17f*Drill.Gear);
    if (Drill.Contact && Drill.Connected)
    {
        bool NewTake=Drill.Jack.Power && Drill.Gear<3;
        UGameplayStatics::PlaySound2D(this,DrillEffects[Drill.Gear+(NewTake ? 9 : 0)],.8f,
            Drill.Jack.Power && Drill.Gear==3 ? .76f : 1.f);
    }
    if (Drill.Rush==Spillway::Charging && Was.Rush!=Drill.Rush) Sound(1,.71f);
    if (Drill.Tricks>Was.Tricks) UGameplayStatics::PlaySound2D(this,DrillEffects[4],.86f);
    if (Drill.Paw!=Spillway::PawSound::Silent)
        UGameplayStatics::PlaySound2D(this,DrillEffects[PawClip(Drill.Paw)],Second ? .72f : .5f);
    if (Drill.Jack.Hurt>Was.Jack.Hurt || Drill.Cat.Hurt>Was.Cat.Hurt) Sound(3,.94f);
    if (Drill.Links>Was.Links) Sound(5,1.24f);
}

#if !UE_BUILD_SHIPPING
void ASnowWalker::DrillTest(APlayerController& PC)
{
    const int Frame=DrillStep;
    auto Key=[&](int At,FKey K,int Frames=1) {
        if (Frame==At || Frame==At+Frames)
            PC.InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,
                Frame==At ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
    };
    auto Require=[&](bool Good) {
        if (!Good)
        {
            UE_LOG(LogTemp,Error,TEXT("Spillway input failed at %d, menu %d drill %d pair %d, X %.1f %.1f, hits %d %d"),
                Frame,int(Menu),int(InDrill),int(Second),Drill.Jack.At.X,Drill.Cat.At.X,Drill.Jack.Streak,Drill.Cat.Streak);
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
    };
    if (Frame==7) Require(Menu && Pads.One.Device && !Pads.Two.Device && !SpillwayPad::CurrentPlayStation());
    if (Frame==35) Require(!Pads.One.PlayStation && SpillwayPad::CurrentPlayStation() &&
        RoomLine==&NightCast::Practice && Drill.Jack.Look.Y>.14 && Drill.Cat.Look.Y>.14);
    if (Frame==9) Require(Menu && !Pads.One.Device && !Pads.Two.Device);
    if (Frame==10) { Require(Menu && Pads.One.Device && Pads.Two.Device); PausedAt=Night.Time; }
    if (!GIsDumpingMovie && (Frame==7 || Frame==9 || Frame==12))
        FScreenshotRequest::RequestScreenshot(TEXT("Controllers"),false,true);
    if (Frame==54) Require(InDrill && Second && Drill.Jack.At.X>600 && Drill.Cat.At.X<917 &&
        !Pads.One.PlayStation && Pads.Two.PlayStation);
    if (!GIsDumpingMovie && (Frame==53 || Frame==604 || Frame==623 || Frame==681 || Frame==706))
        FScreenshotRequest::RequestScreenshot(TEXT("PadLayout"),false,true);
    if (Frame==83)
    {
        Require(Drill.Hidden && Drill.Jack.Streak==1 && Drill.Cat.Streak==1 && Drill.Mobs[0].Life<Drill.PracticeLife);
        using Paw=Spillway::PawSound;
        for (auto Hit:{Paw::Tap,Paw::Swipe,Paw::Accent})
        {
            int I=PawClip(Hit);
            Require(DrillEffects.IsValidIndex(I) && DrillEffects[I]->GetDuration()>0 && DrillEffects[I]->GetDuration()<=.2f);
        }
    }
    if (Frame==225) Require(Drill.Links==1 && Drill.Together>0);
    if (Frame==311) Require(Drill.Gear==3 && Drill.Jack.Streak==4 && !Drill.Mobs[0].Life &&
        Drill.Knockouts==1 && Drill.Mobs[0].Respawn>0);
    if (!GIsDumpingMovie && (Frame==73 || Frame==149 || Frame==225 || Frame==306 || Frame==336))
        FScreenshotRequest::RequestScreenshot(TEXT("Spillway"),false,true);
    if (Frame==347) Require(Drill.Jack.At.X>739);
    if (Frame==355) Require(!Second && Drill.Time>5);
    Key(360,EKeys::R);
    if (Frame==366) Require(Drill.Time<.15 && !Drill.Jack.Streak && Drill.Gear==3);
    if (Frame==456) Require(Drill.Rush==Spillway::Aiming && Drill.Hidden);
    if (Frame==495) Require(Drill.Rush==Spillway::Charging && Drill.Mobs[0].At.Y>460);
    if (Frame==510) Require(Drill.Rush==Spillway::Down && Drill.Tricks==1 && !Drill.Jack.Hurt);
    if (!GIsDumpingMovie && (Frame==456 || Frame==494 || Frame==504 || Frame==570))
        FScreenshotRequest::RequestScreenshot(TEXT("Crossfire"),false,true);
    Key(514,EKeys::G);
    if (Frame==530) Require(Drill.HeavyPose()>=0 && Drill.HeavyPose()%24<12);
    if (!GIsDumpingMovie && (Frame==530 || Frame==536))
        FScreenshotRequest::RequestScreenshot(TEXT("HeavyHammer"),false,true);
    Key(545,EKeys::H);
    if (Frame==574) Require(Second && Drill.Tricks==1);
    if (Frame==581) Require(!Second && !Pads.Two.Device && Drill.Tricks==1);
    if (Frame==595) Require(!Drill.Hidden && Drill.Rush==Spillway::Idle && Drill.Tricks==1);
    if (Frame==604) Require(Menu && Pad && Pads.One.PlayStation);
    Key(607,EKeys::J);
    if (Frame==612) Require(InDrill && Second && !Pad && !Pads.One.Device && Pads.Two.PlayStation && Drill.Tricks==1);
    Key(612,EKeys::R);
    Key(614,EKeys::E);
    Key(613,EKeys::D,8);
    if (Frame==625) Require(Drill.Jack.At.X>600 && Drill.Cat.At.X<920 && !Pad);
    // Mirror the pad into Unreal's player-one stream as on a real Mac.
    Key(626,EKeys::Gamepad_FaceButton_Left);
    Key(644,EKeys::Gamepad_FaceButton_Top);
    Key(645,EKeys::Gamepad_RightShoulder);
    Key(648,EKeys::Gamepad_FaceButton_Right);
    Key(671,EKeys::Gamepad_Special_Right);
    if (Frame==644) Require(Drill.Cat.Streak==1 && !Drill.Jack.Strike && !Drill.Jack.Streak && !Pad);
    Key(649,EKeys::F);
    if (Frame==663) Require(Drill.Jack.Streak==1 && Drill.Cat.Dodge && !Drill.Jack.Dodge &&
        !Drill.Hidden && !Drill.Gear && Drill.Time>.8);
    if (Frame==675) Require(!Second && !Menu && Pads.One.PlayStation && Drill.Jack.Streak==1);
    Key(686,EKeys::J);
    if (Frame==690) Require(Second && !Pads.One.Device && Drill.Jack.Streak==1);
    if (Frame==695) Require(!Second && !Pads.One.Device && !Pads.Two.Device && Drill.Time>1.3);
    if (Frame==706) Require(!Second && Pads.One.PlayStation && Pad && Drill.Time>1.5);
    // The trigger fires once. Holding L3 across polls must not chatter.
    if (Frame==715) Require(Drill.HeavyPose()>=0 && Drill.Jack.Power && Drill.Jack.Strike && !Drill.Jack.QueuedPower);
    if (Frame==738) Require(!Drill.Jack.QueuedPower && !Drill.Jack.Buffer);
    if (Frame==744) Require(Sprint && Drill.Jack.Look.X<-.9 && Drill.Jack.Look.Y>.27 && Drill.Jack.Look.Y<.38);
    if (Frame==760) Require(!Sprint && Drill.Jack.Dodge && Drill.Jack.Look.Y>.27);
    if (!GIsDumpingMovie && (Frame==722 || Frame==727 || Frame==753 || Frame==760 || Frame==770))
        FScreenshotRequest::RequestScreenshot(TEXT("PowerRoll"),false,true);
    Key(782,EKeys::Tab);
    if (Frame==789 && !GIsDumpingMovie)
        FScreenshotRequest::RequestScreenshot(TEXT("ChapterPad"),false,true);
    if (Frame==790)
    {
        if (InDrill || Menu || InRoom || Slot.ConfirmNew || Night.Time!=PausedAt || Night.Scene!=QuietNight::Prologue ||
            !Pad || !SpillwayPad::CurrentPlayStation())
            return Require(false);
        UE_LOG(LogTemp,Display,TEXT("Spillway test passed (mixed pads, keyboard pair, reconnect, four takes, power, sprint, roll, HUD toggle, AI handoff, crossfire, chapter untouched)"));
        FPlatformMisc::RequestExit(false);
    }
}

void ASnowWalker::StrikeTest(APlayerController& PC,QuietNight::Input& Keys,double& Dt)
{
    constexpr int Rounds=10, Length=230, Hit=12, Miss=120;
    static const TCHAR* Names[]={TEXT("PracticeSword"),TEXT("PracticeMace"),TEXT("PracticeGreatsword"),TEXT("PracticeHammer"),
        TEXT("IntakeSword"),TEXT("NurseryMace"),TEXT("ScalesGreatsword"),TEXT("ScalesHammer"),TEXT("ConfluenceHammer"),TEXT("GalleryHammer")};
    static const int Zones[]={-1,-1,-1,-1,0,1,2,2,3,4}, Weapons[]={0,1,2,3,0,1,2,3,3,3}, Widths[]={17,29,60,42};
    static TArray<FColor> Stills[6];
    static TArray<FVector2f> Flying[6];
    static FIntPoint Size;
    static int Asked;
    if (!DrillStep) UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 W,int32 H,const TArray<FColor>& Pixels) {
        Stills[Asked]=Pixels;
        Size={W,H};
        FImageUtils::SaveImageByExtension(*FPaths::SetExtension(FScreenshotRequest::GetFilename(),TEXT("png")),
            FImageView(Pixels.GetData(),W,H));
    });
    const int Round=DrillStep/Length, Step=DrillStep++%Length;
    if (Round==Rounds)
    {
        UE_LOG(LogTemp,Display,TEXT("Strike test passed (six rooms, four weapons, hit, miss, light off between strikes)"));
        return FPlatformMisc::RequestExit(false);
    }
    const int Zone=Zones[Round], Weapon=Weapons[Round], Held=FMath::CeilToInt(60*Spillway::Swing(Weapon,true).Contact)+5;
    if (!Step)
    {
        Drill={};
        if (Zone>=0)
        {
            Drainage Start;
            Start.Rooms=Zone;
            Start.Weapon=std::min(Zone,3);
            if (Zone==Spillway::Gallery) Start.Stage=Drainage::Primed;
            Drill.Enter(true,Start,true);
            Drill.Progress.Rooms=std::max(Zone,Weapon);
            Drill.SyncKit();
        }
        EnterDrill();
        RoomLine=nullptr;
        Drill.Gear=Weapon;
        Drill.Hidden=Drill.Live=true;
        Drill.Jack.At={700,560};
        Drill.Jack.Look={.8,.6};
        Drill.Mobs[Drill.Mobs[1].Life ? 1 : 0].At=Spillway::Along(Drill.Jack.At,Drill.Jack.Look,90);
    }
    if (Step==1) Drill.Blow={{-9000,-9000},{0,1},Drill.Time,true,false,Weapon};
    if (Step==10) Drill.Blow={};
    if (Step==Miss) for (auto& E:Drill.Mobs) E.Life=0;
    const int Beat=Step-(Step<Miss ? Hit : Miss)-Held;
    Dt=Step<Hit || (Beat>=0 && Beat<3) ? 0 : 1./60;
    Zoom=1;
    Keys={};
    Keys.Power=Step==Hit || Step==Miss;
    const bool Lit=Cast<AStage>(PC.GetViewTarget())!=nullptr;
    const auto& B=Drill.Blow;
    if ((Step==Hit && Lit) || (Step==Hit+30 && !(Lit && B.Heavy && B.Landed && B.Kind==Weapon)) || (Step==Miss-5 && Lit) ||
        (Step==Miss+30 && !(Lit && B.Heavy && !B.Landed)) || (Step==Length-1 && Lit))
    {
        UE_LOG(LogTemp,Error,TEXT("Strike failed in %s at step %d, lit %d heavy %d landed %d"),
            Names[Round],Step,int(Lit),int(B.Heavy),int(B.Landed));
        return FPlatformMisc::RequestExitWithStatus(false,1);
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RealTime"))) return;
    if (Beat==1 || Beat==3)
        IConsoleManager::Get().FindConsoleVariable(TEXT("ShowFlag.PointLights"))->Set(Beat==1 ? 0 : 2);
    const int Steps[]={9,11,Hit+Held,Hit+Held+2,Miss+Held,Miss+Held+2};
    for (int I=0; I<6; ++I) if (Step==Steps[I])
    {
        Asked=I;
        Flying[I]=Cast<ASnowHUD>(PC.GetHUD())->Flying;
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Strike%s%03d"),Names[Round],Step),false,false);
    }
    if (Step!=Length-1) return;
    int Drift=0;
    int64 Glow[2]{};
    for (int I=0; I<Stills[0].Num(); ++I)
    {
        const auto P=Stills[0][I], Q=Stills[1][I];
        Drift+=FMath::Max3(std::abs(P.R-Q.R),std::abs(P.G-Q.G),std::abs(P.B-Q.B))>2;
        for (int J:{0,1})
        {
            const auto Bright=Stills[2+2*J][I], Dark=Stills[3+2*J][I];
            Glow[J]+=Bright.R+Bright.G+Bright.B-Dark.R-Dark.G-Dark.B;
        }
    }
    const float S=std::min(Size.X/1672.f,Size.Y/941.f);
    auto Patch=[&](int Still,Spillway::Point P) {
        const int X=(Size.X-1672*S)/2+P.X*S, Y=(Size.Y-941*S)/2+P.Y*S;
        int Sum=0;
        for (int I=-12; I<=12; ++I) for (int J=-12; J<=12; ++J)
        {
            const auto C=Stills[Still][(Y+J)*Size.X+X+I];
            Sum+=C.R+C.G+C.B;
        }
        return Sum/625;
    };
    auto Drawn=[&](int Still) {
        int Hot=0;
        for (const auto P:Flying[Still])
        {
            const auto C=Stills[Still][FMath::Clamp(int(P.Y),0,Size.Y-1)*Size.X+FMath::Clamp(int(P.X),0,Size.X-1)];
            Hot+=C.R>190 && C.R-C.B>45;
        }
        return Hot;
    };
    const auto Face=B.At();
    auto Chest=Spillway::Along(B.Origin,B.Aim,34);
    Chest.Y-=48;
    const Spillway::Point Floor{Face.X+100,Face.Y};
    auto Gain=[&](int Still,Spillway::Point P) { return Patch(Still,P)-Patch(Still+1,P); };
    const int Jack=Gain(2,Chest), Deck=Gain(2,Floor), Dim=100*Glow[1]/std::max<int64>(1,Glow[0]), Dust=Patch(5,B.At(Weapon==2 ? 29 : 0));
    const int Struck=Flying[3].Num(), Missed=Flying[5].Num(), Hot=Drawn(3), Seen=Drawn(5);
    double Sum=0, Squares=0;
    for (const auto P:Flying[3])
    {
        const double Side=(P.X*B.Aim.Y-P.Y*B.Aim.X/Spillway::Depth)/S;
        Sum+=Side;
        Squares+=Side*Side;
    }
    const int Count=std::max(1,Struck), Wide=std::sqrt(Squares/Count-FMath::Square(Sum/Count));
    UE_LOG(LogTemp,Display,TEXT("Strike %s: %d pixels drift, light %d on Jack, %d on the floor, %d%% after a miss, %d of %d sparks, %d of %d after a miss, %d wide, dust %d"),
        Names[Round],Drift,Jack,Deck,Dim,Hot,Struck,Seen,Missed,Wide,Dust);
    if (Drift>Stills[0].Num()/1000 || Jack<50 || Deck<30 || Dim<=0 || Dim>75 || 2*Missed>Struck || 5*Seen<=2*Missed || Hot<=Seen || (Weapon && Dust<350) ||
        std::abs(Wide-Widths[Weapon])>5)
    {
        UE_LOG(LogTemp,Error,TEXT("Strike picture failed in %s"),Names[Round]);
        FPlatformMisc::RequestExitWithStatus(false,1);
    }
}

#include "UnderworksDriver.h"
#include "GalleryExercise.inl"
#endif

static constexpr int SparkSteps=70, SparkCount=260;
static const struct { const TCHAR* Name; FLinearColor Flash, Glow; float Candela, Height, Fade; } StrikeLooks[]=
{
    {TEXT("Sword"),{.55f,.78f,1},{1,.55f,.16f},13,78,.05f},
    {TEXT("Mace"),{1,.42f,.07f},{1,.36f,.05f},24,44,.1f},
    {TEXT("Greatsword"),{1,.34f,.05f},{1,.32f,.035f},24,44,.1f},
    {TEXT("Strike"),{1,.5f,.1f},{1,.4f,.055f},30,52,.055f}
};

void ASnowHUD::DrawDrill(const ASnowWalker& W)
{
    const auto& G=W.Drill;
    const auto& Bag=G.Preview ? W.PreviewGear : W.Night.Gear;
    const bool Coat=G.StoryRoom && Bag.Equipped(Equipment::Coat::Oilskin);
    const bool Flow=G.StoryRoom && G.Progress.Stage==Drainage::Running;
    constexpr int Poses=Spillway::Poses;
    if (!TurnFrames.Num())
    {
        FString File=FPaths::ProjectContentDir()/TEXT("Cast/Rescue/Turns.bin");
        if (!FFileHelper::LoadFileToArray(TurnFrames,*File) || TurnFrames.Num()!=17*Poses*8)
            UE_LOG(LogTemp,Fatal,TEXT("Missing character poses"));
        File=FPaths::ProjectContentDir()/TEXT("Cast/Rescue/Heavy.bin");
        if (!FFileHelper::LoadFileToArray(HeavyFrames,*File) || HeavyFrames.Num()!=16*G.HeavyPoses*8)
            UE_LOG(LogTemp,Fatal,TEXT("Missing power poses"));
    }
    if (Coat!=CoatArt || G.StoryRoom!=(DrillArt.Num()==29)) DrillArt.Reset();
    if (!DrillArt.Num())
    {
        CoatArt=Coat;
        // Decode the four large pose sheets while the room is loading. Only
        // pixel data crosses threads. Create the textures here in gear order.
        const TCHAR* Jacket[]={TEXT("DrillSword"),TEXT("DrillMace"),TEXT("DrillGreatsword"),TEXT("DrillWarhammer")};
        TFuture<FImage> Sheets[4];
        for (int I=0; I<4; ++I)
        {
            FString Name=Coat ? FString::Printf(TEXT("GalleryCoat%d"),I) : FString(Jacket[I]);
            FString File=FPaths::ProjectContentDir()/TEXT("Cast/Rescue")/(Name+TEXT(".png"));
            Sheets[I]=Async(EAsyncExecution::ThreadPool,[File] {
                FImage Image;
                if (!FImageUtils::LoadImage(*File,Image)) UE_LOG(LogTemp,Fatal,TEXT("Missing pose sheet %s"),*File);
                return Image;
            });
        }
        DrillArt.SetNum(4);
        for (auto Name : {TEXT("DrillDuchess"),TEXT("DrillCindermaw"),TEXT("DrillPuffball")})
            DrillArt.Add(Painting(Name));
        DrillArt.Add(Painting(G.StoryRoom ? TEXT("GalleryCold") : TEXT("Spillway")));
        DrillArt.Add(Painting(G.StoryRoom ? TEXT("GalleryHUD") : TEXT("DrillHUD")));
        if (G.StoryRoom)
        {
            DrillArt.Add(Painting(TEXT("GalleryFlow")));
            DrillArt.Add(Painting(Coat ? TEXT("EchoOilskin") : TEXT("EchoJacket")));
            for (auto Name : {TEXT("RunIntake"),TEXT("RunNursery"),TEXT("RunScales"),TEXT("RunConfluence")})
                DrillArt.Add(Painting(Name));
            DrillArt.Add(Painting(TEXT("Custodian")));
            DrillArt.Add(Painting(TEXT("GalleryDetails")));
            DrillArt.Add(Painting(TEXT("Broadcast")));
            DrillArt.Add(Painting(TEXT("KitPoses")));
            DrillArt.Add(Painting(TEXT("Undertow")));
            DrillArt.Add(Painting(TEXT("SporePuff")));
            DrillArt.Add(Painting(TEXT("BedSpores")));
            DrillArt.Add(Painting(TEXT("Current")));
            DrillArt.Add(Painting(TEXT("PressSteam")));
            DrillArt.Add(Painting(TEXT("Hoist")));
        }
        DrillArt.Add(Painting(Coat ? TEXT("PowerSwordOilskin") : TEXT("PowerSwordJacket")));
        DrillArt.Add(Painting(Coat ? TEXT("PowerMaceOilskin") : TEXT("PowerMaceJacket")));
        DrillArt.Add(Painting(Coat ? TEXT("PowerGreatswordOilskin") : TEXT("PowerGreatswordJacket")));
        DrillArt.Add(Painting(Coat ? TEXT("HeavyOilskin") : TEXT("HeavyJacket")));
        for (int I=0; I<4; ++I)
        {
            DrillArt[I]=FImageUtils::CreateTexture2DFromImage(Sheets[I].Consume());
            if (!DrillArt[I]) UE_LOG(LogTemp,Fatal,TEXT("Failed to create weapon texture %d"),I);
        }
    }
    if (Staging && !Sparks[0].Num()) for (int Kind=0; Kind<4; ++Kind)
    {
        const TCHAR* Name=StrikeLooks[Kind].Name;
        TArray<uint8> Raw;
        if (Kind) StrikeDust[Kind]=Painting(Name);
        const FString File=FPaths::ProjectContentDir()/TEXT("Cast/Rescue")/(FString(Name)+TEXT(".bin"));
        if (!FFileHelper::LoadFileToArray(Raw,*File) || Raw.Num()!=SparkSteps*SparkCount*8)
            UE_LOG(LogTemp,Fatal,TEXT("Missing strike %s"),Name);
        Sparks[Kind].SetNumUninitialized(Raw.Num()/2);
        FMemory::Memcpy(Sparks[Kind].GetData(),Raw.GetData(),Raw.Num());
    }
    const bool Pair=W.Second;
    const float S=FMath::Min(Canvas->SizeX/1672.f,Canvas->SizeY/941.f);
    const float L=(Canvas->SizeX-1672*S)/2, Top=(Canvas->SizeY-941*S)/2;
    const FLinearColor Gold(1,.61,.13), Ice(.14,.92,1), White(1,.91,.75), Ink(.003,.004,.014,.92);
    const float Z=W.Zoom, K=S*Z, X0=L+800*(S-K), Y0=Top+441*(S-K);
    auto RoomArt=[&](int Layer,float Opacity) {
        DrawTexture(DrillArt[Layer],L,Top,1672*S,941*S,800*(Z-1)/(1672*Z),441*(Z-1)/(941*Z),1/Z,1/Z,{1,1,1,Opacity});
    };
    float Water=Flow ? (G.Last==PumpGallery::Finish ? std::min(1.,G.RestoredFor*2.2) : 1) : 0;
    const bool Approach=G.Zone!=G.Gallery;
    if (Water<1) RoomArt(Approach ? 11+int(G.Zone) : 7,1);
    if (Water) RoomArt(9,Water);
    auto Soft=[&](float X,float Y,float Width,float Height,FLinearColor C) {
        DrawTexture(Art[4],X0+(X-Width/2)*K,Y0+(Y-Height/2)*K,Width*K,Height*K,0,0,1,1,C);
    };
    auto Line=[&](float X,float Y,float A,float B,float Width,FLinearColor C) {
        DrawLine(X0+X*K,Y0+Y*K,X0+A*K,Y0+B*K,C,Width*K);
    };
    auto Ring=[&](float X,float Y,float R,float Width,FLinearColor C) {
        for (int J=0; J<44; ++J)
        {
            double A=J*PI/22, B=(J+1)*PI/22;
            Line(X+R*cos(A),Y+.588*R*sin(A),X+R*cos(B),Y+.588*R*sin(B),Width,C);
        }
    };
    auto Facing=[](Spillway::Point V){ return (int(std::round(4*atan2(V.X,V.Y)/PI))+8)%8; };
    auto Sprite=[&](int Sheet,int Cell,int Rows,float X,float Y,float Scale,FLinearColor Tint=FLinearColor::White,float Tilt=0) {
        DrawTexture(DrillArt[Sheet],X0+(X-96*Scale)*K,Y0+(Y-137*Scale)*K,192*Scale*K,192*Scale*K,
            Cell%16/16.f,float(Cell/16)/Rows,1.f/16,1.f/Rows,Tint,BLEND_Translucent,1,false,Tilt,FVector2D(.5,.57));
    };
    // The characters share trimmed atlases. Each entry stores atlas X/Y
    // (little endian), width, height and the crop offset in the original cell.
    // The final four sheets each hold a power attack and its Echo inlay.
    const int HeavySheet=DrillArt.Num()-4+G.Gear;
    auto PoseSprite=[&](int Sheet,int Pose,float X,float Y,float Size,FLinearColor Tint=FLinearColor::White) {
        const bool Heavy=Sheet==HeavySheet;
        const bool Echo=Heavy ? Pose>=G.HeavyPoses : Sheet==10;
        int Bank=Echo ? (Coat ? 13 : 9) : Sheet==4 ? 8 : Sheet+(Coat ? 4 : 0);
        auto* F=Heavy ? HeavyFrames.GetData()+8*((4*G.Gear+(Coat ? 2 : 0))*G.HeavyPoses+Pose)
                      : TurnFrames.GetData()+8*(Bank*Poses+Pose);
        if (!F[4] || !F[5]) return;
        UTexture2D* Atlas=DrillArt[Sheet];
        float DX=1.f/Atlas->GetSizeX(), DY=1.f/Atlas->GetSizeY(), Scale=K*Size;
        // Jack's wider source cell leaves room for the full greatsword arc.
        const int PivotX=Echo ? 80 : Sheet==4 ? 96 : 104;
        const int PivotY=Echo ? 121 : 137;
        DrawTexture(Atlas,X0+X*K-(PivotX-F[6])*Scale,Y0+Y*K-(PivotY-F[7])*Scale,
            F[4]*Scale,F[5]*Scale,(F[0]+256*F[1])*DX,(F[2]+256*F[3])*DY,F[4]*DX,F[5]*DY,Tint);
    };
    // Save only the bodies and inlay. Never repeat the weapon trail, the
    // Echo decoy or the shading behind a player when they are obscured.
    struct Layer { int Sheet, Pose; float X,Y,Size; FLinearColor Tint; };
    TArray<Layer,TInlineAllocator<3>> Bodies;
    Spillway::Sightlines View(G);
    auto Body=[&](int Sheet,int Pose,float X,float Y,float Size,FLinearColor Tint) {
        PoseSprite(Sheet,Pose,X,Y,Size,Tint);
        Bodies.Add(Layer{Sheet,Pose,X,Y,Size,Tint});
    };
    auto Splash=[&](float X,float Y,float Age,float Size) {
        if (Age<0 || Age>=1) return;
        DrawTexture(DrillArt[19],X0+(X-128*Size)*K,Y0+(Y-108*Size)*K,256*Size*K,192*Size*K,
            int(8*Age)/8.f,2560.f/2752,1.f/8,192.f/2752);
    };
    auto Stand=[&](Spillway::Point P) { if (Staging) Set->Ground({X0+float(P.X)*K,Y0+float(P.Y)*K}); };
    auto Hero=[&](const Spillway::Player& P,int Kind) {
        bool Cat=Kind==4;
        float X=P.At.X,Y=P.At.Y;
        Stand(P.At);
        const auto T=Spillway::Swing(Kind,P.Power);
        int Frame=5-std::abs(int(G.Time*7)%10-5);
        if (P.Dodge) Frame=Cat ? 36+std::min(11,int(12*(1-P.Dodge/Spillway::DodgeTime))) :
            44+PumpRoom::RollFrame(P.Dodge);
        else if (P.Strike)
        {
            bool Windup=P.Strike<T.Contact;
            double Beat=Windup ? P.Strike/T.Contact : (P.Strike-T.Contact)/(T.End-T.Contact);
            // Jack's frames are spaced by tip travel. A power attack gathers
            // at the top of the arc and accelerates into the same contact pose.
            if (P.Power && Windup)
            {
                Soft(X,Y-57,110+60*Beat,121+52*Beat,{1,.37,.045,float(.16+.48*Beat)});
                Beat+=.09*sin(2*PI*Beat);
            }
            if (Cat) Frame=Windup ? 20+std::min(5,int(6*Beat)) : 26+std::min(9,int(10*Beat));
            else Frame=(Windup ? 20 : 32)+std::min(11,int(12*Beat));
        }
        else if (Cat && P.Running) Frame=6+int(P.Distance*14/59)%14;
        if (P.Hurt) Soft(X,Y-38,165,154,{1,.06,.03,float(P.Hurt*1.9)});
        const int Heavy=Cat ? -1 : G.HeavyPose();
        const int Sheet=Heavy>=0 ? HeavySheet : Kind;
        int Pose=Heavy>=0 ? Heavy : Cat ? 64*G.Bearing(P.Look)+Frame : G.JackPose(P,Frame);
        bool Edge=!Cat && G.Infused();
        FLinearColor GemTint=Kind%2 ? FLinearColor(1,.71,.4) : FLinearColor(.49,.95,1);
        // Keep the pale coat legible over the crest even with markers hidden.
        if (Cat && G.Spray && G.SweptMask)
        {
            float Wet=FMath::Clamp(float((G.JetAge(X)+.08)*12),0.f,1.f);
            Wet*=FMath::Clamp(float((110-std::abs(Y-16-G.Jet(X)))/45),0.f,1.f);
            Soft(X,Y-13,121,67,{.003,.032,.047,Wet*FMath::Min(.84f,float(G.Spray)*2.4f)});
        }
        // Separate a crowded silhouette from the pack without tinting the outfit.
        if (!G.Hidden && (Cat ? View.CatCrowded : View.JackCrowded))
        {
            auto Rim=Cat ? FLinearColor(.35,3.5,4,.82) : FLinearColor(3.4,1.9,.54,.7);
            Soft(X,Y-(Cat ? 24 : 51),Cat ? 115 : 156,Cat ? 78 : 162,Ink);
            for (int Side:{-1,1}) PoseSprite(Sheet,Pose,X+2*Side,Y-2,Cat ? .632f : 1.54f,Rim);
        }
        Body(Sheet,Pose,X,Y,Cat ? .632f : 1.54f,Edge ? GemTint : FLinearColor::White);
        if (Edge && !P.Dodge)
        {
            auto Light=G.Along(P.At,P.Look,37);
            Soft(Light.X,Light.Y-50,68,70,{GemTint.R,GemTint.G,GemTint.B,float(.42+.19*sin(G.Time*7))});
        }
        if (G.StoryRoom && !Cat && G.Progress.Active(Bag))
            Body(Heavy>=0 ? HeavySheet : 10,(Heavy>=0 ? G.HeavyPoses : Kind*Poses)+Pose,X,Y,1.54f,FLinearColor::White);
        if (G.Spray && G.SweptMask && !P.Dodge && G.InJet(P.At))
            Splash(X,Y,G.JetAge(X)/.34,Cat ? .18f : .41f);
    };
    auto Marker=[&](const Spillway::Player& P,bool Cat,FLinearColor C) {
        float X=P.At.X;
        float H=View.MarkerY(Cat);
        for (int Width : {7,3})
            for (int D : {-1,1})
                for (int B : {-1,1})
                    if (Cat) Line(X,H+4*B+5,X+9*D,H+4*B-2,Width,Width==7 ? Ink : C);
                    else Line(X,H+9*B,X+7*D,H,Width,Width==7 ? Ink : C);
    };
    auto Detail=[&](int Column,int Row,float X,float Y,float Width,float Height) {
        DrawTexture(DrillArt[16],X0+(X-Width/2)*K,Y0+(Y-Height/2)*K,Width*K,Height*K,
                    Column*.5f,Row*.5f,.5f,.5f);
    };
    if (Approach)
    {
#include "UnderworksFX.inl"
    }
    else if (G.StoryRoom)
    {
        auto Shine=[&](float X,float Y,FLinearColor C) {
            Soft(X,Y,78,78,{C.R,C.G,C.B,.49f});
            float D=10+3*sin(G.Time*5);
            for (int J=-4; J<=4; ++J)
            {
                float Span=D*(1.6f-.35f*std::abs(J));
                Line(X+J,Y-Span,X+J,Y+Span,1.5f,White);
            }
            Line(X-D,Y,X+D,Y,2,C);
            Soft(X+D,Y-15,15,15,White);
        };
        if (G.Progress.Gem==Drainage::Missing) Shine(G.Bench.X,147,Ice);
        if (!G.Live && !Flow && !G.Defeated)
        {
            if (G.Scout)
            {
                // Continue the chain to the bank, leaving the high end accessible.
                for (int J=0; J<9; ++J)
                {
                    float X=G.Chain.X, Y=284+8*J;
                    Ring(X,Y,5,5,Ink);
                    Ring(X,Y,5,2,Gold);
                }
                Ring(G.Catch.X,356,12,6,Ink);
                Ring(G.Catch.X,356,12,3,Gold);
                Shine(G.Chain.X,353,Gold);
                Ring(G.Catch.X,G.Catch.Y,43,3,Gold);
            }
            else Shine(G.Wheel.X,373,Gold);
        }
        if (Water)
        {
            // Pick out the moving rim and the spray at the spill lip.
            for (int J=0; J<12; ++J)
            {
                double A=G.Time*1.9+J*PI/6;
                float X=436+144*cos(A), Y=199+160*sin(A)-43*cos(A);
                if (Y<240 && X<545) Soft(X,Y,23,21,{1,.56,.15,.55f*Water});
                float T=fmod(G.Time*1.6+J*.324,1.);
                Soft(180+J*6-21*T,208+97*T*T,8,12,{.52,.95,1,.85f*Water*(1-T)});
            }
            if (G.Last==PumpGallery::Finish && G.RestoredFor<1.4)
            {
                float D=std::min(1.,G.RestoredFor);
                Soft(1028-629*D,495-41*D,200,95,{.25,1,1,.8f});
                Soft(397,376,274,240,{.21,.92,1,float(.75*sin(PI*G.RestoredFor/1.4))});
            }
        }
        if (Flow)
        {
#include "CustodianFX.inl"
        }
        else if (G.Live)
        {
            Ring(G.Plate.X,G.Plate.Y,91,6,Ink);
            Ring(G.Plate.X,G.Plate.Y,91,3,Gold);
            for (int J=0; J<60*G.Pressure; ++J)
            {
                double A=J*PI/30, B=(J+1)*PI/30;
                Line(G.Plate.X+91*sin(A),G.Plate.Y-54*cos(A),G.Plate.X+91*sin(B),G.Plate.Y-54*cos(B),8,Ice);
            }
        }
        if (G.Decoy)
        {
            float Fade=std::min(1.,G.Decoy*3);
            Soft(G.EchoAt.X,G.EchoAt.Y-50,134,168,{.02,.72,1,.5f*Fade});
            Ring(G.EchoAt.X,G.EchoAt.Y,37,3,{.24,1,1,.84f*Fade});
            PoseSprite(G.EchoGear,G.JackIdle(G.EchoLook),G.EchoAt.X,G.EchoAt.Y,1.54f,{.25,1,1,.74f*Fade});
        }
    }
    if (G.PursuingOrder && !G.LockedOn && !Pair)
    {
        double D=G.Gap(G.Cat.At,G.Order);
        auto Dir=PumpRoom::Unit(G.To(G.Cat.At,G.Order));
        for (double T=46+fmod(G.Time*144,31.);T<D-19;T+=31)
        {
            auto Dot=G.Along(G.Cat.At,Dir,T);
            Soft(Dot.X,Dot.Y,20,12,Ice);
        }
        Ring(G.Order.X,G.Order.Y,52+5*sin(G.Time*7),4,Ice);
    }
    struct Ember { Spillway::Point Foot; float X,Y,TailX,TailY,Heat; };
    TArray<Ember> Embers;
    auto Burst=[&](const Spillway::PowerStrike& H) {
        if (!Staging || !H.Burning(G.Time)) return;
        const float Age=G.Time-H.Since;
        const FVector2f Along(H.Aim.X,H.Aim.Y), Across(H.Aim.Y,-H.Aim.X);
        const auto Face=H.At();
        const auto& Look=StrikeLooks[H.Kind];
        auto Read=[&](int Index,float Clock) {
            Clock=FMath::Clamp(Clock*60,0.f,SparkSteps-1.001f);
            const auto* A=Sparks[H.Kind].GetData()+4*(int(Clock)*SparkCount+Index);
            const auto* B=A+4*SparkCount;
            const float U=FMath::Frac(Clock);
            auto Mix=[&](int I){ return FMath::Lerp(A[I].GetFloat(),B[I].GetFloat(),U); };
            return FVector4f(Mix(0),Mix(1),Mix(2),Mix(3));
        };
        const float Strength=H.Landed ? 1 : .4f;
        FVector3f Sum[2]{};
        float Power[2]{};
        for (int I=0; I<SparkCount; I+=H.Landed ? 1 : 3)
        {
            const auto Now=Read(I,Age), Was=Read(I,Age-.021f);
            if (Now.W<.02f) continue;
            auto Foot=[&](const FVector4f& P) {
                const auto D=Across*P.X+Along*P.Y;
                return Spillway::Point{Face.X+D.X,Face.Y+D.Y*Spillway::Depth};
            };
            const auto A=Foot(Now), B=Foot(Was);
            constexpr float Upright=.809f;
            Embers.Add({A,float(A.X),float(A.Y)-Now.Z*Upright,float(B.X),float(B.Y)-Was.Z*Upright,Now.W});
            const int Side=Now.X>0;
            Sum[Side]+=FVector3f(A.X,A.Y,Now.Z)*Now.W*Now.W;
            Power[Side]+=Now.W*Now.W;
        }
        const float Turn=1.13f-1.85f*FMath::Min(1.f,Age/.07f);
        const auto Flash=H.Kind==2 ? H.At(126*cos(Turn)-97,126*sin(Turn)) : Face;
        Set->Flare(0,{X0+float(Flash.X)*K,Y0+float(Flash.Y)*K},Look.Height,Look.Flash,Look.Candela*Strength*FMath::Exp(-Age/Look.Fade),700);
        for (int I:{0,1}) if (Power[I]>.05f)
        {
            const auto P=Sum[I]/Power[I];
            Set->Flare(1+I,{X0+P.X*K,Y0+P.Y*K},P.Z+42,Look.Glow,.058f*Power[I]*Strength,480);
        }
    };
    Burst(G.LastBlow);
    Burst(G.Blow);
    if (Staging)
    {
        Flying.Reset();
        for (const auto& E:Embers) Flying.Add({X0+E.X*K,Y0+E.Y*K});
    }
    Embers.Sort([](const Ember& A,const Ember& B){ return A.Foot.Y<B.Foot.Y; });
    int Lit=0;
    auto Fly=[&](double Until) {
        FCanvasTriangleItem Streaks(FCanvasUVTri{},Art[4]->GetResource());
        Streaks.BlendMode=SE_BLEND_Translucent;
        Streaks.TriangleList.Reset();
        for (; Lit<Embers.Num() && Embers[Lit].Foot.Y<Until; ++Lit)
        {
            const auto& E=Embers[Lit];
            const float H=FMath::Min(E.Heat,1.f);
            const float Long=FVector2f(E.X-E.TailX,E.Y-E.TailY).Size()+7, Wide=2.5f+1.9f*FMath::Min(E.Heat,1.7f);
            const FLinearColor Hot{1+.35f*H,.2f+.72f*H,.02f+.34f*H*H*H,FMath::Min(1.f,H*2.6f)};
            const float Turn=FMath::Atan2(E.Y-E.TailY,E.X-E.TailX), C=cos(Turn), N=sin(Turn);
            auto Corner=[&](FVector2D& At,FVector2D& UV,FLinearColor& Tint,int U,int V) {
                const float A=(U-.5f)*Long, B=(V-.5f)*Wide;
                At={X0+((E.X+E.TailX)/2+A*C-B*N)*K,Y0+((E.Y+E.TailY)/2+A*N+B*C)*K};
                UV=FVector2D(U,V);
                Tint=Hot;
            };
            for (int Half:{0,1})
            {
                auto& T=Streaks.TriangleList.Emplace_GetRef();
                Corner(T.V0_Pos,T.V0_UV,T.V0_Color,0,0);
                Corner(T.V1_Pos,T.V1_UV,T.V1_Color,1,Half);
                Corner(T.V2_Pos,T.V2_UV,T.V2_Color,1-Half,1);
            }
        }
        if (Streaks.TriangleList.Num() && Shows()) Canvas->DrawItem(Streaks);
    };
    auto Billow=[&](const Spillway::PowerStrike& H) {
        if (!H.Kind || !H.Burning(G.Time)) return;
        const float Age=G.Time-H.Since;
        const float At=20*FMath::Pow(FMath::Max(0.f,Age-.012f)/1.15f,1/1.55f);
        const float Turn=FMath::Acos(FMath::Clamp(float(H.Aim.Y),-1.f,1.f));
        const int View=FMath::RoundToInt(4*Turn/PI), Frame=FMath::Min(int(At),19);
        const bool Flip=H.Aim.X<0;
        const auto Face=H.At();
        auto Cell=[&](int F,float Alpha) {
            if (F>19 || Alpha<=0) return;
            DrawTexture(StrikeDust[H.Kind],X0+(Face.X-160)*K,Y0+(Face.Y-165.6f)*K,320*K,240*K,
                (F%10+int(Flip))/10.f,(2*View+F/10)/10.f,Flip ? -.1f : .1f,.1f,{1,1,1,Alpha});
        };
        Cell(Frame,1);
        Cell(Frame+1,FMath::Frac(At));
    };
    struct Actor { Spillway::Point At; int Index; };
    auto HunterScale=[&](int I) {
        return G.Hunters==G.Brutes ? 1.28f : G.Hunters==G.Runners || I>=7 ? .86f : 1.09f;
    };
    Actor Actors[16]={{G.Jack.At,-2},{G.Cat.At,-1}};
    int Count=2;
    for (int I=0; I<(G.StoryRoom ? 10 : 7); ++I)
    {
        const auto& E=G.Mobs[I];
        if (Flow && !G.Hearing) continue;
        if (G.Spores && G.Scattered && G.Pickup[I].X)
        {
            // Only the hunters struck by the cloud leave the ground. The rest bolt.
            bool Flung=G.Scattered&(1<<I);
            auto Toss=G.Tossed(I);
            float U=Toss.Phase, X=Toss.Feet.X, Y=Toss.Feet.Y;
            float Alpha=FMath::Min(1.f,(1-U)*3.8f);
            auto V=Flung ? G.To(G.Pickup[I],G.Mobs[5].At) : G.To(G.Mobs[5].At,G.Pickup[I]);
            Soft(X,Y,108-Toss.Height*.6,45,{.02,.01,.05,Alpha*.84f});
            int Frame=Flung && U ? 10+int(5*U) : int(18*G.Time+3*I)%10;
            Sprite(5,16*Facing(V)+Frame,8,X,Y-Toss.Height,HunterScale(I),
                {1,1,1,Alpha},(V.X<0 ? 29 : -29)*Toss.Height/63);
            continue;
        }
        if (G.Swept(I))
        {
            // The pack has resolved, but a distant hunter waits for the crest.
            auto P=G.Pickup[I];
            auto Ride=G.Carried(I);
            float U=Ride.Phase, X=Ride.Feet.X,Y=Ride.Feet.Y;
            if (U>=1) continue;
            float Scale=I>=7 ? .86f : 1.09f, Alpha=FMath::Min(1.f,(1-U)*3.3f);
            if (!U)
            {
                Soft(X,Y,115,65,{.02,.95,1,.58f});
                Ring(X,Y,49,6,Ink);
                Ring(X,Y,49,3,Ice);
            }
            int Frame=U ? 10+int(6*U) : int(G.Time*8+I*3)%10;
            int Row=Facing(PumpRoom::LengthSq(E.Heading)>.01 ? E.Heading : G.To(P,G.Jack.At));
            float Tilt=(G.FromRight ? 24 : -24)*4*U*(1-U);
            Sprite(5,16*Row+Frame,8,X,Y-Ride.Height,Scale,{I>=7 ? .57f : 1.f,1,1,Alpha},Tilt);
            Splash(X,Y,U*1.4f,1);
            continue;
        }
        if (E.Recoil && !G.Hearing && !(G.Gear==3 && E.Last==0))
        {
            double U=1-E.Recoil/.105;
            float X=E.HitAt.X,Y=E.HitAt.Y-34;
            Soft(X,Y,157,103,{1,.66,.22,float(1-U)});
            for (int J=0; J<8; ++J)
            {
                float A=J*PI/4+.2, D=13+32*U;
                Line(X+D*cos(A),Y+D*sin(A),X+(D+18)*cos(A),Y+(D+18)*sin(A),4*(1-U),White);
            }
        }
        if (E.Fading>0 && !E.Life)
        {
            // Keep the charging body in depth order through its skid.
            if (!I && G.SealStrike)
            {
                double U=std::min(1.,(.56-E.Fading)/.18);
                Actors[Count++]={G.Along(E.At,G.Lane,24*U*(2-U)),I};
                continue;
            }
            float Fade=std::min(1.,E.Fading*3);
            float X=E.At.X,Y=E.At.Y-25*(1-Fade);
            auto Glow=Approach && G.Zone==G.Nursery ? FLinearColor(.86,.29,1,Fade) : FLinearColor(.16,.92,1,Fade);
            Sprite(G.Cap(I) ? 6 : 5,G.Cap(I) ? 14 : 16*Facing(G.To(E.At,G.Jack.At))+14,
                G.Cap(I) ? 1 : 8,X,Y,1,{.65,.86,1,Fade*.72f});
            for (int J=0; J<9; ++J)
            {
                float D=(1-Fade)*95+25;
                Soft(X+D*sin(J*2.4),Y-20-D*(.46+.35*cos(J*2.4)),9,13,Glow);
            }
        }
        if (!E.Life || (G.StoryRoom && !Approach && G.Progress.Stage==Drainage::Cold)) continue;
        auto DrawAt=E.DrawAt();
        float X=DrawAt.X,Y=DrawAt.Y,R=G.Radius(I);
        Actors[Count++]={DrawAt,I};
        if (G.Hearing) continue;
        Soft(X,Y,112,39,Ink);
        if (!I && (G.Rush==G.Aiming || G.Rush==G.Charging))
        {
            Spillway::Point Side{-G.Lane.Y,G.Lane.X};
            auto Mark=[&](auto A,auto B) {
                Line(A.X,A.Y,B.X,B.Y,8,Ink);
                Line(A.X,A.Y,B.X,B.Y,4,{1,.24,.035});
            };
            for (int D : {-1,1})
                Mark(G.Along(E.At,Side,D*G.LaneRadius),G.Along(G.End,Side,D*G.LaneRadius));
            auto Rim=[&](double Angle) {
                auto P=G.Along(G.End,G.Lane,G.LaneRadius*cos(Angle));
                return G.Along(P,Side,G.LaneRadius*sin(Angle));
            };
            for (int J=-9; J<9; ++J)
            {
                auto A=Rim(J*PI/18), B=Rim((J+1)*PI/18);
                Line(A.X,A.Y,B.X,B.Y,4,{1,.24,.035});
            }
            for (double D=24+fmod(G.Time*112,54.); D<G.Gap(E.At,G.End); D+=54)
            {
                auto Tip=G.Along(E.At,G.Lane,D);
                auto Back=G.Along(Tip,G.Lane,-15);
                for (int Sign : {-1,1}) Mark(G.Along(Back,Side,Sign*20),Tip);
            }
        }
        else if (G.Live && I && (E.Pulse<G.Tell(I) || E.Burst>0))
        {
            if (E.Landing.X)
            {
                X=E.Landing.X;
                Y=E.Landing.Y;
            }
            FLinearColor C=!G.Cap(I) ? FLinearColor(1,.23,.06) : FLinearColor(.85,.22,1);
            Ring(X,Y,R,6,Ink);
            Ring(X,Y,R,3,C);
            if (E.Pulse<G.Tell(I)) Ring(X,Y,R*(1-E.Pulse/G.Tell(I)),2,White);
            else { C.A=.48; Soft(X,Y,2*R,1.2f*R,C); }
        }
    }
    // The masonry masks the floor warnings, including a runner landing behind a bed.
    if (G.Zone==G.Nursery) for (int D:{-1,1})
    {
        auto P=G.Island(D);
        float R=G.IslandRadius();
        Soft(P.X,P.Y+15,R*3,R*1.83f,Ink);
        if (G.Choosing())
        {
            Ring(P.X,P.Y,111+5*sin(G.Time*4),4,Gold);
            Soft(P.X,P.Y,250,155,{1,.56,.08,.81f});
        }
        Actors[Count++]={P,-3};
    }
    const double Age=G.Jack.Strike-G.Swing(G.Gear,G.Jack.Power).Contact;
    constexpr double Hold[]={.115,.15,.19,.23};
    const bool Striking=Age>=0 && Age<Hold[G.Gear] && !G.Page;
    const bool Hammer=G.Gear==3 && Striking;
    if (Hammer && G.Infused() && G.Jack.Power)
    {
        // Only Echo hits in every direction. Keep the wave on the deck.
        float U=Age/Hold[3];
        Ring(G.Blow.Origin.X,G.Blow.Origin.Y,224*sqrt(U),8*(1-U),Gold);
    }
    const bool Away=G.Blow.Aim.Y<-.01;
    auto HammerChips=[&]() {
        if (!Hammer || G.Jack.Power || !G.Landed) return;
        float U=Age/.175f;
        if (U>=1) return;
        auto Face=G.Blow.At();
        float Heat=std::max(0.f,1-2*U);
        Soft(Face.X,Face.Y,128,57,{1,.29,.014,.96f*Heat});
        Soft(Face.X,Face.Y-2,68,30,{1,.76,.28,Heat});
        Soft(Face.X,Face.Y-2,32,14,{1,.98,.78,Heat});
        // Short chips leave the striking face in a forward fan. Their tails
        // follow the ballistic arc instead of radiating through the wrist.
        for (int J=0;J<8;++J)
        {
            float T=U*(1+.11f*(J%4));
            if (T>=1) continue;
            float Angle=1.36f*sin(2.4f*J+.43f), Reach=39+8*(J%5);
            auto Chip=[&](float V) {
                float D=Reach*V*(1.68f-.68f*V);
                auto P=G.Blow.At(D*cos(Angle),(D+10)*sin(Angle));
                P.Y-=3+(11+7*(J%3))*4*V*(1-V);
                return P;
            };
            auto P=Chip(T), Q=Chip(std::max(0.f,T-.115f));
            Soft(P.X,P.Y,28,24,{1,.31,.02,.84f*(1-T)});
            Line(Q.X,Q.Y,P.X,P.Y,4.5f-2*T,{1,.48,.06,1-T*T});
            Soft(P.X,P.Y,13,12,{1,.98,.8,1-T*T});
        }
    };
    for (int I : {0,1})
    {
        auto P=Actors[I].At;
        Soft(P.X,P.Y,I ? 78 : 138,I ? 29 : 52,Ink);
        if (G.Hidden) continue;
        Ring(P.X,P.Y,I ? 29 : 39,5,Ink);
        Ring(P.X,P.Y,I ? 29 : 39,2,I ? Ice : Gold);
    }
    if (Staging)
    {
        Actors[Count++]={G.LastBlow.At(),-4};
        Actors[Count++]={G.Blow.At(),-5};
    }
    std::stable_sort(Actors,Actors+Count,[](auto A,auto B){ return A.At.Y<B.At.Y; });
    for (int Index=0; Index<Count; ++Index)
    {
        auto A=Actors[Index];
        Fly(A.At.Y);
        if (A.Index<-3)
        {
            Set->Release();
            Billow(A.Index==-4 ? G.LastBlow : G.Blow);
            continue;
        }
        Stand(A.At);
        if (A.Index==-3)
        {
            auto P=A.At;
            float R=G.IslandRadius();
            View.Enemy(P,1.55,0);
            Detail(0,0,P.X,P.Y-23,R*2.22f,R*2);
            int Frame=G.SporeFrame(P.X<836 ? -1 : 1);
            float Pulse=Frame<0 ? 0.f : FMath::Exp(-Frame*.12f);
            Soft(P.X-17,P.Y-45,86,56,{.97,.15,.84,float(.34+.18*sin(G.Time*3+P.X)+.38*Pulse)});
            if (G.Choosing()) for (int I=0; I<12; ++I)
            {
                float T=fmod(G.Time+I*.43,1.);
                Soft(P.X+53*sin(2.4*I),P.Y-44-69*T,15,21,{1,.69,.15,4*T*(1-T)});
            }
            continue;
        }
        if (A.Index==-2)
        {
            if (Away) HammerChips();
            Hero(G.Jack,G.Gear);
            continue;
        }
        if (A.Index==-1) { Hero(G.Cat,4); continue; }
        const auto& E=G.Mobs[A.Index];
        if (!A.Index && G.SealStrike)
        {
            float Fade=std::min(1.,E.Fading*3), T=.56-E.Fading;
            int Frame=T<.08f ? int((G.Elapsed+T)*30)%10 : 10+std::min(5,int((T-.08f)*19));
            Soft(A.At.X,A.At.Y,118,50,{.016,.006,.005,Fade});
            Sprite(5,16*Facing(G.Lane)+Frame,8,A.At.X,A.At.Y+7*std::min(1.f,T*9),1.42f,{1,.84,.65,Fade});
            continue;
        }
        if (G.Hearing)
        {
            float X=A.At.X,Y=A.At.Y;
            // Only a change of station lifts the boots off the deck.
            const int Frame=G.CustodianPose();
            float Lift=0;
            if (G.Transfer)
            {
                Lift=72*sin(PI*G.Transfer/G.TransferTime);
                for (int J=0;J<9;++J)
                {
                    float U=fmod(1-G.Transfer/G.TransferTime+J/9.,1.);
                    Soft(X+(G.PhaseIndex==1 ? 1 : -1)*U*112,Y-20-U*75,39+42*U,52+51*U,{.66,.9,1,.48f*(1-U)});
                }
            }
            Soft(X,Y,292-Lift,85,Ink);
            for (int Side:{-1,1}) Soft(X+Side*40,Y+3,88-Lift/2,29,Ink);
            if (G.CounterOpen())
            {
                Soft(X,Y-90,312,238,{.12,1,1,float(.38+.1*sin(G.Time*12))});
                Ring(X,Y,115,4,Ice);
            }
            // Eight columns of 384 x 288, with a shared floor pivot at (192,239).
            float Heat=G.CounterOpen() ? 0 : G.PhaseIndex;
            DrawTexture(DrillArt[15],X0+(X-162)*K,Y0+(Y-202-Lift)*K,324*K,243*K,
                (Frame%8)/8.f,(Frame/8)/8.f,.125f,.125f,{1,1-.055f*Heat,1-.09f*Heat,1});
            if (int Spark=G.FurnaceFrame(); Spark>=0)
                DrawTexture(DrillArt[23],X0+(X-240)*K,Y0+(Y-270)*K,480*K,360*K,
                    Spark/16.f,2340.f/2520,1.f/16,180.f/2520);
            if (G.GoldStamp() && Frame==24)
                for (int Side:{-1,1}) Soft(X+Side*125,Y-141,72,70,{1,.67,.17,.42});
            // Throw the sparks out past the hatch. Its shutters show immediately
            // whether the counter has already been spent.
            if (G.CounterHit || E.Recoil)
            {
                float U=G.CounterHit ? 1-G.CounterHit/.48 : 1-E.Recoil/.105;
                FLinearColor Spark=G.CounterHit ? Ice : White;
                Spark.A=1-U;
                float D=31+(G.CounterHit ? 105 : 36)*U;
                for (int J=0;J<10;++J)
                {
                    float Angle=J*PI/5+.15f, End=D+(J%2 ? 24 : 13)*(1-U);
                    float Dx=cos(Angle), Dy=sin(Angle);
                    Line(X+D*Dx,Y-93-Lift+D*Dy,X+End*Dx,Y-93-Lift+End*Dy,4-3*U,Spark);
                }
            }
            // Restore the occluded silhouette without repeating trails,
            // status effects or the ground markers through the machine.
            for (auto P:Bodies)
            {
                if (std::abs(P.X-X)>255 || P.Y<Y-Lift-202) continue;
                P.Tint.A=.7f;
                PoseSprite(P.Sheet,P.Pose,P.X,P.Y,P.Size,P.Tint);
            }
            continue;
        }
        bool Cap=G.Cap(A.Index);
        auto Target=G.Gap(A.At,G.Jack.At)<G.Gap(A.At,G.Cat.At) ? G.Jack.At : G.Cat.At;
        bool Moving=G.Live && !E.Flash && PumpRoom::LengthSq(E.Heading)>.01;
        if (Moving) Target=G.Along(A.At,E.Heading,1);
        if (!A.Index && G.Zone==G.Scales) Target=G.ChargeTarget(Pair);
        int Frame=E.Flash>0 ? 10+int((.46-E.Flash)*13) : int(G.Time*(Moving ? 15 : 8)+A.Index*3)%10;
        if (!A.Index && G.Rush!=G.Idle)
        {
            Target=G.Rush==G.Returning ? G.Origin : G.End;
            if (G.Rush==G.Charging) Frame=int(G.Elapsed*30)%10;
        }
        if (G.Live && Cap && E.Pulse<1) Frame=10+int(6*(1-E.Pulse));
        auto Covers=[&](auto P) {
            return A.At.Y>=P.Y && A.At.Y-P.Y<63 && std::abs(A.At.X-P.X)<61;
        };
        bool Overlap=Cap && (G.Rush==G.Charging || G.Rush==G.Down) && Covers(G.Mobs[0].At);
        bool Stunned=!A.Index && G.Rush==G.Down;
        double Lift=Stunned ? 24*sin(PI*std::min(1.,G.Elapsed/.24)) : 0;
        bool Fast=G.StoryRoom && (A.Index>=7 || (G.Hunters==G.Runners && !Cap));
        float Scale=Stunned ? 1.04f : !G.StoryRoom || Cap ? 1.16f :
            !A.Index ? 1.42f : HunterScale(A.Index);
        if (G.Zone==G.Nursery && G.Live && E.Pulse<G.Tell(A.Index))
        {
            if (Cap)
            {
                float U=1-E.Pulse;
                Scale+=U*(G.Baited ? .35f : .12f);
                Soft(A.At.X,A.At.Y-39,154,92,{1,.27,.88,U*.95f});
            }
            else if (G.Hunters!=G.Mixed)
            {
                double U=1-E.Pulse/G.Tell(A.Index);
                Frame=10+int(5*U);
                double Air=std::min(1.,E.Pulse/(E.Landing.X ? G.Pounce : .45));
                Lift=(E.Landing.X ? 54 : 23)*4*Air*(1-Air);
            }
        }
        float Alpha=1;
        if (G.Waking)
        {
            float U=G.Waking/.58;
            Alpha=FMath::Min(1.f,3*(1-U));
            if (Cap) Lift=U*(75+90*(1-U));
        }
        float Cover=View.Enemy(A.At,Scale,Lift);
        Alpha*=Overlap ? .31f : 1-.27f*Cover;
        auto Tint=Stunned ? FLinearColor(.9,.62,1,Alpha) :
            G.Zone==G.Scales && A.Index ? FLinearColor(.18,.96,2.24,Alpha) :
            Fast && G.Hunters==G.Runners ? FLinearColor(.56,1.55,2.4,Alpha) :
            Fast ? FLinearColor(.57,.84,1,Alpha) : FLinearColor(1,1,1,Alpha);
        Sprite(Cap ? 6 : 5,Cap ? Frame : 16*Facing(G.To(A.At,Target))+Frame,Cap ? 1 : 8,
            A.At.X,A.At.Y-Lift,Scale,Tint);
        if (G.Live && !G.Hidden && E.MaxLife>0 && G.Waking<.4 && (G.Zone!=G.Nursery || Cap || E.Life<E.MaxLife))
        {
            const TGuardValue<bool> Crisp(Interface,true);
            auto Bar=View.Bar(A.At.X,A.At.Y-70*Scale-Lift);
            const float X=X0+(Bar.X-31)*K, Y=Y0+Bar.Y*K;
            DrawRect(Ink,X-2*K,Y-2*K,66*K,11*K);
            DrawRect({.14,.03,.037},X,Y,62*K,7*K);
            DrawRect({.96,.035,.06},X,Y,62*K*E.Life/E.MaxLife,7*K);
        }
        if (E.Flash>0)
            Soft(A.At.X,A.At.Y-25,88,53,{1,.52,.13,float(E.Flash*.68)});
    }
    Fly(1e6);
    if (Staging) Set->Release();
    if (G.Rush==G.Down)
    {
        auto P=G.Mobs[0].At;
        Soft(P.X,P.Y-81,197,113,{.59,.08,1,.72});
        for (int J=0; J<3; ++J)
        {
            double A=G.Elapsed*6+J*2*PI/3;
            float X=P.X+50*cos(A), Y=P.Y-90+14*sin(A);
            Soft(X,Y,39,39,Gold);
            for (int Ray=0; Ray<5; ++Ray)
            {
                double B=Ray*2*PI/5+A*.35;
                Line(X,Y,X+10*cos(B),Y+10*sin(B),4,White);
            }
        }
    }
    // Restore each silhouette once through the entire pack. If Jack
    // rolls over Duchess, her smaller silhouette stays visible through him.
    if (!G.Hearing && (View.ShowJack || View.ShowCat))
    {
        for (bool Cat:{false,true})
        {
            double Show=Cat ? View.ShowCat : View.ShowJack;
            if (Cat && View.ShowJack)
                Show=std::max(Show,View.ShowJack*View.Coverage(G.Jack.At,G.Cat.At,62,65));
            if (!Show) continue;
            for (auto P:Bodies)
                if (Cat==(P.Sheet==4))
                {
                    P.Tint.A=(Cat ? .86f : .81f)*Show;
                    PoseSprite(P.Sheet,P.Pose,P.X,P.Y,P.Size,P.Tint);
                }
        }
    }
    // A blow toward the camera throws the chips in front of the target.
    if (!Away) HammerChips();
    // Anchor the trail to Jack's pose, even on a miss or a shared hit.
    if (Striking && !Hammer)
    {
        double U=Age/Hold[G.Gear], A=atan2(G.Jack.Look.X,G.Jack.Look.Y);
        auto Tip=[&](double R,double Turn,double Lift) {
            auto P=G.Along(G.Jack.At,{sin(A+Turn),cos(A+Turn)},R);
            P.Y-=Lift;
            return P;
        };
        auto Glint=[&](auto P,auto Q,float Width,FLinearColor C) {
            Line(P.X,P.Y,Q.X,Q.Y,Width*(1-.76*U*U),C);
        };
        if (G.Infused() && (G.Jack.Power || !(G.Gear%2)))
        {
            if (G.Gear%2) Ring(G.Jack.At.X,G.Jack.At.Y,224*sqrt(U),8*(1-U),Gold);
            else for (int I=-18; I<18; ++I)
            {
                double R=G.Swing(G.Gear,G.Jack.Power).Reach+60*U;
                Glint(Tip(R,I*.099,29),Tip(R,(I+1)*.099,29),4,Ice);
            }
        }
        if (G.Gear==0 && G.Landed && !G.Jack.Power)
        {
            auto P=Tip(81+U*44,0,61);
            Soft(P.X,P.Y,56,38,{.32,.83,1,float(.7*(1-U))});
            Glint(P,Tip(117+U*29,0,65),5,White);
            Glint(Tip(102+U*30,0,63),Tip(150+U*12,0,68),2,Ice);
        }
        else if (G.Gear==1 && G.Landed && !G.Jack.Power)
        {
            auto P=Tip(85,0,37);
            for (int J=0; J<5; ++J)
            {
                double B=J*2*PI/5+.37, R=18+26*U;
                Spillway::Point Q{P.X+cos(B)*R,P.Y+sin(B)*R-19*U};
                Soft(Q.X,Q.Y,27,27,{.09,.83,1,float(.9*(1-U))});
                Glint(Q,Spillway::Point{Q.X+cos(B)*11,Q.Y+sin(B)*11},5,Ice);
                Glint(Q,Spillway::Point{Q.X+cos(B)*7,Q.Y+sin(B)*7},2,White);
            }
        }
        else if (G.Gear==2)
        {
            auto Sweep=[&](double V){ return Tip(126+U*14,1.13-1.85*V-.42*U,33+42*V); };
            for (int J=0; J<32; ++J)
            {
                auto P=Sweep(J/32.), Q=Sweep((J+1)/32.);
                if (J%3==0) Soft(P.X,P.Y,44,40,{1,.26,.025,float(.4*(1-U))});
                Glint(P,Q,1+8*sin(PI*J/32),{1,.42,.055});
            }
            for (int J=6; J<32; ++J) Glint(Sweep(J/32.),Sweep((J+1)/32.),1+3*sin(PI*J/32),White);
        }
    }
    Interface=true;
    if (G.Hidden && !G.Defeated && !G.Kit && !G.Page) return;
    Marker(G.Jack,false,Gold);
    Marker(G.Cat,true,Ice);
    // The catwalk passes behind the upper-right vignette. Fade just that
    // section of the HUD while either player climbs, including on a split.
    const float Upper=G.StoryRoom && !Approach ? std::clamp((321-std::min(G.Jack.At.Y,G.Cat.At.Y))/93,0.,1.) : 0;
    if (!Upper) DrawTexture(DrillArt[8],L,Top,1672*S,941*S,0,0,1,1);
    else
    {
        auto Banner=[&](float X,float Width,float Alpha) {
            DrawTexture(DrillArt[8],L+X*S,Top,Width*S,160*S,X/1672,0,Width/1672,160.f/941,{1,1,1,Alpha});
        };
        Banner(0,814,1);
        for (int J=0; J<16; ++J) Banner(814+10*J,10,1-Upper*(J+.5f)/16);
        Banner(974,698,1-Upper);
        DrawTexture(DrillArt[8],L,Top+160*S,1672*S,781*S,0,160.f/941,1,781.f/941);
    }
    auto Text=[&](FString Str,float X,float Y,float Size,FLinearColor C) {
        auto* Font=GEngine->GetLargeFont();
        float Width,Height;
        GetTextSize(Str,Width,Height,Font,1);
        float Scale=S*Size/Height;
        if (G.StoryRoom && Y<=100 && X>380 && X<1240)
            Scale=std::min(Scale,S*(876.f-Upper*286)/std::max(1.f,Width));
        float Left=L+S*X-Width*Scale/2, Up=Top+S*Y-Size*S/2;
        PadLabels::Draw(*this,Str,Ink,Left+S,Up+2*S,Font,Scale,true);
        PadLabels::Draw(*this,Str,C,Left,Up,Font,Scale);
    };
    const TCHAR* Names[]={TEXT("Sword"),TEXT("Mace"),TEXT("Greatsword"),TEXT("Warhammer")};
    Text(Names[G.Gear],245,851,30,G.Infused() ? Ice : White);
    Text(Pair ? TEXT("Player 2") : TEXT("AI companion"),1427,851,30,White);
    Text(FString::Printf(TEXT("x%d"),G.Jack.Streak),325,806,27,Gold);
    if (Pair) Text(FString::Printf(TEXT("x%d"),G.Cat.Streak),1347,806,27,Ice);
    Text(FString::Printf(TEXT("x%d"),G.Links),915,853,25,White);
    auto JackPad=PadLabels::For(W.Pads.One.PlayStation);
    auto CatPad=PadLabels::For(W.Pads.Two.PlayStation);
    if (G.Kit || G.Page)
    {
#include "GalleryPanels.inl"
        return;
    }
    if (G.StoryRoom)
        Text(W.Pad ? FString::Printf(TEXT("%s Gear   %s Kit"),JackPad.LB,JackPad.RB) : TEXT("Q Gear    I Kit"),213,904,22,Gold);
    else Text(W.Pad ? FString::Printf(TEXT("%s / %s   Gear"),JackPad.LB,JackPad.RB) : TEXT("Q / E   Gear"),225,904,23,Gold);
    Text(W.Pad ? FString::Printf(TEXT("L3  Sprint    %s  Quick    %s  Power    %s  Roll"),JackPad.X,JackPad.Power,JackPad.B) :
        TEXT("Shift  Sprint    F  Quick    G  Power    Space  Roll"),547,904,21,White);
    if (Pair || W.Pads.Two.Device)
    {
        Text(Pair ? FString::Printf(TEXT("L3   Sprint     %s   Pounce     %s   Dodge"),CatPad.X,CatPad.B) :
            TEXT("Use controller 2 to play as Duchess"),1137,904,23,White);
        Text(FString::Printf(TEXT("%s   %s"),CatPad.Menu,Pair ? TEXT("Leave") : TEXT("Join")),1463,904,23,Ice);
    }
    else if (W.Pads.One.Device)
    {
        Text(TEXT("J   Start co-op"),1058,904,23,Ice);
        Text(TEXT("In co-op, Jack moves to the keyboard"),1360,904,22,White);
    }
    else Text(TEXT("For co-op, connect a controller"),1270,904,23,White);
    Text(G.Together ? TEXT("Team stun!") : TEXT("Teamwork"),836,919,22,Ice);
    if (G.StoryRoom)
    {
#include "GalleryHUD.inl"
        return;
    }
    Text(W.Pad ? FString::Printf(TEXT("%s    Reset       %s    Rooms"),JackPad.Y,JackPad.Menu) :
        TEXT("R    Reset       Tab    Rooms"),1475,86,23,White);
    Text(W.Pad ? TEXT("D-pad down    Hide HUD") : TEXT("H    Hide HUD"),163,86,23,White);
    Text(FString::Printf(TEXT("Borrowed gear    /    Knockouts    %d"),G.Knockouts),836,50,26,Gold);
    Text(G.Rush==G.Down ? TEXT("Crossfire!") : G.Rush==G.Aiming ? TEXT("Lead the charge into a purple pulse.") :
        Pair ? TEXT("Hit the same target together to stun the room.") :
        TEXT("Empty the red bars. Targets get back up."),836,86,24,White);
}
