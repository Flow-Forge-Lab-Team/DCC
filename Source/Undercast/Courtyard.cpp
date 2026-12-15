#include "Courtyard.h"
#include "PadLabels.h"
#include "Apartment.h"
#include "SnowScene.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Undercast, "Undercast");

namespace
{
const FVector Tree(1000, 0, 0);
const FVector Branch = Tree + FVector(-54, 12, 223);
const FVector CatStart = Branch + FVector(-29, 0, 25);
const FVector Entrance(0, 0, 98);
const FRotator View(-8, 0, 0);

// Prototype geometry uses the engine's 1 m shapes. Positions and sizes are in cm.
UStaticMeshComponent* Shape(AActor& Owner, const TCHAR* Mesh, FVector P, FVector Size,
    uint32 RGB, bool Solid = false, USceneComponent* Parent = nullptr)
{
    auto* Part = NewObject<UStaticMeshComponent>(&Owner);
    Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Mesh));
    Part->SetCollisionEnabled(Solid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    if (Solid) Part->SetCollisionResponseToAllChannels(ECR_Block);
    Part->SetupAttachment(Parent ? Parent : Owner.GetRootComponent());
    Part->SetRelativeLocation(P);
    Part->SetRelativeScale3D(Size / 100.);
    Part->RegisterComponent();
    const bool Lit = RGB == 0xffcb81 || RGB == 0xffbd78 || RGB == 0xffd597;
    auto* Base = LoadObject<UMaterialInterface>(nullptr, Lit
        ? TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial")
        : TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto* Material = Part->CreateDynamicMaterialInstance(0, Base);
    if (Material) Material->SetVectorParameterValue(TEXT("Color"),
        FLinearColor::FromSRGBColor(FColor(RGB >> 16, RGB >> 8, RGB)) * (Lit ? 2.4f : 1.f));
    return Part;
}
constexpr auto Box = TEXT("/Engine/BasicShapes/Cube.Cube");
constexpr auto Ball = TEXT("/Engine/BasicShapes/Sphere.Sphere");
constexpr auto Cone = TEXT("/Engine/BasicShapes/Cone.Cone");

void Light(UWorld& World, FVector P, FColor Color, float Power, float Radius)
{
    auto* Lamp = World.SpawnActor<APointLight>(P, FRotator::ZeroRotator)->PointLightComponent.Get();
    Lamp->SetMobility(EComponentMobility::Movable);
    Lamp->SetLightColor(FLinearColor::FromSRGBColor(Color));
    Lamp->SetIntensity(Power);
    Lamp->SetAttenuationRadius(Radius);
    Lamp->SetCastShadows(false);
}
}

ACourtyardMode::ACourtyardMode()
{
    PrimaryActorTick.bCanEverTick = true;
    int32 CourtyardView = 0;
    const bool Courtyard = FParse::Param(FCommandLine::Get(), TEXT("Courtyard"))
        || FParse::Param(FCommandLine::Get(), TEXT("RescueTest"));
    if (Courtyard)
    {
        DefaultPawnClass = AWalker::StaticClass();
        HUDClass = ACourtyardHUD::StaticClass();
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("Apartment")) ||
             FParse::Param(FCommandLine::Get(), TEXT("ApartmentTest")) ||
             FParse::Param(FCommandLine::Get(), TEXT("PortraitTest")) ||
             FParse::Param(FCommandLine::Get(), TEXT("FreeCamera")) ||
             FParse::Value(FCommandLine::Get(), TEXT("Portrait="), CourtyardView))
        DefaultPawnClass = AApartment::StaticClass();
    else
    {
        DefaultPawnClass = ASnowWalker::StaticClass();
        HUDClass = ASnowHUD::StaticClass();
    }
}

void ACourtyardMode::Tick(float Delta)
{
    Super::Tick(Delta);
    const double Time = GetWorld()->GetTimeSeconds();
    for (int I = 0; I < SnowLayers.Num(); ++I)
    {
        const double Height = 1100.-FMath::Fmod(Time*85.+1100.*I,2200.);
        SnowLayers[I]->SetRelativeLocation({0,42*FMath::Sin(Time*.75),Height});
    }
}

