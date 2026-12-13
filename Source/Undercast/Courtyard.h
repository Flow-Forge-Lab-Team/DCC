#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Rescue.h"
#include "Courtyard.generated.h"

UCLASS()
class ACourtyardMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACourtyardMode();
    void RestartPlayer(AController* Player) override;
    void StartPlay() override;
    void Tick(float Delta) override;
private:
    UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> SnowLayers;
};

UCLASS()
class AWalker : public ACharacter
{
    GENERATED_BODY()
public:
    AWalker();
    void BeginPlay() override;
    void Tick(float Delta) override;
    double Distance() const;
    Rescue Encounter;
private:
    UPROPERTY() TObjectPtr<USceneComponent> Cat;
    UPROPERTY() TObjectPtr<USceneComponent> LeftBoot;
    UPROPERTY() TObjectPtr<USceneComponent> RightBoot;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Arms;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Hands;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Legs;
    float Stride = 0;
#if !UE_BUILD_SHIPPING
    void Exercise(APlayerController& PC);
    double StartTime = 0;
    TArray<double> FrameTimes;
    double LastFrame = 0;
    int Step = 0;
#endif
};

UCLASS()
class ACourtyardHUD : public AHUD
{
    GENERATED_BODY()
public:
    void DrawHUD() override;
};
