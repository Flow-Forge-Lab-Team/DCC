#include "SnowScene.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"

using FBeat = SnowRescue::Beat;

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
    UGameplayStatics::PlaySound2D(this,Road,.3f);
}

void ASnowWalker::Tick(float Delta)
{
    Super::Tick(Delta);
    auto* PC = Cast<APlayerController>(Controller);
    if (!PC) return;
    const double Dt = FMath::Min(Delta,.08f);
    Clock += Dt;
    auto Press = [PC](FKey K){ return PC->WasInputKeyJustPressed(K); };
    auto Down = [PC](FKey K){ return double(PC->IsInputKeyDown(K)); };
    auto Stick = [PC](FKey K){
        double V = PC->GetInputAnalogKeyState(K);
        return FMath::Abs(V) > .2 ? V : 0.;
    };
    double SX = Stick(EKeys::Gamepad_LeftX), SY = Stick(EKeys::Gamepad_LeftY);
    if (SX || SY || Press(EKeys::Gamepad_FaceButton_Bottom) || Press(EKeys::Gamepad_FaceButton_Left)) Pad = true;
    if (Down(EKeys::W) || Down(EKeys::S) || Down(EKeys::A) || Down(EKeys::D) || Press(EKeys::E) || Press(EKeys::F)) Pad = false;
    if (Press(EKeys::Escape)) FPlatformMisc::RequestExit(false);
    if (Press(EKeys::R) || Press(EKeys::Gamepad_FaceButton_Top))
    {
        Story = {};
        Tracks.Reset();
    }
    else
    {
        const auto Before = Story;
        Story.Advance(Dt, Down(EKeys::D)-Down(EKeys::A)+SX, Down(EKeys::S)-Down(EKeys::W)-SY,
            Press(EKeys::E)||Press(EKeys::Gamepad_FaceButton_Bottom),
            Press(EKeys::F)||Press(EKeys::Gamepad_FaceButton_Left));
        if (Before.Stage == FBeat::Jump && Story.Stage == FBeat::Safe)
            UGameplayStatics::PlaySound2D(this,LandSound,.62f);
        if (Story.Opening && Story.Time > SnowRescue::Stairs &&
            int((Story.Time-SnowRescue::Stairs)*4) > int((Before.Time-SnowRescue::Stairs)*4))
            UGameplayStatics::PlaySound2D(this,StepSound,.32f,.89f);
        int Step = int(Story.Distance/76);
        if (Step > int(Before.Distance/76))
        {
            double A = Story.Facing*PI/4, Side = Step%2 ? 12. : -12.;
            if (Tracks.Num() == 26) Tracks.RemoveAt(0);
            Tracks.Emplace(Story.X-Side*sin(A),Story.Y+.58*Side*cos(A),Story.Facing*45.);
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
        if (Story.Time < 2.79) return;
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
        Key(EKeys::A,false); Key(EKeys::R,true); break;
    case 10:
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
    if (!FFileHelper::LoadFileToArray(Shadows,*(Folder/TEXT("Shadows.bin"))) || Shadows.Num()!=128*ShadowStride)
        UE_LOG(LogTemp,Fatal,TEXT("Missing or invalid rescue shadow poses"));
    for (auto Name : {TEXT("Court"), TEXT("Jack"), TEXT("Duchess"), TEXT("Voice"), TEXT("Soft"), TEXT("Lines")})
    {
        const FString File = Folder/(FString(Name)+TEXT(".png"));
        FImage Image;
        if (!FImageUtils::LoadImage(*File,Image)) UE_LOG(LogTemp,Fatal,TEXT("Missing illustration %s"),Name);
        // Filter fine ink and whiskers before drawing the cat at 70–112 pixels.
        if (FString(Name) == TEXT("Duchess")) FImageCore::ResizeImageInPlace(Image,288,288);
        if (FString(Name) == TEXT("Voice")) FImageCore::ResizeImageInPlace(Image,640,640);
        auto* T = FImageUtils::CreateTexture2DFromImage(Image);
        if (!T) UE_LOG(LogTemp,Fatal,TEXT("Missing painted asset %s"),Name);
        Art.Add(T);
    }
}

void ASnowHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* P = Cast<ASnowWalker>(GetOwningPawn());
    if (!P || !Canvas || Art.Num() != 6) return;
    const auto& R = P->Story;
    const double T = P->Clock;
    const auto Stage = R.Stage;
    const bool Safe = Stage == FBeat::Safe;
    const bool Calling = Stage == FBeat::Calling;
    const bool Jump = Stage == FBeat::Jump;
    const bool Reaching = Stage == FBeat::Reaching;
    const float S = FMath::Min(Canvas->SizeX/1672.f,Canvas->SizeY/941.f);
    const float X0 = (Canvas->SizeX-1672*S)*.5f, Y0 = (Canvas->SizeY-941*S)*.5f;
    const FLinearColor White = FLinearColor::White, Ink(.006,.005,.018,.96), Gold(1,.48,.11);
    auto Tile = [&](int Index,float X,float Y,float W,float H,FLinearColor Color,
                    float U=0,float V=0,float DU=1,float DV=1,float Angle=0) {
        DrawTexture(Art[Index],X0+S*X,Y0+S*Y,S*W,S*H,U,V,DU,DV,Color,BLEND_Translucent,
            1,false,Angle,FVector2D(.5,.5));
    };
    auto Box = [&](float X,float Y,float W,float H,FLinearColor C) {
        DrawRect(C,X0+S*X,Y0+S*Y,S*W,S*H);
    };
    auto Soft = [&](float X,float Y,float W,float H,FLinearColor C,float Angle=0) {
        Tile(4,X-W/2,Y-H/2,W,H,C,0,0,1,1,Angle);
    };
    auto Hint = [&](const TCHAR* Label,float X,float Y) {
        auto* Font = GEngine->GetLargeFont();
        float W,H;
        GetTextSize(Label,W,H,Font,1);
        const float Scale = 29.f/FMath::Max(H,1.f);
        W *= Scale;
        Box(X-W/2-21,Y-24,W+42,48,Ink);
        Box(X-W/2-21,Y-24,3,48,Gold);
        DrawText(Label,White,X0+S*(X-W/2),Y0+S*(Y-15),Font,Scale*S);
    };

    DrawRect(FLinearColor::Black,0,0,Canvas->SizeX,Canvas->SizeY);
    Tile(0,0,0,1672,941,White);
    Soft(412,326,252,252,{1,.48,.09,float(.14+.035*sin(4*T))});
    for (const auto& Mark : P->Tracks)
    {
        Soft(Mark.X+1,Mark.Y+3,36,16,{.92,.78,.68,.46},Mark.Z);
        Soft(Mark.X,Mark.Y,36,17,{.065,.038,.13,.72},Mark.Z);
    }
    // The opening is skippable. Keep the actual spawn on the playable snow.
    const double Entry = FMath::Clamp((R.Time-R.Stairs)/(R.Arrival-R.Stairs),0.,1.);
    const float X = R.Opening ? -46+330*Entry : R.X;
    const float Y = R.Opening ? 145+563*Entry : R.Y;
    const int Facing = R.Opening ? 1 : R.Facing;
    if (!R.Opening && R.Free() && !Safe && !R.CanCatch())
    {
        float GX = R.Branch()-66;
        for (int I=0; I<28; ++I)
        {
            double A = I*PI/14+.19*T;
            Soft(GX+62*cos(A),554+29*sin(A),13,9,{1,.67,.19,float(.6+.22*sin(T*3))});
        }
    }
    // The atlas contains a full stride, a raised hand and two stages of crouch.
    int Cell = R.Moving ? 1+int(R.Distance*10/152)%10 : 0;
    if (R.Opening) Cell = 1+int(Entry*38)%10;
    if (Calling) Cell = R.Time < .14 || R.Time > 1.42 ? 14 : 15;
    if (Reaching) Cell = R.Time < .12 ? 0 : 11+FMath::Min(2,int((R.Time-.12)*6));
    if (Jump) Cell = R.Time < .27 ? 13 : (R.Time < .39 ? 12 : (R.Time < .49 ? 11 : 0));
    float Breath = R.Opening || R.Moving || !R.Free() ? 0 : 1.4f*sin(2.6*T);
    if (!R.Opening || R.Time >= R.Stairs)
    {
        // Project from the warm lamp. Broaden the penumbra with height and
        // keep the sole contact tight, including during the lifted foot phase.
        const float DX = X-412, DY = Y-578;
        const float Range = FMath::Sqrt(DX*DX+4*DY*DY);
        const float CastScale = 1.45f/FMath::Max(300.f,Range);
        float Strength = FMath::Clamp(1.3f-Range/860.f,.23f,1.f);
        if (R.Opening) Strength *= FMath::Clamp((Y-565)/95.f,0.f,1.f);
        Soft(X,Y+2,123,33,{.032,.018,.08,.46});
        const uint8* PoseData = Shadows.GetData()+(16*Facing+Cell)*ShadowStride;
        for (int I=0; I<ShadowStride; I+=4)
        {
            float H = PoseData[I+2], D = 3.2f*PoseData[I+3]+H*.18f;
            float SX = X+1.28f*(PoseData[I]-128)+DX*CastScale*H;
            float SY = Y+.558f*(PoseData[I+1]-128)+DY*CastScale*H;
            float Alpha = H==0 ? .68f : Strength*(.30f-.00115f*H);
            Soft(SX,SY,D,D*.46f,{.026,.015,.085,Alpha});
        }
        Tile(1,X-128,Y-259-Breath,256,320,White,Cell/16.f,Facing/8.f,1/16.f,1/8.f);
    }

    // A seated height of 56 pixels from paws to ears against about 220 for Jack.
    const double A = Jump ? FMath::Min(R.Time/.63,1.) : 0.;
    const float Perch = R.Branch();
    float CX = Perch, CY = 281-(Perch-886)*.105f;
    int Pose = 0;
    if ((Calling && R.Time > .34) || (Reaching && R.Time > .37) || fmod(T,6.) > 5.44) Pose = 1;
    float Size = Pose ? 100 : 80;
    // Out of the open sash first, then settle and turn to watch the stairs.
    const bool Outward = R.Opening && R.Time < 1.48;
    if (Outward)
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
        float Shoulder = X + (R.Facing>=2 && R.Facing<=5 ? 30 : -30);
        float Bob = R.Moving ? 2.5f*FMath::Abs(sin((Cell-1)*PI/5)) : Breath;
        CX += (Shoulder-CX)*A;
        CY += (Y-169-Bob-CY)*A-145*A*(1-A);
        Pose = 2;
        Size = 109;
        if (Safe || A > .91)
        {
            CX = Shoulder;
            CY = Y-169-Bob;
            Pose = 3;
            Size = 70;
        }
    }
    else
    {
        Soft(CX+9,CY-1,85,16,{.035,.017,.08,.55});
        Soft(CX-3,CY,49,9,{.025,.01,.06,.88});
        if (Calling)
        {
            double Hop = FMath::Clamp((R.Time-.55)/.92,0.,1.);
            CY -= 22*sin(PI*Hop);
        }
    }
    if (Pose == 3) Soft(CX,CY+13,60,23,{.025,.01,.06,.78});
    // Pivot on paws, then the chest in flight, then the shoulder.
    const float PivotX[] = {.49f,.48f,.38f,.49f};
    const float PivotY[] = {.714f,.69f,.45f,.58f};
    float Anchor = Outward ? 1-PivotX[Pose] : PivotX[Pose];
    Tile(2,CX-Anchor*Size,CY-PivotY[Pose]*Size,Size,Size,White,
        (Pose%2+int(Outward))*.5f,Pose/2*.5f,Outward ? -.5f : .5f,.5);

    for (int I=1; I<=155; ++I)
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
    if (R.Opening) return;
    if (R.Free() && !Safe && !R.Near())
    {
        Hint(TEXT("Bring Duchess down"),276,79);
        if (R.Distance < 155) Hint(P->Pad ? TEXT("Left stick   Move") : TEXT("W A S D    Move"),835,867);
    }
    else if (!Safe || R.Time < 3.2)
    {
        const int Line = Safe ? 4 : Reaching || Jump ? 3 : Calling ? 1 : R.Called ? 2 : 0;
        Box(0,739,1672,202,Ink);
        Box(0,739,1672,2,Gold);
        Tile(3,5,575,366,366,White);
        Tile(5,396,748,945,59,White,0,5.f/6,1,1.f/6);
        Tile(5,396,801,1260,79,White,0,Line/6.f,1,1.f/6);
        if (R.Free() && !Safe)
        {
            if (!R.Called)
                Hint(R.CanCatch() ? (P->Pad ? TEXT("A   Coax      X   Reach") : TEXT("E   Coax      F   Reach"))
                                   : (P->Pad ? TEXT("A   Coax    /    Move closer to reach") : TEXT("E   Coax    /    Move closer to reach")),837,692);
            else
                Hint(R.CanCatch() ? (P->Pad ? TEXT("A   Catch Duchess") : TEXT("E   Catch Duchess"))
                                   : TEXT("Stand in the light beneath her"),837,692);
        }
    }
    if (Safe) Hint(P->Pad ? TEXT("Duchess is safe     Y   Replay") : TEXT("Duchess is safe     R   Replay"),276,79);
    P->Painted = true;
}