void ACourtyardMode::RestartPlayer(AController* Player)
{
    RestartPlayerAtTransform(Player, DefaultPawnClass == AWalker::StaticClass()
        ? FTransform(View, Entrance) : FTransform::Identity);
}

void ACourtyardMode::StartPlay()
{
    if (DefaultPawnClass != AWalker::StaticClass())
    {
        Super::StartPlay();
        return;
    }
    auto* Set = GetWorld()->SpawnActor<AActor>();
    auto* Root = NewObject<USceneComponent>(Set);
    Set->SetRootComponent(Root);
    Root->RegisterComponent();
    auto* Moon = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-48, 36, 0))->GetLightComponent();
    Moon->SetMobility(EComponentMobility::Movable);
    Moon->SetLightColor(FLinearColor(0.40, 0.58, 1.0));
    Moon->SetIntensity(1.75f);
    auto* Fill = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-20,-22,0))->GetLightComponent();
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetLightColor(FLinearColor(.63,.71,1));
    Fill->SetCastShadows(false);
    Fill->SetIntensity(.86f);
    auto Block = [&](FVector P, FVector Size, uint32 Color, bool Solid = false) {
        return Shape(*Set, Box, P, Size, Color, Solid);
    };
    Block({600,0,-20}, {3000,2200,40}, 0x9cb1c9, true);
    for (int Side : {-1,1})
    {
        Block(FVector(600, Side*1050, 640), {3100,200,1300}, 0x624e48, true);
        Block(FVector(600+Side*1450,0,640), {160,2000,1300}, 0x46546a, true);
        Block(FVector(600, Side*870, 24), {2850,130,48}, 0xe4f3fc, true);
        for (int Floor = 0; Floor < 4; ++Floor)
        {
            const int Z = 170+Floor*300;
            for (int I = 0; I < 9; ++I)
            {
                const int X = -595+I*300;
                const uint32 Glass = (I+Floor*2+Side)%3 ? 0x24334c : 0xffcb81;
                Block(FVector(X, Side*944, Z), {130,14,160}, Glass);
                Block(FVector(X, Side*930, Z-84), {150,40,12}, 0xe0efff);
                Block(FVector(X, Side*935, Z), {6,10,160}, 0x152433);
            }
            for (int I = -3; I <= 3; ++I)
            {
                Block(FVector(600+Side*1365, I*256, Z), {12,126,166}, (I+Floor+1)%3 ? 0x26334b : 0xffbd78);
                Block(FVector(600+Side*1354, I*256, Z), {12,6,170}, 0x17253d);
                Block(FVector(600+Side*1354, I*256, Z+38), {12,130,6}, 0x17253d);
                Block(FVector(600+Side*1350, I*256, Z-84), {36,148,12}, 0xe3ecff);
            }
        }
        for (int I = 0; I < 3; ++I)
        {
            const FVector P(I*820-250, Side*540, 0);
            Block(P+FVector(0,0,165), {12,12,330}, 0x202735, true);
            Block(P+FVector(0,0,342), {44,44,48}, 0xffd597);
            Block(P+FVector(0,0,370), {62,62,8}, 0xe6edff);
            Light(*GetWorld(), P+FVector(0,0,325), {255,174,96}, 21000, 815);
        }
    }
    // Keep the approach clear between the low snowbanks.
    FRandomStream Snow(217);
    for (int Side : {-1,1})
    {
        for (int I = 0; I < 21; ++I)
        {
            const float R = Snow.FRandRange(110,235);
            Shape(*Set, Ball, {I*125.0-665,Side*Snow.FRandRange(735,850),5},
                {R*1.65,R, R*.55}, 0xdeebff);
        }
        for (int I = 0; I < 12; ++I)
        {
            const double X = I*140-565;
            Block({X,Side*232.0,3}, {133,22,9}, 0x8394a8);
        }
    }
    Block(Tree+FVector(0,0,390), {58,58,780}, 0x482c22, true);
    Block(Branch, {126,33,24}, 0x62463c);
    Block(Branch+FVector(0,0,16), {126,38,9}, 0xf4fbff);
    for (int I = 0; I < 4; ++I)
    {
        const float D = 510-I*85;
        Shape(*Set,Cone,Tree+FVector(0,0,492+I*126),{D,D,355},0x174348);
        Shape(*Set,Cone,Tree+FVector(0,0,521+I*126),{D*.92,D*.92,310},0xe1eef7);
    }
    Light(*GetWorld(), {700, -80, 291}, {255,198,129}, 7600, 530);
    // Two staggered layers recycle above the courtyard as the flakes settle.
    for (int Layer = 0; Layer < 2; ++Layer)
    {
        auto* Flakes = NewObject<UInstancedStaticMeshComponent>(Set);
        Flakes->SetupAttachment(Root);
        Flakes->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Ball));
        Flakes->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));
        Flakes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Flakes->SetCastShadow(false);
        Flakes->RegisterComponent();
        for (int I = 0; I < 680; ++I)
        {
            const FVector P(Snow.FRandRange(-800,2000),Snow.FRandRange(-970,970),Snow.FRandRange(0,1100));
            Flakes->AddInstance(FTransform(FQuat::Identity,P,FVector(Snow.FRandRange(.009,.023))));
        }
        SnowLayers.Add(Flakes);
    }
    Super::StartPlay();
}

