#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Apartment.generated.h"

UCLASS()
class AApartment : public APawn
{
    GENERATED_BODY()
public:
    AApartment();
    void BeginPlay() override;
    void Tick(float Delta) override;
private:
    UPROPERTY() TObjectPtr<class UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<class URectLightComponent> TV;
    UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Snow;
    UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> Coat;
    UPROPERTY() TObjectPtr<class URectLightComponent> Bounce;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Thermal;
    bool SeatCast();
    void Perform(double T);
    double StreetStart = 0;
    void Frame(int Index);
    int View = 0;
#if !UE_BUILD_SHIPPING
    bool Flying = false;
    void Inspect(APlayerController& PC, float Delta);
    void Exercise(APlayerController& PC);
    double Start = 0, Last = 0, Seconds = 0;
    double GameMs = 0, RenderMs = 0, GpuMs = 0;
    TArray<double> Samples;
    int Step = 0;
    float InitialLight = 0;
    FVector InitialSnow;
    FString PendingShot;
#endif
};
