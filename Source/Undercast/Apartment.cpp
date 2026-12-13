#include "Apartment.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/RectLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace
{
// The origin is on the sill, +X looks out into the street. All dimensions in cm.
FLinearColor Color(uint32 RGB)
{
    return FLinearColor::FromSRGBColor(FColor(RGB >> 16, RGB >> 8, RGB));
}

struct FSet
{
    AActor& Owner;
    UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Apartment/M_Finish.M_Finish"));
    UMaterialInterface* Glass = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Apartment/M_Mist.M_Mist"));
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    UMaterialInterface* Finish(uint32 RGB, float Rough = .4, float Glow = 0, bool Wood = false)
    {
        auto* M = UMaterialInstanceDynamic::Create(Master, &Owner);
        M->SetVectorParameterValue(TEXT("Tint"), Color(RGB));
        M->SetVectorParameterValue(TEXT("Glow"), Color(RGB)*Glow);
        M->SetScalarParameterValue(TEXT("Rough"), Rough);
        M->SetScalarParameterValue(TEXT("Wood"), Wood);
        return M;
    }

    UInstancedStaticMeshComponent* Batch(UStaticMesh* Mesh, UMaterialInterface* M, bool Shadow = false)
    {
        auto* Parts = NewObject<UInstancedStaticMeshComponent>(&Owner);
        Parts->SetupAttachment(Owner.GetRootComponent());
        Parts->SetStaticMesh(Mesh);
        Parts->SetMaterial(0,M);
        Parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Parts->SetCastShadow(Shadow);
        Parts->RegisterComponent();
        return Parts;
    }

    // Join successive rings of a surface, sharing normals across the seam.
    void Surface(UMaterialInterface* M, int Sides, int Rows, TFunctionRef<FVector(int,int)> Point)
    {
        TArray<FVector> Vertices, Normals;
        TArray<int32> Indices;
        for (int J = 0; J <= Rows; ++J)
        {
            for (int I = 0; I < Sides; ++I)
            {
                const int Next = (I+1)%Sides;
                const auto Along = Point(Next,J) - Point((I+Sides-1)%Sides,J);
                const auto Across = Point(I,FMath::Min(J+1,Rows)) - Point(I,FMath::Max(J-1,0));
                Normals.Add((Along ^ Across).GetSafeNormal());
                const int A = Vertices.Add(Point(I,J)), B = J*Sides+Next;
                if (J < Rows) Indices.Append({A,A+Sides,B, B,A+Sides,B+Sides});
            }
        }
        auto* Part = NewObject<UProceduralMeshComponent>(&Owner);
        Part->SetupAttachment(Owner.GetRootComponent());
        Part->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,{},{},{},false);
        Part->SetMaterial(0,M);
        Part->RegisterComponent();
    }

    // Rounded rectangular section swept from the front to the back of the case.
    void Case(UMaterialInterface* M, FVector Center, FVector Half, double Radius)
    {
        const double Edge = FMath::Min(.18,Half.X*.8);
        auto Outline = [&](int I, double R) {
            const double A = (I/9 + (I%9)/8.)*HALF_PI;
            return FVector(0,
                (I/9==0 || I/9==3 ? 1:-1)*(Half.Y-Radius)+R*FMath::Cos(A),
                (I/9<2 ? 1:-1)*(Half.Z-Radius)+R*FMath::Sin(A));
        };
        Surface(M,36,7,[&](int I, int J) {
            const double B = FMath::Min(J,7-J)*PI/6;
            const double X = (J<4?-1:1)*(Half.X-Edge*(1-FMath::Cos(B)));
            return Center + FVector(X,0,0) + Outline(I, Radius-Edge*(1-FMath::Sin(B)));
        });
        for (int Sign : {-1,1})
        {
            Surface(M,36,1,[&](int I,int J) {
                const double Scale = (J == (Sign<0)) ? 1. : .0001;
                return Center + FVector(Sign*Half.X,0,0) + Scale*Outline(I,Radius-Edge);
            });
        }
    }
};

void Place(UInstancedStaticMeshComponent* Parts, FVector At, FVector Size, FRotator Angle = FRotator::ZeroRotator)
{
    Parts->AddInstance(FTransform(Angle, At, Size/100.));
}