AWalker::AWalker()
{
    PrimaryActorTick.bCanEverTick = true;
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->MaxWalkSpeed = 310;
    GetCharacterMovement()->RotationRate = FRotator(0, 500, 0);
    auto* Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Follow"));
    Arm->SetupAttachment(RootComponent);
    Arm->SetRelativeLocation(FVector(0,0,72));
    Arm->TargetArmLength = 397;
    Arm->SocketOffset = FVector(0,47,0);
    Arm->bUsePawnControlRotation = true;
    auto* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
    Camera->FieldOfView = 74;
    Cat = CreateDefaultSubobject<USceneComponent>(TEXT("Duchess"));
    Cat->SetupAttachment(RootComponent);
    Cat->SetAbsolute(true,true,true);
}

void AWalker::BeginPlay()
{
    Super::BeginPlay();
    auto Piece = [&](const TCHAR* MeshPath,FVector P,FVector Size,uint32 Color) {
        return Shape(*this, MeshPath, P, Size, Color);
    };
    Piece(Ball,{0,0,19},{50,61,78},0xc55126);
    Piece(Ball,{0,0,69},{34,34,40},0xc89475);
    Piece(Ball,{-4,0,78},{37,39,28},0x302727);
    Piece(Ball,{-16,0,50},{35,56,33},0x862f21);
    Piece(Box,{0,0,-23},{38,50,25},0x203147);
    for (int Side : {-1,1})
    {
        Arms.Add(Piece(Ball,FVector(0, Side*31,15),{19,18,65},0xb34823));
        Hands.Add(Piece(Ball,FVector(0, Side*31,-17),{15,15,18},0xc89475));
        Legs.Add(Piece(Ball,FVector(0, Side*13,-58),{20,19,70},0xc89475));
        auto* Boot = Piece(Ball,FVector(4, Side*13,-84),{36,22,15},0xe3af32);
        (Side == 1 ? RightBoot : LeftBoot) = Boot;
    }
    auto Fur = [&](const TCHAR* MeshPath,FVector P,FVector Size,uint32 Color) {
        Shape(*this, MeshPath, P, Size, Color,false,Cat);
    };
    Fur(Ball,{3,0,16},{34,33,40},0xa0acb9);
    Fur(Ball,{-6,0,36},{28,33,27},0xd8e2e4);
    Fur(Ball,{-20,0,34},{4,5,3},0x704245);
    Fur(Ball,{-1,0,26},{31,37,8},0xbe223c);
    Fur(Ball,{11,20,12},{17,39,14},0x808899);
    for (int Side : {-1,1})
    {
        Fur(Cone,FVector(-6,Side*10,51),{12,14,18},0xa0acb9);
        Fur(Ball,FVector(-19,Side*6,38),{4,6,5},0x224936);
        Fur(Ball,FVector(-10,Side*8,2),{15,11,8},0xffffff);
    }
    Cat->SetWorldLocation(CatStart);
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("RescueTest"))) StartTime = FPlatformTime::Seconds();
#endif
}

