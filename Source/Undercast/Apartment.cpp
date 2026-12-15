#include "Apartment.h"
#include "ApartmentSet.h"
#include "RenderCounters.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/RectLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace
{
using namespace Apartment;
void Clock(FSet& Set)
{
    auto* Rubber = Set.Finish(0x0f1013,.52);
    auto* Shell = Set.Finish(0x353134,.31);
    Set.Case(Shell,{0,-6,4.8},{4.2,8.7,4.4},1.1);
    Set.Case(Set.Finish(0x735c49,.32),{-4.21,-6,4.8},{.08,8.21,3.96},.82);
    Set.Case(Rubber,{-4.3,-6,4.8},{.12,8.08,3.84},.7);
    Set.Case(Set.Finish(0x100e11,.36),{-4.43,-6,4.8},{.05,7.73,3.5},.54);
    auto* Trim = Set.Batch(Set.Cube,Rubber,true);
    for (double S : {-1,1})
    {
        Place(Trim,{0,-6+S*6,.21},{6,1.4,.42});
        Place(Trim,{0,-6+S*5,9.32},{2,1.3,.27});
    }
    Place(Trim,{0,-6,9.37},{2,6,.36});
    for (int I=0; I<16; ++I) Place(Trim,{I*.31-2.3,2.74,5},{.14,.09,4.7});
    // Power lead snakes behind the case and along the sash.
    Set.Surface(Rubber,12,64,[](int I, int J) {
        const double A = I*2*PI/12;
        const double X = 7.7 + 1.8*FMath::Sin(J*.17);
        return FVector(X+.19*FMath::Cos(A),-7-J*.62,.2+.19*FMath::Sin(A));
    });
    auto* Badge = Set.Batch(Set.Cube,Set.Finish(0x9b8e74,.26));
    for (int I=-2; I<=2; ++I)
        Place(Badge,{-4.5,-6+I*.18,2.35},{.04,.09,.13+.08*(2-FMath::Abs(I))});
    auto* On = Set.Batch(Set.Cube,Set.Finish(0xff680b,.35,1.7));
    auto* Off = Set.Batch(Set.Cube,Set.Finish(0x261b1b,.28));
    Place(Set.Batch(Set.Sphere,Set.Finish(0xff5a0a,.3,.48)),{-4.51,-12.27,6.59},{.08,.14,.14});
    auto Digit = [&](double Y, int Mask) {
        for (int I=0; I<7; ++I)
        {
            const bool Bar = I%3==0;
            const double Z = Bar ? 1.65-I*.55 : (I<3?.825:-.825);
            const double Offset = Bar ? 0 : (I%3==1?-.86:.86);
            Place((Mask & (1<<I)) ? On : Off,{-4.51,Y+Offset+Z*.08,5+Z},
                Bar ? FVector(.035,1.43,.195) : FVector(.035,.195,1.36),
                FRotator(0,0,Bar?0:4.57));
        }
    };
    Digit(-10.1,0b1011101);
    Digit(-6,0b0100100);
    Digit(-2.95,0b0100101);
    for (int S : {-1,1}) Place(On,{-4.51,-8+S*.046,5+S*.59},{.04,.26,.26});
}

void Mug(FSet& Set)
{
    auto* Glaze = Set.Finish(0x244b49,.21);
    auto* Slip = Set.Finish(0xc1a98a,.23);
    const FVector Base(2,9,0);
    auto Turn = [&](UMaterialInterface* M, TArray<FVector2D> Profile) {
        Set.Surface(M,96,Profile.Num()-1,[&](int I,int J) {
            const double A = I*2*PI/96;
            const double R = Profile[J].X, Z = Profile[J].Y;
            return Base+FVector(R*FMath::Cos(A),R*FMath::Sin(A),Z);
        });
    };
    Turn(Slip,{{3.3,0},{3.6,.04},{3.67,.32},{3.67,.65}});
    Turn(Glaze,{{3.67,.65},{3.91,.72},{4.03,.94},{4.08,1.32},{4.25,8.75}});
    Turn(Slip,{{4.25,8.75},{4.28,10.35},{4.24,10.5},{4.09,10.57},{3.94,10.48},{3.9,10.35},{3.82,1.4}});
    Turn(Set.Finish(0x24120c,.12),{{3.91,9.1},{3.83,9.02},{.001,9.02}});
    Set.Surface(Glaze,24,46,[&](int I,int J) {
        const double A = I*2*PI/24, B = (J/46.-.5)*3.52;
        const double R = .57+.18*FMath::Pow(FMath::Abs(J/23.-1),6.);
        return Base+FVector(R*FMath::Cos(A),4.27+(3.15+R*FMath::Sin(A))*FMath::Cos(B),
            5.65+(3.22+R*FMath::Sin(A))*FMath::Sin(B));
    });
}

void Window(FSet& Set, FRandomStream& Random)
{
    auto* Oak = Set.Batch(Set.Cube,Set.Finish(0x76523b,.46,0,true),true);
    Place(Oak,{1,-44,-2},{29,252,4});
    Place(Oak,{15,-44,-51},{16,252,94});
    Place(Oak,{-13.4,-44,-1.1},{.6,252,1.8});
    Place(Oak,{15,-44,2.45},{5,252,4.9});
    Place(Oak,{12.4,-44,3.85},{.7,252,1.4});
    for (double Y : {-170,82})
    {
        Place(Oak,{10,Y,71},{13,7,146});
        Place(Oak,{5,Y,71},{4,8,150});
    }
    for (double Y : {-107,-44,19}) Place(Oak,{15,Y,73},{5,3,137});
    Place(Oak,{10,-44,140},{16,264,7});
    Place(Oak,{5,-44,144},{4,278,5});
    Place(Oak,{15,-44,66},{5,252,5});
    Place(Set.Batch(Set.Cube,Set.Glass),{16,-44,72},{.32,252,136});
    auto* Frost = Set.Batch(Set.Sphere,Set.Finish(0x7795b2,.74,.038));
    for (int I=0; I<128; ++I)
        Place(Frost,{22,Random.FRandRange(-167,79),3},{11,Random.FRandRange(4,13),Random.FRandRange(3.7,5.2)});

    // Distant apartments, streetlights and scattered reflections behind the snow.
    Place(Set.Batch(Set.Cube,Set.Finish(0x243453,.9,.21)),{960,0,0},{10,3300,2400});
    auto* Tungsten = Set.Batch(Set.Cube,Set.Finish(0xffb469,.45,.19));
    auto* Blue = Set.Batch(Set.Cube,Set.Finish(0x658ab0,.45,.08));
    for (int I=-11; I<=9; ++I)
        for (int J=-2; J<=2; ++J)
            if (Random.FRand() < .62)
            {
                auto* Pane = Random.FRand()<.45 ? Tungsten : Blue;
                for (int Side : {-1,1})
                    for (int Row : {-1,1})
                        Place(Pane,{915,I*167.0+Side*15,J*217.0+24+Row*18},{5,26,32});
            }
    auto* Haze = Set.Batch(Set.Sphere,Set.Finish(0xffb87a,.5,.56));
    for (int I=0; I<32; ++I)
    {
        double D = Random.FRandRange(2,7);
        Place(Haze,{650,Random.FRandRange(-550,120),Random.FRandRange(-140,50)},{D,D,D});
    }
    auto* Lamps = Set.Batch(Set.Sphere,Set.Finish(0xff9544,.3,7.2));
    Place(Lamps,{358,-220,38},{11,11,8});
    Place(Lamps,{510,-30,51},{9,9,7});
    Place(Lamps,{376,-131,44},{8,8,6});
    auto* Iron = Set.Batch(Set.Cube,Set.Finish(0x414653,.6,.09));
    for (FVector P : {FVector(358,-220,38), FVector(510,-30,51),FVector(376,-131,44)})
    {
        Place(Iron,P+FVector(0,22,-130),{4,4,274});
        Place(Iron,P+FVector(0,11,6),{3,25,3});
        Place(Iron,P+FVector(0,0,4),{15,15,3});
    }
    // Bare limbs on the route out. Keep the two macro sightlines clear.
    auto* Bark = Set.Batch(Set.Cube,Set.Finish(0x413632,.8,.12));
    TFunction<void(FVector,FVector,int)> Limb = [&](FVector P, FVector D, int Depth) {
        const double R = .19*Depth*Depth;
        Place(Bark,P+D*.5,{D.Size()+R,R,R},D.Rotation());
        if (Depth>1)
            for (int Sign : {-1,1})
                Limb(P+D,D.RotateAngleAxis(Sign*Random.FRandRange(12,46),FVector::ForwardVector)
                    *.71 + FVector(Random.FRandRange(-12,12),0,0),Depth-1);
    };
    Limb({173,-241,-174},{-5,31,123},7);
    Limb({168,-210,-51},{-6,89,47},6);
}
}