void Clock(FSet& Set)
{
    auto* Rubber = Set.Finish(0x0f1013,.52);
    auto* Shell = Set.Finish(0x353134,.31);
    Set.Case(Shell,{0,-6,4.8},{4.2,8.7,4.4},1.1);
    Set.Case(Set.Finish(0x735c49,.32),{-4.21,-6,4.8},{.08,8.21,3.96},.82);
    Set.Case(Rubber,{-4.3,-6,4.8},{.12,8.08,3.84},.7);
    Set.Case(Set.Finish(0x100e11,.13),{-4.43,-6,4.8},{.05,7.73,3.5},.54);
    auto* Trim = Set.Batch(Set.Cube,Rubber,true);
    for (int S : {-1,1})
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
    auto* On = Set.Batch(Set.Cube,Set.Finish(0xff680b,.35,1.25));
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
    Place(Oak,{1,0,-2},{29,164,4});
    Place(Oak,{1,0,-54},{25,164,100});
    Place(Oak,{-13.4,0,-1.1},{.6,164,1.8});
    Place(Oak,{15,0,2.45},{5,164,4.9});
    Place(Oak,{12.4,0,3.85},{.7,164,1.4});
    Place(Oak,{15,-24,73},{5,4,137});
    Place(Oak,{15,0,69},{5,164,5});
    Place(Set.Batch(Set.Cube,Set.Glass),{16,0,72},{.32,164,136});
    auto* Frost = Set.Batch(Set.Sphere,Set.Finish(0x7795b2,.74,.038));
    for (int I=0; I<80; ++I)
        Place(Frost,{22,Random.FRandRange(-66,66),3},{11,Random.FRandRange(4,13),Random.FRandRange(3.7,5.2)});

    // Distant apartments, streetlights and scattered reflections behind the snow.
    Place(Set.Batch(Set.Cube,Set.Finish(0x243453,.9,.21)),{960,0,0},{10,3300,2400});
    auto* Tungsten = Set.Batch(Set.Cube,Set.Finish(0xffb469,.45,.29));
    auto* Blue = Set.Batch(Set.Cube,Set.Finish(0x658ab0,.45,.08));
    for (int I=-7; I<=4; ++I)
        for (int J=-2; J<=2; ++J)
            if (Random.FRand() < .62)
            {
                auto* Pane = Random.FRand()<.35 ? Tungsten : Blue;
                for (int Side : {-1,1})
                    Place(Pane,{915,I*167+Side*12,J*217+I*12+19},{5,17,Random.FRandRange(23,48)});
            }
    auto* Haze = Set.Batch(Set.Sphere,Set.Finish(0xffb87a,.5,.56));
    for (int I=0; I<32; ++I)
    {
        double D = Random.FRandRange(2,7);
        Place(Haze,{650,Random.FRandRange(-550,120),Random.FRandRange(-140,50)},{D,D,D});
    }
    auto* Lamps = Set.Batch(Set.Sphere,Set.Finish(0xff9544,.3,3.2));
    Place(Lamps,{358,-135,38},{11,11,8});
    Place(Lamps,{510,-30,51},{9,9,7});
}
}

AApartment::AApartment()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Sill")));
    Lens = CreateDefaultSubobject<UCameraComponent>(TEXT("Insert"));
    Lens->SetupAttachment(RootComponent);
}

void AApartment::Frame(bool Detail)
{
    Close = Detail;
    const FVector Eye = Close ? FVector(-38,-21,10) : FVector(-68,24,13);
    const FVector Aim = Close ? FVector(-4.5,-6,4.9) : FVector(0,0,6.8);
    Lens->SetRelativeLocationAndRotation(Eye,(Aim-Eye).Rotation());
    Lens->SetFieldOfView(Close ? 34 : 39);
    auto& Post = Lens->PostProcessSettings;
    Post.bOverride_DepthOfFieldEnabled = Post.DepthOfFieldEnabled = true;
    Post.bOverride_DepthOfFieldFocalDistance = Post.bOverride_DepthOfFieldFstop = true;
    Post.DepthOfFieldFocalDistance = (Aim-Eye).Size();
    Post.DepthOfFieldFstop = Close ? 3.4 : 2.8;
    Post.bOverride_VignetteIntensity = true;
    Post.VignetteIntensity = .45;
}