double AWalker::Distance() const { return FVector::Dist2D(GetActorLocation(),Tree); }

void AWalker::Tick(float Delta)
{
    Super::Tick(Delta);
    auto* PC = Cast<APlayerController>(Controller);
    if (!PC) return;
    auto Axis = [PC](FKey Key) { return PC->GetInputAnalogKeyState(Key); };
    auto Stick = [&](FKey Key) { const float V = Axis(Key); return FMath::Abs(V) > .15f ? V : 0.f; };
    auto Down = [PC](FKey Key) { return PC->IsInputKeyDown(Key) ? 1.f : 0.f; };
    auto Rotation = PC->GetControlRotation();
    // Ignore the initial cursor warp when the Mac window captures the mouse.
    const double Sensitivity = GetWorld()->GetTimeSeconds() > .45 ? .15 : 0.;
    Rotation.Yaw += Axis(EKeys::MouseX)*Sensitivity + Stick(EKeys::Gamepad_RightX)*135*Delta;
    Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch)
        + Axis(EKeys::MouseY)*Sensitivity + Stick(EKeys::Gamepad_RightY)*90*Delta, -50., 27.);
    PC->SetControlRotation(Rotation);
    const FVector Forward = FRotator(0,Rotation.Yaw,0).Vector();
    AddMovementInput(Forward, Down(EKeys::W)-Down(EKeys::S)+Stick(EKeys::Gamepad_LeftY));
    AddMovementInput(FVector::CrossProduct(FVector::UpVector, Forward),
        Down(EKeys::D)-Down(EKeys::A)+Stick(EKeys::Gamepad_LeftX));
    const float Speed = GetVelocity().Size2D();
    Stride += Speed*Delta*.045f;
    const float Swing = FMath::Sin(Stride)*Speed*.042f;
    for (int I = 0; I < 2; ++I)
    {
        const double StepX = I ? -Swing : Swing;
        const double Side = I ? 1. : -1.;
        Legs[I]->SetRelativeLocation({StepX*.5,Side*13,-58+FMath::Max(StepX,0.)*.18});
        Legs[I]->SetRelativeRotation(FRotator(StepX*.94,0,0));
        Arms[I]->SetRelativeLocation({-StepX*.45,Side*31,15});
        Arms[I]->SetRelativeRotation(FRotator(-StepX*.85,0,0));
        Hands[I]->SetRelativeLocation({-StepX*.9,Side*31,-17});
    }
    LeftBoot->SetRelativeLocation({4+Swing,-13,-84+FMath::Max(Swing,0.f)*.35});
    RightBoot->SetRelativeLocation({4-Swing,13,-84+FMath::Max(-Swing,0.f)*.35});
    if (PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
        Encounter.Try(Distance());
    if (PC->WasInputKeyJustPressed(EKeys::R) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top))
    {
        Encounter.Reset();
        GetCharacterMovement()->StopMovementImmediately();
        SetActorLocationAndRotation(Entrance, FRotator::ZeroRotator);
        PC->SetControlRotation(View);
    }
    const auto Perch = Encounter.Complete() ? GetActorTransform().TransformPosition(FVector(-10,-29,50))
                                          : CatStart;
    Cat->SetWorldLocation(FMath::VInterpTo(Cat->GetComponentLocation(),Perch,Delta,9));
    Cat->SetWorldRotation(FRotator(0, Encounter.Complete() ? GetActorRotation().Yaw+30 : 0,0));
    if (PC->WasInputKeyJustPressed(EKeys::Escape)) FPlatformMisc::RequestExit(false);
#if !UE_BUILD_SHIPPING
    if (StartTime > 0) Exercise(*PC);
#endif
}

void ACourtyardHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Jack = Cast<AWalker>(GetOwningPawn());
    if (!Jack || !Canvas) return;
    const float Scale = FMath::Clamp(Canvas->SizeY/800.f,.75f,2.f);
    const float X = 40*Scale, Y = Canvas->SizeY-108*Scale;
    const bool Safe = Jack->Encounter.Complete();
    const bool Near = Jack->Distance() <= Rescue::Reach;
    DrawRect(FLinearColor(.004,.009,.022,.85),X,Y,384*Scale,76*Scale);
    DrawRect(FLinearColor(1,.48,.16),X,Y,3*Scale,76*Scale);
    DrawText(TEXT("U N D E R C A S T     /     02:17 AM"),FLinearColor(1,.62,.28),X+17*Scale,Y+11*Scale,GEngine->GetSmallFont(),Scale);
    const auto Buttons=PadLabels::Current();
    PadLabels::Draw(*this,Safe ? FString::Printf(TEXT("Duchess is safe   /   R / %s to reset"),Buttons.Y) :
        Near ? FString::Printf(TEXT("E  /  %s     Bring Duchess down"),Buttons.A) : TEXT("Find Duchess in the tree"),
        FLinearColor::White,X+17*Scale,Y+34*Scale,GEngine->GetMediumFont(),1.3*Scale);
}

#if !UE_BUILD_SHIPPING
// Exercise the same keyboard path as a player in the packaged development build.
void AWalker::Exercise(APlayerController& PC)
{
    const double Time = FPlatformTime::Seconds()-StartTime;
    auto Key = [&PC](FKey K, EInputEvent Event) {
        PC.InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, K, Event, FPlatformTime::Cycles64()));
    };
    if (Time > 18)
    {
        UE_LOG(LogTemp,Error,TEXT("Rescue test timed out at step %d"),Step);
        FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    if (LastFrame > 0) FrameTimes.Add((Time-LastFrame)*1000);
    if (Time > 2) LastFrame = Time;
    if (Step == 0 && Time > 2)
    {
        // A cold launch can deliver the cursor warp after the normal grace period.
        PC.SetControlRotation(View);
        if (!FParse::Param(FCommandLine::Get(),TEXT("NoRescueShots"))) PC.ConsoleCommand(TEXT("Shot"));
        Key(EKeys::W,IE_Pressed);
        ++Step;
    }
    else if (Step == 1 && Distance() < 176)
    {
        Key(EKeys::W,IE_Released);
        if (!FParse::Param(FCommandLine::Get(),TEXT("NoRescueShots"))) PC.ConsoleCommand(TEXT("Shot"));
        ++Step;
    }
    else if (Step == 2 && Time > 5.5)
    {
        Key(EKeys::E,IE_Pressed);
        ++Step;
    }
    else if (Step == 3 && Encounter.Complete())
    {
        Key(EKeys::E,IE_Released);
        ++Step;
    }
    else if (Step == 4 && Time > 7)
    {
        if (!FParse::Param(FCommandLine::Get(),TEXT("NoRescueShots"))) PC.ConsoleCommand(TEXT("Shot"));
        ++Step;
    }
    else if (Step == 5 && Time > 7.5)
    {
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 120.f, 1));
        ++Step;
    }
    else if (Step == 6 && Time > 8 && FMath::Abs(PC.GetControlRotation().Yaw) > 1)
    {
        Key(EKeys::R,IE_Pressed);
        ++Step;
    }
    else if (Step == 7 && Time > 9 && !Encounter.Complete() && Distance() > 950
        && PC.GetControlRotation().Equals(View, .5)
        && FVector::Dist(Cat->GetComponentLocation(),CatStart) < 2)
    {
        FrameTimes.Sort();
        UE_LOG(LogTemp,Display,TEXT("Rescue test passed: %d frames in %.3f seconds, p95 %.2f ms, max %.2f ms"),
            FrameTimes.Num(),Time-2,FrameTimes[FrameTimes.Num()*95/100],FrameTimes.Last());
        FPlatformMisc::RequestExit(false);
    }
}
#endif
