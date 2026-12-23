#pragma once

#include "CoreMinimal.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Actor.h"
#include "Stage.generated.h"

UCLASS()
class AStage : public AActor
{
    GENERATED_BODY()
public:
    AStage();
    bool Load(const TCHAR* Room);
    void Show(APlayerController& PC,bool On);
    class UCanvas* Open(FIntPoint Size,float Zoom);
    void Close();
    void Flare(int Index,FVector2f Feet,float Height,FLinearColor Color,float Candela,float Reach);
    void Ground(FVector2f Feet) { Stand=Feet; Solid=true; }
    void Release() { Solid=false; }
    void Cut(class UTexture* Sheet,FVector2f At,FVector2f Size,FVector4f Cell);
    static constexpr int Flares=3;
private:
    struct FCutout
    {
        UTexture* Sheet;
        FVector2f At, Size, Feet;
        FVector4f Cell;
    };
    float Relief(FVector2f Pixel) const;
    void Trace(UTextureRenderTarget2D* Target,float Pass);
    UTextureRenderTarget2D* Buffer(ETextureRenderTargetFormat Format,float Gamma);

    UPROPERTY() TObjectPtr<class UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Backdrop;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Bulbs[Flares];
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Lit;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Cutout;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Film;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Paint;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Shape;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Body;
    UPROPERTY() TObjectPtr<UCanvas> Brush;
    FString Loaded;
    TArray<uint16> Heights;
    FIntPoint HeightSize=FIntPoint::ZeroValue, View=FIntPoint::ZeroValue;
    TArray<FCutout> Cutouts;
    FVector2f Stand=FVector2f::ZeroVector, Corner=FVector2f::ZeroVector, Middle=FVector2f::ZeroVector;
    float Zoomed=0, Scale=1;
    bool Solid=false, Shown=false;
};