AApartment::AApartment()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Sill")));
    Lens = CreateDefaultSubobject<UCameraComponent>(TEXT("Insert"));
    Lens->SetupAttachment(RootComponent);
}

namespace
{
struct FFraming
{
    FVector Eye, Aim;
    float Fov, Aperture;
    const TCHAR* Name;
};
constexpr int32 RoomViews = 7;
const FFraming Views[] = {
    {{-339,117,6},{-88,-114,-9},64,1.45,TEXT("ApartmentWide")},
    {{-68,24,13},{0,0,6.8},39,2.8,TEXT("Sill")},
    {{-38,-21,10},{-4.5,-6,4.9},34,3.4,TEXT("Clock")},
    {{-81,-410,38},{-126,-587,6},86,4,TEXT("Kitchen")},
    {{-131,100,22},{-222,-103,-32},72,4,TEXT("Reverse")},
    {{-284,184,53},{-309,365,-15},86,4,TEXT("Bedroom")},
    {{-128,172,53},{-46,282,-9},85,4,TEXT("Bath")},
    {{-135,19,15},{-51,-36,12},43,3.5,TEXT("Duchess")},
    {{-101,3,21},{-51,-36,19},33,5.6,TEXT("Eyes")},
    {{-84,-2,8},{-49,-37,-3.1},34,6.3,TEXT("Paws")},
    {{-206,57,10},{-57,-41,4},48,2.2,TEXT("Sofa")},
    {{-153,-116,22},{-85,-150,21},39,3.8,TEXT("Jack")},
    {{-177,-140,15},{-124,-136,-22},30,5.2,TEXT("Hand")},
    {{-249,-41,22},{-74,-98,6},52,3.1,TEXT("Pair")},
};
}

