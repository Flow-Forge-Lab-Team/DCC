#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "ChapterSlot.h"
#include "NightExercise.h"
#include "PumpExercise.h"
#include "PumpGallery.h"
#include "SpillwayPads.h"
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
    ChapterSlot Slot;
    double SavedFor = 0;
    bool Chapter = false;
    TArray<FVector> Tracks;
    double Clock = 0;
    bool Pad = false;
    bool Painted = false;
    PumpRoom Practice;
    bool InRoom = false, Menu = false;
    PumpGallery Drill;
    Equipment PreviewGear;
    SpillwayPads Pads;
    bool InDrill=false, Second=false;
    bool Sprint=false, CatSprint=false;
    const CastLine* RoomLine=nullptr;
    double FocusX = 1200, FocusY = 680, Zoom = 1;
private:
    UPROPERTY() TObjectPtr<class UAudioComponent> Machinery;
    UPROPERTY() TObjectPtr<class UAudioComponent> RoomAudio;
    UPROPERTY() TArray<TObjectPtr<class USoundWave>> PumpEffects;
    UPROPERTY() TArray<TObjectPtr<class USoundWave>> DrillEffects;
    UPROPERTY() TObjectPtr<class UAudioComponent> Disaster;
    UPROPERTY() TObjectPtr<class UAudioComponent> Ambience;
    UPROPERTY() TArray<TObjectPtr<class USoundWave>> Effects;
    UPROPERTY() TObjectPtr<class USoundWave> StepSound;
    UPROPERTY() TObjectPtr<class USoundWave> LandSound;
    UPROPERTY() TObjectPtr<class UAudioComponent> SpeechAudio;
    const CastLine* Speaking=nullptr;
    double CaptionTime=0;
    bool VoicePaused=false;
    void UpdateVoice(double Dt);
    void EnterDrill();
    void StartMachinery();
    bool PumpTick(APlayerController& PC,double Dt,QuietNight::Input& Keys);
    void SetSecond(bool Enabled);
    void DrillTick(APlayerController& PC,double Dt,QuietNight::Input Keys);
#if !UE_BUILD_SHIPPING
    void DrillTest(APlayerController& PC);
    void StrikeTest(APlayerController& PC,QuietNight::Input& Keys,double& Dt);
    int GalleryStep=0, Journey=0;
    void GalleryTest(APlayerController& PC, QuietNight::Input& Keys);
    int DrillStep=0;
    double PausedAt=0;
    PumpExercise PumpRoute;
    PumpRoom::Input Expected;
    double TrialTime = 0, ChapterTime = 0, WinTime = 0;
    int MenuStep = 0;
    int PumpShot = -1;
    void Exercise(APlayerController& PC);
    NightExercise Route;
    int LastShot = -1;
    int TreeShot = 0;
    bool LiftShot=false, GrateShot=false;
    double Done = 0;
    int Trial = -3;
    double Since = 0;
#endif
};

UCLASS()
class ASnowHUD : public AHUD
{
    GENERATED_BODY()
public:
    ASnowHUD();
    void BeginPlay() override;
    void Tick(float Delta) override;
    void DrawHUD() override;
    TArray<FVector2f> Flying;
    static FVector3f Framing(const ASnowWalker& Walker,float Width,float Height);
    void DrawTexture(UTexture* Texture,float X,float Y,float W,float H,float U,float V,float DU,float DV,
                     FLinearColor Color=FLinearColor::White,EBlendMode Mode=BLEND_Translucent,float Scale=1,
                     bool ScalePosition=false,float Angle=0,FVector2D Pivot=FVector2D::ZeroVector);
    void DrawRect(FLinearColor Color,float X,float Y,float W,float H) { if (Shows()) Super::DrawRect(Color,X,Y,W,H); }
    void DrawLine(float X,float Y,float ToX,float ToY,FLinearColor Color,float Width=0)
        { if (Shows()) Super::DrawLine(X,Y,ToX,ToY,Color,Width); }
    void DrawText(const FString& Text,FLinearColor Color,float X,float Y,UFont* Font=nullptr,float Scale=1)
        { if (Shows()) Super::DrawText(Text,Color,X,Y,Font,Scale); }
private:
    bool Shows() const { return !Staged || Staging!=Interface; }
    UPROPERTY() TObjectPtr<class AStage> Set;
    UPROPERTY() TObjectPtr<UTexture2D> StrikeDust[4];
    TArray<FFloat16> Sparks[4];
    bool Staged=false, Staging=false, Interface=false;
    void DrawPump(const ASnowWalker& Walker);
    void DrawDrill(const ASnowWalker& Walker);
    TArray<uint8> TurnFrames, HeavyFrames;
    UTexture2D* CityImage(int Frame);
    TArray<uint8> CityData;
    int CityIndex=-1;
    UPROPERTY() TObjectPtr<UTexture2D> CityTexture;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> DrillArt;
    bool CoatArt=false;
    void LoadIllustration(const TCHAR* Name,int Size=0);
    static UTexture2D* Painting(const TCHAR* Name,int Size=0,const TCHAR* Coverage=nullptr);
    TArray<uint8> FightShadows;
    TArray<uint8> Shadows;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Art;
    // Kept apart from Art: the pump view appends to Art at fixed indices.
    UPROPERTY() TObjectPtr<UTexture2D> Hall;
    UPROPERTY() TObjectPtr<UTexture2D> Clerk;
    UPROPERTY() TObjectPtr<UTexture2D> Canopy;
    UPROPERTY() TObjectPtr<UTexture2D> Quay;
    UPROPERTY() TObjectPtr<UTexture2D> Gallery;
    UPROPERTY() TObjectPtr<UTexture2D> Winch;
    UPROPERTY() TObjectPtr<UTexture2D> PumpKeeper;
    UPROPERTY() TObjectPtr<UTexture2D> ThermalWalk;
    UPROPERTY() TObjectPtr<UTexture2D> OilskinWalk;
};
