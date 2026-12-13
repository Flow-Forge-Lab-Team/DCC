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
    void Frame(bool Detail);
    bool Close = false;
#if !UE_BUILD_SHIPPING
    void Exercise(APlayerController& PC);
    double Start = 0, Last = 0;
    TArray<double> Samples;
    int Step = 0;
    float InitialLight = 0;
    FVector InitialSnow;
    FString PendingShot;
#endif
};
