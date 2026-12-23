#include "Stage.h"
#include "Async/Async.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "TextureResource.h"

static constexpr float Focus=3120, Range=2400, Near=Focus-Range/2, Margin=1.02, Elevation=36;
static const FVector2f Sheet(1672,941), Anchor(800,441);

AStage::AStage()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Floor")));
    const FRotator Down(-Elevation,0,0);
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Lens"));
    Lens->SetupAttachment(RootComponent);
    Lens->SetRelativeLocationAndRotation(Down.Vector()*-Focus,Down);
    Lens->bOverrideAspectRatioAxisConstraint=true;
    Lens->AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
    auto& Post=Lens->PostProcessSettings;
    Post.bOverride_AutoExposureMethod=Post.bOverride_AutoExposureBias=true;
    Post.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    Post.AutoExposureMethod=AEM_Manual;
    Post.AutoExposureBias=0;
    Post.AutoExposureApplyPhysicalCameraExposure=false;
    Post.bOverride_BloomIntensity=Post.bOverride_BloomThreshold=true;
    Post.BloomIntensity=.5;
    Post.BloomThreshold=1;
    Post.bOverride_AmbientOcclusionIntensity=Post.bOverride_MotionBlurAmount=true;
    Post.AmbientOcclusionIntensity=Post.MotionBlurAmount=0;
    Backdrop=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Backdrop"));
    Backdrop->SetupAttachment(Lens);
    Backdrop->SetRelativeLocationAndRotation({Near,0,0},FMatrix({0,1,0},{0,0,-1},{-1,0,0},{0,0,0}).Rotator());
    Backdrop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Backdrop->SetCastShadow(false);
    Backdrop->bCastContactShadow=true;
    for (int I=0; I<Flares; ++I)
    {
        auto* Light=CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Bulb%d"),I));
        Light->SetupAttachment(RootComponent);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetSourceRadius(9);
        Light->SetSpecularScale(.35);
        Light->ContactShadowLength=.25;
        Light->ContactShadowCastingIntensity=Light->ContactShadowNonCastingIntensity=.9;
        Bulbs[I]=Light;
    }
}

bool AStage::Load(const TCHAR* Room)
{
    if (Loaded==Room) return false;
    Loaded=Room;
    const FString Base=FPaths::ProjectContentDir()/TEXT("Cast/Rescue/Relief")/Room;
    FImage Skin, Ground;
    auto Surface=Async(EAsyncExecution::ThreadPool,[&] {
        return FImageUtils::LoadImage(*(Base+TEXT("Surface.png")),Skin);
    });
    const bool Deep=FImageUtils::LoadImage(*(Base+TEXT("Depth.png")),Ground) && Ground.Format==ERawImageFormat::G16;
    auto* Master=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Apartment/M_Stage.M_Stage"));
    auto* Edge=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Apartment/M_Cutout.M_Cutout"));
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Apartment/M_Film.M_Film"));
    if (!Surface.Get() || !Deep || !Master || !Edge || !Finish)
        UE_LOG(LogTemp,Fatal,TEXT("Missing relief for %s"),Room);
    if (!Lit)
    {
        Lit=UMaterialInstanceDynamic::Create(Master,this);
        Cutout=UMaterialInstanceDynamic::Create(Edge,this);
        Film=UMaterialInstanceDynamic::Create(Finish,this);
        Backdrop->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
        Backdrop->SetMaterial(0,Lit);
        Lens->PostProcessSettings.AddBlendable(Film,1);
    }
    Heights=TArray<uint16>(Ground.AsG16());
    HeightSize={int32(Ground.SizeX),int32(Ground.SizeY)};
    Skin.ChangeFormat(ERawImageFormat::BGRA8,Skin.GammaSpace);
    Skin.GammaSpace=EGammaSpace::Linear;
    auto Assign=[&](const TCHAR* Name,const FImage& Image) {
        auto* Map=FImageUtils::CreateTexture2DFromImage(Image);
        Map->SRGB=false;
        Map->UpdateResource();
        Lit->SetTextureParameterValue(Name,Map);
    };
    Assign(TEXT("Surface"),Skin);
    Assign(TEXT("Depth"),Ground);
    return true;
}

float AStage::Relief(FVector2f Pixel) const
{
    const int X=FMath::Clamp(int(Pixel.X/Sheet.X*HeightSize.X),0,HeightSize.X-1);
    const int Y=FMath::Clamp(int(Pixel.Y/Sheet.Y*HeightSize.Y),0,HeightSize.Y-1);
    return (Heights[Y*HeightSize.X+X]/65535.f-.5f)*Range;
}

void AStage::Flare(int Index,FVector2f Feet,float Height,FLinearColor Color,float Candela,float Reach)
{
    const FVector2f Pixel=(Feet-Corner)/Scale;
    const float D=Focus+Relief(Pixel), Spread=D/Focus;
    const FVector Foot=Lens->GetRelativeTransform().TransformPosition(
        FVector(D,(Pixel.X-Middle.X)*Spread,(Middle.Y-Pixel.Y)*Spread));
    auto* Light=Bulbs[Index].Get();
    Light->SetRelativeLocation(Foot+FVector(0,0,Height));
    Light->SetLightColor(Color);
    Light->SetAttenuationRadius(Reach);
    Light->SetIntensity(Candela);
    Light->SetVisibility(true);
}