void AApartment::Frame(int Index)
{
    if (auto* PC = Cast<APlayerController>(Controller); PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    View = Index;
    const auto& V = Views[View];
    Lens->SetRelativeLocationAndRotation(V.Eye,(V.Aim-V.Eye).Rotation());
    Lens->SetFieldOfView(V.Fov);
    auto& Post = Lens->PostProcessSettings;
    Post.bOverride_DepthOfFieldEnabled = Post.DepthOfFieldEnabled = true;
    Post.bOverride_DepthOfFieldFocalDistance = Post.bOverride_DepthOfFieldFstop = true;
    Post.DepthOfFieldFocalDistance = (V.Aim-V.Eye).Size();
    Post.DepthOfFieldFstop = V.Aperture;
    Post.bOverride_VignetteIntensity = true;
    Post.VignetteIntensity = .47;
    Post.bOverride_ColorSaturation = true;
    Post.ColorSaturation = FVector4(1,1,1,.85);
    Post.bOverride_AmbientOcclusionRadiusInWS = Post.AmbientOcclusionRadiusInWS = true;
    Post.bOverride_AmbientOcclusionIntensity = Post.bOverride_AmbientOcclusionRadius = true;
    Post.AmbientOcclusionIntensity = 1.25;
    Post.AmbientOcclusionRadius = 28;
}

void AApartment::BeginPlay()
{
    Super::BeginPlay();
    Frame(0);
#if !UE_BUILD_SHIPPING
    int32 Shot = 0;
    if (FParse::Param(FCommandLine::Get(),TEXT("PortraitTest"))) Frame(RoomViews);
    else if (FParse::Value(FCommandLine::Get(),TEXT("Portrait="),Shot) &&
             Shot >= 1 && Shot <= UE_ARRAY_COUNT(Views)-RoomViews)
        Frame(RoomViews-1+Shot);
#endif
    FSet Set{*this};
    FRandomStream Random(217);
    if (!Set.Master || !Set.Glass || !Furnish(Set) || !SeatCast())
    {
        UE_LOG(LogTemp,Error,TEXT("Missing apartment materials or cast. Build the staged project with scripts/mac."));
        if (FParse::Param(FCommandLine::Get(),TEXT("ApartmentTest")))
            FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    auto Sound = [&](const TCHAR* Name, FVector P, float Volume) {
        auto* Loop = LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Apartment/Surfaces/%s.%s"),Name,Name));
        if (!Loop || !Loop->bLooping) return false;
        auto* Audio = NewObject<UAudioComponent>(this);
        Audio->SetupAttachment(RootComponent);
        Audio->SetRelativeLocation(P);
        Audio->SetSound(Loop);
        Audio->SetVolumeMultiplier(Volume);
        FSoundAttenuationSettings Attenuation;
        Attenuation.AttenuationShapeExtents = FVector(75);
        Attenuation.FalloffDistance = 610;
        Audio->SetAttenuationOverrides(Attenuation);
        Audio->RegisterComponent();
        Audio->Play();
        return true;
    };
    StreetStart = GetWorld()->GetTimeSeconds();
    if (!Sound(TEXT("Motor"),{-222,-465,-60},.085) || !Sound(TEXT("Street"),{49,-10,10},.17))
    {
        UE_LOG(LogTemp,Error,TEXT("Missing apartment room tone"));
        if (FParse::Param(FCommandLine::Get(),TEXT("ApartmentTest")))
            FPlatformMisc::RequestExitWithStatus(false,1);
    }
    Clock(Set);
    Mug(Set);
    Window(Set,Random);
    auto* Flake = Set.Finish(0xc7e6ff,.7,.48);
    for (int I=0; I<2; ++I)
    {
        auto* Layer = Set.Batch(Set.Cube,Flake);
        for (int J=0; J<1800; ++J)
        {
            const double X = Random.FRandRange(24,250);
            const double D = Random.FRandRange(.07,I ? .36 : .21);
            Place(Layer,{X,Random.FRandRange(-178-X*1.3,90+X*.6),Random.FRandRange(0,170)},{D,D,D*1.17},FRotator(0,0,J*37));
        }
        Snow.Add(Layer);
    }
    auto Light = [&](FVector P, FVector Aim, uint32 RGB, float Power, float Width, float Height, float Range, bool Shadows) {
        auto* L = NewObject<URectLightComponent>(this);
        L->SetupAttachment(RootComponent);
        L->SetRelativeLocationAndRotation(P,(Aim-P).Rotation());
        L->SetIntensityUnits(ELightUnits::Lumens);
        L->SetIntensity(Power);
        L->SetSourceWidth(Width);
        L->SetSourceHeight(Height);
        L->SetLightColor(Color(RGB));
        L->SetAttenuationRadius(Range);
        L->SetCastShadows(Shadows);
        if (!Shadows) L->SetSpecularScale(.15);
        L->RegisterComponent();
        return L;
    };
    // Sources, then local bounce. Ranges keep the amber and blue pools separate.
    Light({-101,-510,74},{-102,-399,-43},0xffb068,21,26,20,680,true);
    Light({-88,-569,35},{-98,-649,-8},0xffbd73,5,93,21,209,true);
    Light({-95,-463,42},{-171,-157,-67},0xffac61,13,66,139,530,true);
    Light({10,-89,66},{-115,-85,-34},0xa2c8ff,10,117,62,450,true);
    Light({-220,-93,143},{-180,-116,-87},0xead4c3,7.5,242,161,492,false);
    Light({-386,70,47},{-70,-191,20},0x9eafcd,5.6,115,115,590,false);
    Light({-354,-496,100},{-387,-565,-48},0xffc17f,14,46,46,284,false);
    Light({-217,410,-4},{-315,383,-29},0xffbf81,4,22,18,357,true);
    Light({-313,265,138},{-302,368,-57},0x92b2d2,11,93,103,367,false);
    Light({-63,233,121},{-69,321,-45},0xbfd3ea,7,67,40,301,true);
    Light({-21,-46,26},{0,0,4},0xffbb76,.74,9,16,83,true);
    Light({-36,-10,21},{0,0,4},0xffdbb8,.18,40,27,78,false);
    Light({-176,-577,114},{-156,-564,-69},0xffce9b,9,134,103,264,false);
    Light({-213,-276,44},{-199,-376,36},0xffbd77,1.6,73,75,196,false);
    Light({-130,-239,56},{-35,-242,49},0xffc383,2,66,83,205,false);
    Light({12,21,36},{0,0,4},0xa0c3ff,.55,24,11,98,true);
    Light({-335,-188,56},{-419,-86,-44},0x92a5c1,2,73,105,210,false);
    Light({-129,-97,42},{-79,-149,17},0xffdaa8,.64,38,45,139,true);
    Light({-111,-205,32},{-78,-147,22},0x517fff,1.22,26,34,115,false);
    Light({-165,-154,9},{-115,-126,-23},0xffdaac,.5,41,34,97,false);
    Bounce = Light({-137,-44,32},{-51,-36,17},0xb4d1ff,1.65,66,57,155,false);
    Bounce->SetSpecularScale(.72);
    Light({-85,6,38},{-51,-36,17},0xffe2c3,1.15,46,33,116,false)->SetSpecularScale(.55);
    Light({-64,-10,9},{-46,-35,-3},0xffe3ce,.105,21,14,56,false);
    Light({-38,-101,38},{-47,-38,16},0xffc38d,.75,14,44,105,false);
    Light({-36,236,81},{-18,245,-34},0xffddac,3,51,19,196,false);
    TV = Light({-258,-108,-6},{-70,-64,-24},0x84b7ff,8,85,48,460,true);
    TV->SetSpecularScale(.055);
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("ApartmentTest"))) Start = FPlatformTime::Seconds();
#endif
}

