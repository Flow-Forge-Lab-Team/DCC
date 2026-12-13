#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "NightExercise.h"
#include "SnowScene.generated.h"

UCLASS()
class ASnowWalker : public APawn
{
    GENERATED_BODY()
public:
    ASnowWalker();
    void BeginPlay() override;
    void Tick(float Delta) override;
    SnowRescue Story;
    QuietNight Night;
    bool Chapter = false;
    TArray<FVector> Tracks;
    double Clock = 0;
    bool Pad = false;
    bool Painted = false;
private:
    UPROPERTY() TObjectPtr<class UAudioComponent> Disaster;
    UPROPERTY() TObjectPtr<class UAudioComponent> Ambience;
    UPROPERTY() TArray<TObjectPtr<class USoundWave>> Effects;
    UPROPERTY() TObjectPtr<class USoundWave> StepSound;
    UPROPERTY() TObjectPtr<class USoundWave> LandSound;
#if !UE_BUILD_SHIPPING
    void Exercise(APlayerController& PC);
    NightExercise Route;
    int LastShot = -1;
    int Trial = -3;
    double Since = 0;
#endif
};

UCLASS()
class ASnowHUD : public AHUD
{
    GENERATED_BODY()
public:
    void BeginPlay() override;
    void DrawHUD() override;
private:
    TArray<uint8> Shadows;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Art;
};