void AStage::Show(APlayerController& PC,bool On)
{
    if (On==Shown) return;
    Shown=On;
    auto Tune=[](const TCHAR* Name,int Value) {
        if (auto* Setting=IConsoleManager::Get().FindConsoleVariable(Name)) Setting->Set(Value,ECVF_SetByCode);
    };
    Tune(TEXT("r.AntiAliasingMethod"),On ? AAM_None : AAM_TemporalAA);
    Tune(TEXT("r.ScreenPercentage"),On ? 100 : 0);
    SetActorHiddenInGame(!On);
    PC.SetViewTarget(On ? static_cast<AActor*>(this) : PC.GetPawn());
    if (PC.PlayerCameraManager) PC.PlayerCameraManager->SetGameCameraCutThisFrame();
}

UTextureRenderTarget2D* AStage::Buffer(ETextureRenderTargetFormat Format,float Gamma)
{
    auto* Target=NewObject<UTextureRenderTarget2D>(this);
    Target->RenderTargetFormat=Format;
    Target->ClearColor=FLinearColor::Transparent;
    Target->TargetGamma=Gamma;
    Target->AddressX=Target->AddressY=TA_Clamp;
    Target->InitAutoFormat(View.X,View.Y);
    Target->UpdateResourceImmediate(true);
    return Target;
}

UCanvas* AStage::Open(FIntPoint Size,float Zoom)
{
    if (Size!=View)
    {
        View=Size;
        Zoomed=0;
        Paint=Buffer(RTF_RGBA8,2.2);
        Shape=Buffer(RTF_RGBA16f,1);
        Body=Buffer(RTF_RGBA16f,1);
        for (auto* Pass : {Lit.Get(),Film.Get()})
        {
            Pass->SetTextureParameterValue(TEXT("Paint"),Paint);
            Pass->SetTextureParameterValue(TEXT("Shape"),Shape);
        }
        Lit->SetTextureParameterValue(TEXT("Body"),Body);
        Lit->SetVectorParameterValue(TEXT("Pixels"),
            FLinearColor(Size.X,Size.Y,Margin,FMath::DegreesToRadians(Elevation)));
    }
    if (!FMath::IsNearlyEqual(Zoom,Zoomed,1e-5f))
    {
        Zoomed=Zoom;
        const FVector2f Whole(View);
        const float S=FMath::Min(View.X/Sheet.X,View.Y/Sheet.Y);
        Scale=S*Zoom;
        Corner=(Whole-Sheet*S)/2+Anchor*(S-Scale);
        Middle=(Whole/2-Corner)/Scale;
        const FVector2f Span=Whole/Scale;
        Lens->SetFieldOfView(FMath::RadiansToDegrees(2*FMath::Atan(Span.X/2/Focus)));
        Backdrop->SetRelativeScale3D({Margin*Span.X*Near/Focus/100,Margin*Span.Y*Near/Focus/100,1});
        Lit->SetVectorParameterValue(TEXT("Frame"),FLinearColor(Corner.X/Whole.X,Corner.Y/Whole.Y,
            Sheet.X/Span.X,Sheet.Y/Span.Y));
    }
    for (auto& Light:Bulbs) Light->SetVisibility(false);
    Cutouts.Reset();
    Solid=false;
    if (!Brush) Brush=NewObject<UCanvas>(this);
    auto* Raw=new FCanvas(Paint->GameThread_GetRenderTargetResource(),nullptr,GetWorld(),GetWorld()->GetFeatureLevel());
    Raw->Clear(FLinearColor::Black);
    Brush->Init(Size.X,Size.Y,nullptr,Raw);
    return Brush;
}

void AStage::Close()
{
    Brush->Canvas->Flush_GameThread(true);
    delete Brush->Canvas;
    Brush->Canvas=nullptr;
    Trace(Shape,0);
    Trace(Body,1);
}

void AStage::Cut(UTexture* Texture,FVector2f At,FVector2f Size,FVector4f Cell)
{
    if (Solid) Cutouts.Add({Texture,At,Size,Stand,Cell});
}

void AStage::Trace(UTextureRenderTarget2D* Target,float Pass)
{
    UCanvas* Canvas;
    FVector2D Size;
    FDrawToRenderTargetContext Context;
    UKismetRenderingLibrary::ClearRenderTarget2D(this,Target,FLinearColor::Transparent);
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Target,Canvas,Size,Context);
    if (!Canvas) return;
    Cutout->SetScalarParameterValue(TEXT("Pass"),Pass);
    for (const auto& C:Cutouts)
    {
        const float Floor=Relief((C.Feet-Corner)/Scale);
        Cutout->SetTextureParameterValue(TEXT("Sheet"),C.Sheet);
        Cutout->SetVectorParameterValue(TEXT("Cell"),FLinearColor(C.Cell.X,C.Cell.Y,C.Cell.Z,C.Cell.W));
        Cutout->SetVectorParameterValue(TEXT("Rise"),FLinearColor((C.Feet.Y-C.At.Y)/Scale,C.Size.Y/Scale,Floor/Range,
            FMath::Tan(FMath::DegreesToRadians(Elevation))/Range));
        Cutout->SetVectorParameterValue(TEXT("Step"),FLinearColor(C.Cell.Z*Scale/C.Size.X,C.Cell.W*Scale/C.Size.Y,0,0));
        FCanvasTileItem Tile(FVector2D(C.At),Cutout->GetRenderProxy(),FVector2D(C.Size),
            FVector2D(C.Cell.X,C.Cell.Y),FVector2D(C.Cell.X+C.Cell.Z,C.Cell.Y+C.Cell.W));
        Canvas->DrawItem(Tile);
    }
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
}