void AApartment::BeginPlay()
{
    Super::BeginPlay();
    Frame(false);
    FSet Set{*this};
    FRandomStream Random(217);
    if (!Set.Master || !Set.Glass)
    {
        UE_LOG(LogTemp,Error,TEXT("Missing apartment materials. Build the staged project with scripts/mac."));
        if (FParse::Param(FCommandLine::Get(),TEXT("ApartmentTest")))
            FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    Clock(Set);
    Mug(Set);
    Window(Set,Random);
    auto* Flake = Set.Finish(0xc7e6ff,.7,.48);
    for (int I=0; I<2; ++I)
    {
        auto* Layer = Set.Batch(Set.Sphere,Flake);
        for (int J=0; J<1800; ++J)
        {
            const double X = Random.FRandRange(24,250);
            const double D = Random.FRandRange(.08,.36);
            Place(Layer,{X,Random.FRandRange(-X,X*.6),Random.FRandRange(0,170)},{D,D,D*1.32});
        }
        Snow.Add(Layer);
    }
    auto Light = [&](FVector P, uint32 RGB, float Power, float Width, float Height, bool Shadows) {
        auto* L = NewObject<URectLightComponent>(this);
        L->SetupAttachment(RootComponent);
        L->SetRelativeLocationAndRotation(P,(FVector(0,0,4)-P).Rotation());
        L->SetIntensityUnits(ELightUnits::Lumens);
        L->SetIntensity(Power);
        L->SetSourceWidth(Width);
        L->SetSourceHeight(Height);
        L->SetLightColor(Color(RGB));
        L->SetCastShadows(Shadows);
        L->RegisterComponent();
        return L;
    };
    // Kitchen door and window cast shadows. Broad bounce and TV reflections fill the dark side.
    Light({-21,-46,26},0xffbb76,.88,9,16,true);
    Light({12,21,36},0xa0c3ff,.68,24,11,true);
    Light({-36,-10,21},0xffdbb8,.21,40,27,false);
    Light({-10,31,8},0xa5ceff,.085,3,13,false);
    TV = Light({-30,33,10},0x8cc1ff,.39,14,8,false);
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
        Snow[I]->SetRelativeLocation({0,6*FMath::Sin(T*.8),110-FMath::Fmod(T*34+170*I,340.)});
    TV->SetIntensity(.39+.15*FMath::Sin(T*2.4)+.09*FMath::Sin(T*5.9)+.03*FMath::Cos(T*14));
#if !UE_BUILD_SHIPPING
    if (!PC) return;
    if (PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
        Frame(!Close);
    if (Start > 0) Exercise(*PC);
#endif
}

#if !UE_BUILD_SHIPPING
void AApartment::Exercise(APlayerController& PC)
{
    const double T = FPlatformTime::Seconds()-Start;
    if (Last > 0) Samples.Add((T-Last)*1000);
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
    auto Space = [&PC](EInputEvent Event) {
        PC.InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::SpaceBar,Event,FPlatformTime::Cycles64()));
    };
    if (T > 18)
    {
        UE_LOG(LogTemp,Error,TEXT("Apartment test timed out at step %d"),Step);
        FPlatformMisc::RequestExitWithStatus(false,1);
    }
    else if (Step == 0 && T > 2 && PC.GetViewTarget() == this)
    {
        InitialSnow = Snow[0]->GetRelativeLocation();
        InitialLight = TV->Intensity;
        Shot(TEXT("Sill"));
        ++Step;
    }
    else if (Step == 1 && T > 4 && !Snow[0]->GetRelativeLocation().Equals(InitialSnow,10)
             && FMath::Abs(TV->Intensity-InitialLight) > .02)
    {
        Shot(TEXT("Spill"));
        ++Step;
    }
    else if (Step == 2 && T > 5) { Space(IE_Pressed); ++Step; }
    else if (Step == 3 && Lens->FieldOfView == 34 && T > 6.5)
    {
        Space(IE_Released);
        Shot(TEXT("Clock"));
        ++Step;
    }
    else if (Step == 4 && T > 7.5) { Space(IE_Pressed); ++Step; }
    else if (Step == 5 && Lens->FieldOfView == 39 && T > 9 && !FScreenshotRequest::IsScreenshotRequested())
    {
        Space(IE_Released);
        Samples.Sort();
        UE_LOG(LogTemp,Display,TEXT("Apartment test passed: %d frames in %.3f seconds, p95 %.2f ms, max %.2f ms"),
            Samples.Num(),T-2,Samples[Samples.Num()*95/100],Samples.Last());
        FPlatformMisc::RequestExit(false);
    }
}
#endif