void AApartment::Tick(float Delta)
{
    Super::Tick(Delta);
    auto* PC = Cast<APlayerController>(Controller);
    if (PC && PC->WasInputKeyJustPressed(EKeys::Escape)) FPlatformMisc::RequestExit(false);
    if (!TV) return;
    const double T = GetWorld()->GetTimeSeconds();
    for (int I=0; I<Snow.Num(); ++I)
        Snow[I]->SetRelativeLocation({0,8*FMath::Sin(T*.64+I),150-FMath::Fmod(T*(19+12*I)+170*I,340.)});
    Perform(T-StreetStart);
    Bounce->SetIntensity(1.65+.31*FMath::Sin(T*2.4)+.11*FMath::Sin(T*5.9));
    TV->SetIntensity(8+1.5*FMath::Sin(T*2.4)+.75*FMath::Sin(T*5.9)+.23*FMath::Cos(T*14));
#if !UE_BUILD_SHIPPING
    if (!PC) return;
    Inspect(*PC,Delta);
    if (Start > 0) Exercise(*PC);
#endif
}

#if !UE_BUILD_SHIPPING
void AApartment::Inspect(APlayerController& PC, float Delta)
{
    auto Press = [&](FKey K){ return PC.WasInputKeyJustPressed(K); };
    if (Press(EKeys::SpaceBar) || Press(EKeys::Gamepad_FaceButton_Bottom) || Press(EKeys::R))
    {
        Flying = false;
        Frame(Press(EKeys::R) ? 0 : (View+1)%UE_ARRAY_COUNT(Views));
        return;
    }
    if (Press(EKeys::F) || Press(EKeys::Gamepad_FaceButton_Top))
    {
        Flying = !Flying;
        if (!Flying) Frame(View);
        else
        {
            Lens->PostProcessSettings.DepthOfFieldEnabled = false;
            Lens->SetFieldOfView(74);
        }
        return;
    }
    if (!Flying) return;
    auto Axis = [&](FKey K) { return PC.GetInputAnalogKeyState(K); };
    auto Stick = [&](FKey K) { float V=Axis(K); return FMath::Abs(V)>.15f ? V : 0.f; };
    auto Key = [&](FKey K){ return PC.IsInputKeyDown(K) ? 1. : 0.; };
    FRotator R = Lens->GetRelativeRotation();
    R.Yaw += Axis(EKeys::MouseX)*.13+Stick(EKeys::Gamepad_RightX)*108*Delta;
    R.Pitch = FMath::Clamp(R.Pitch+Axis(EKeys::MouseY)*.13+Stick(EKeys::Gamepad_RightY)*84*Delta,-89.,89.);
    const FVector Move = R.Vector()*(Key(EKeys::W)-Key(EKeys::S)+Stick(EKeys::Gamepad_LeftY))
        + FRotationMatrix(R).GetUnitAxis(EAxis::Y)*(Key(EKeys::D)-Key(EKeys::A)+Stick(EKeys::Gamepad_LeftX))
        + FVector::UpVector*(Key(EKeys::E)-Key(EKeys::Q)+Key(EKeys::Gamepad_RightShoulder)-Key(EKeys::Gamepad_LeftShoulder));
    const float Speed = Key(EKeys::LeftShift) ? 270 : Key(EKeys::LeftControl) ? 18 : 105;
    Lens->SetRelativeLocationAndRotation(Lens->GetRelativeLocation()+Move.GetClampedToMaxSize(1)*Speed*Delta,R);
}

void AApartment::Exercise(APlayerController& PC)
{
    const double T = FPlatformTime::Seconds()-Start;
    if (Last > 0)
    {
        Samples.Add((T-Last)*1000);
        Seconds += T-Last;
        GameMs += FPlatformTime::ToMilliseconds(GGameThreadTime);
        RenderMs += FPlatformTime::ToMilliseconds(GRenderThreadTime);
        GpuMs += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
    }
    if (T > 2) Last = T;
    if (!PendingShot.IsEmpty() && !FScreenshotRequest::IsScreenshotRequested())
    {
        if (IFileManager::Get().FileSize(*PendingShot) <= 0)
        {
            UE_LOG(LogTemp,Error,TEXT("Apartment capture failed at step %d"),Step);
            FPlatformMisc::RequestExitWithStatus(false,1);
            return;
        }
        PendingShot.Reset();
    }
    auto Shot = [this](const TCHAR* Name) {
        if (!FParse::Param(FCommandLine::Get(),TEXT("NoApartmentShots")))
        {
            FScreenshotRequest::RequestScreenshot(Name,false,true);
            PendingShot = FScreenshotRequest::GetFilename();
        }
    };
    auto Key = [&PC](FKey K,EInputEvent Event) {
        PC.InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,Event,FPlatformTime::Cycles64()));
    };
    if (T > 25)
    {
        UE_LOG(LogTemp,Error,TEXT("Apartment test timed out at step %d"),Step);
        FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    if (!PendingShot.IsEmpty()) return;
    if (FParse::Param(FCommandLine::Get(),TEXT("PortraitTest")))
    {
        const double Cue = GetWorld()->GetTimeSeconds()-StreetStart;
        if (Step == 0 && Cue > 3 && View == RoomViews && PC.GetViewTarget() == this)
        {
            Shot(TEXT("Drowsy"));
            ++Step;
        }
        else if (Step == 1 && Cue > 4.42 && Thermal->K2_GetScalarParameterValue(TEXT("Inhale")) < .15 &&
                 Coat[0]->K2_GetVectorParameterValue(TEXT("Pose")).R > .85)
        {
            Shot(TEXT("Listening"));
            ++Step;
        }
        else if (Step == 2 && Cue > 6 && Thermal->K2_GetScalarParameterValue(TEXT("Inhale")) > .6 &&
                 Coat[2]->K2_GetVectorParameterValue(TEXT("Pose")).G > .95)
        {
            Shot(Views[View].Name);
            ++Step;
        }
        // From the listening frame, exercise each portrait cut and wrap to the wide.
        else if (Step >= 3 && Step%2 && View == RoomViews+(Step-3)/2)
        {
            Key(EKeys::SpaceBar,IE_Pressed);
            ++Step;
        }
        else if (Step >= 4 && !(Step%2) && View == RoomViews+(Step-2)/2 && Cue > 5+Step*.5)
        {
            Key(EKeys::SpaceBar,IE_Released);
            Shot(Views[View].Name);
            ++Step;
        }
        else if (Step == 2+2*(UE_ARRAY_COUNT(Views)-RoomViews) && !View)
        {
            UE_LOG(LogTemp,Display,TEXT("Portrait test passed"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (Step == 0 && T > 2 && PC.GetViewTarget() == this)
    {
        InitialSnow = Snow[0]->GetRelativeLocation();
        InitialLight = TV->Intensity;
        Shot(Views[0].Name);
        ++Step;
    }
    else if (Step == 1 && T > 4 && !Snow[0]->GetRelativeLocation().Equals(InitialSnow,10)
             && FMath::Abs(TV->Intensity-InitialLight) > .1)
    {
        Shot(TEXT("ApartmentSpill"));
        ++Step;
    }
    else if (Step == 2 && T > 4.4)
    {
        Key(EKeys::F,IE_Pressed);
        ++Step;
    }
    else if (Step == 3 && Flying)
    {
        Key(EKeys::F,IE_Released);
        Key(EKeys::W,IE_Pressed);
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,120.f,1));
        ++Step;
    }
    else if (Step == 4 && FVector::Dist(Lens->GetRelativeLocation(),Views[0].Eye)>50
             && !Lens->GetRelativeRotation().Equals((Views[0].Aim-Views[0].Eye).Rotation(),2))
    {
        Key(EKeys::W,IE_Released);
        Shot(TEXT("FreeCamera"));
        ++Step;
    }
    else if (Step == 5)
    {
        Key(EKeys::F,IE_Pressed);
        ++Step;
    }
    else if (Step == 6 && !Flying && Lens->GetRelativeLocation().Equals(Views[0].Eye))
    {
        Key(EKeys::F,IE_Released);
        Key(EKeys::SpaceBar,IE_Pressed);
        ++Step;
    }
    // Step 7 waits for the first cut. Each release captures that framing,
    // then a fresh Space press advances. Reset after the original benchmark route.
    else if (Step >= 7 && View == Step-6 && T > 5.5+View && Lens->FieldOfView == Views[View].Fov
             && Lens->GetRelativeLocation().Equals(Views[View].Eye))
    {
        Key(EKeys::SpaceBar,IE_Released);
        Shot(Views[View].Name);
        ++Step;
    }
    else if (Step == 6+RoomViews && View == RoomViews-1)
    {
        Key(EKeys::R,IE_Pressed);
    }
    else if (Step >= 8 && View == Step-7)
    {
        Key(EKeys::SpaceBar,IE_Pressed);
    }
    else if (View == 0 && Step == 6+RoomViews && T > 13)
    {
        Key(EKeys::SpaceBar,IE_Released);
        Samples.Sort();
        int32 W,H;
        PC.GetViewportSize(W,H);
        const auto Internal = GPixelRenderCounters.GetRenderResolution();
        const int Count = Samples.Num();
        UE_LOG(LogTemp,Display,TEXT("Apartment viewport %dx%d render %dx%d mean game %.2f render %.2f GPU %.2f ms"),
            W,H,Internal.X,Internal.Y,GameMs/Count,RenderMs/Count,GpuMs/Count);
        UE_LOG(LogTemp,Display,TEXT("Apartment test passed: %d frames in %.3f seconds, p95 %.2f ms, max %.2f ms"),
            Count,Seconds,Samples[Count*95/100],Samples.Last());
        FPlatformMisc::RequestExit(false);
    }
}
#endif
