#include "SnowScene.h"
#if !UE_BUILD_SHIPPING
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"

void ASnowWalker::DrillTick(APlayerController& PC,double Dt,QuietNight::Input Keys)
{
    using Button=SpillwayPad;
    const auto& P=Pads.One;
    const auto& Q=Pads.Two;
    if (Q.Pressed&Button::Menu)
    {
        Second=!Second;
        Drill.Cat.Strike=Drill.Cat.Buffer=0;
        Drill.Cat.Streak=0;
        for (auto& M : Drill.Mobs) M.Last=-1;
    }
    if (Keys.Retry)
    {
        int Gear=Drill.Gear;
        Drill={};
        Drill.Gear=Gear;
        return;
    }
    auto Press=[&](FKey K){ return PC.WasInputKeyJustPressed(K); };
    const bool Native=P.Device || Q.Device;
    if (Keys.Use || (Native ? P.Pressed&Button::Right : Press(EKeys::Gamepad_RightShoulder))) Drill.Pending=1;
    if (Press(EKeys::Q) || (Native ? P.Pressed&Button::Left : Press(EKeys::Gamepad_LeftShoulder))) Drill.Pending=-1;
    Spillway::Input One{{Keys.X,Keys.Y},Keys.Alt || PC.IsInputKeyDown(EKeys::F) ||
        (Native ? P.Held&Button::X : PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Left)),
        Keys.Bag || Press(EKeys::SpaceBar)};
    Spillway::Input Two{{std::abs(Q.Horizontal)>.2 ? Q.Horizontal : 0.,std::abs(Q.Vertical)>.2 ? Q.Vertical : 0.},
        bool(Q.Held&Button::X),bool(Q.Pressed&Button::B)};
    const auto Was=Drill;
    Drill.Advance(Dt,One,Two,Second);
    double Close=std::clamp((655-Drill.Gap(Drill.Jack.At,Drill.Cat.At))/445,0.,1.);
    Zoom+=(1+.14*Close-Zoom)*(1-exp(-3*Dt));
    auto Sound=[&](int Index,float Pitch) { UGameplayStatics::PlaySound2D(this,PumpEffects[Index],.54f,Pitch); };
    if (Drill.Jack.Dodge>Was.Jack.Dodge || Drill.Cat.Dodge>Was.Cat.Dodge) Sound(1,.84f);
    if (Drill.Jack.Strike && !Was.Jack.Strike) Sound(1,1.38f-.17f*Drill.Gear);
    if (Drill.Jack.Streak>Was.Jack.Streak) Sound(2,1.23f-.18f*Drill.Gear);
    if (Drill.Cat.Streak>Was.Cat.Streak) Sound(4,1.46f);
    if (Drill.Jack.Hurt>Was.Jack.Hurt || Drill.Cat.Hurt>Was.Cat.Hurt) Sound(3,.94f);
    if (Drill.Links>Was.Links) Sound(5,1.24f);
}

void ASnowWalker::DrillTest(APlayerController& PC)
{
    const int Frame=DrillStep;
    auto Key=[&](int At,FKey K) {
        if (Frame==At || Frame==At+1)
            PC.InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,
                Frame==At ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
    };
    auto Require=[&](bool Good) {
        if (!Good)
        {
            UE_LOG(LogTemp,Error,TEXT("Spillway input failed at %d, menu %d drill %d pair %d, X %.1f %.1f, hits %d %d"),
                Frame,int(Menu),int(InDrill),int(Second),Drill.Jack.At.X,Drill.Cat.At.X,Drill.Jack.Streak,Drill.Cat.Streak);
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
    };
    if (Frame==10) { Require(Menu); PausedAt=Night.Time; }
    if (Frame==54) Require(InDrill && Second && Drill.Jack.At.X>600 && Drill.Cat.At.X<917);
    if (Frame==83) Require(Drill.Jack.Streak==1 && Drill.Cat.Streak==1);
    if (Frame==225) Require(Drill.Links==1 && Drill.Together>0);
    if (Frame==311) Require(Drill.Gear==3 && Drill.Jack.Streak==4);
    if (!GIsDumpingMovie && (Frame==73 || Frame==149 || Frame==225 || Frame==306 || Frame==336))
        FScreenshotRequest::RequestScreenshot(TEXT("Spillway"),false,true);
    if (Frame==347) Require(Drill.Jack.At.X>739);
    if (Frame==355) Require(!Second && Drill.Time>5);
    Key(360,EKeys::R);
    if (Frame==366) Require(Drill.Time<.15 && !Drill.Jack.Streak && Drill.Gear==3);
    Key(374,EKeys::Tab);
    Key(380,EKeys::F);
    if (Frame==382)
    {
        if (InDrill || Menu || InRoom || Slot.ConfirmNew || Night.Time!=PausedAt || Night.Scene!=QuietNight::Prologue)
            return Require(false);
        UE_LOG(LogTemp,Display,TEXT("Spillway test passed (two devices, four takes, AI handoff, chapter untouched)"));
        FPlatformMisc::RequestExit(false);
    }
}

void ASnowHUD::DrawDrill(const ASnowWalker& W)
{
    if (!DrillArt.Num())
        for (auto Name : {TEXT("DrillSword"),TEXT("DrillMace"),TEXT("DrillGreatsword"),TEXT("DrillWarhammer"),
                          TEXT("DrillDuchess"),TEXT("DrillCindermaw"),TEXT("DrillBellcap"),TEXT("Spillway"),TEXT("DrillHUD")})
            DrillArt.Add(Painting(Name));
    const auto& G=W.Drill;
    const bool Pair=W.Second;
    const float S=FMath::Min(Canvas->SizeX/1672.f,Canvas->SizeY/941.f);
    const float L=(Canvas->SizeX-1672*S)/2, Top=(Canvas->SizeY-941*S)/2;
    const FLinearColor Gold(1,.61,.13), Ice(.14,.92,1), White(1,.91,.75), Ink(.003,.004,.014,.92);
    const float Z=W.Zoom, K=S*Z, X0=L+800*(S-K), Y0=Top+441*(S-K);
    DrawTexture(DrillArt[7],L,Top,1672*S,941*S,800*(Z-1)/(1672*Z),441*(Z-1)/(941*Z),1/Z,1/Z);
    auto Soft=[&](float X,float Y,float Width,float Height,FLinearColor C) {
        DrawTexture(Art[4],X0+(X-Width/2)*K,Y0+(Y-Height/2)*K,Width*K,Height*K,0,0,1,1,C);
    };
    auto Line=[&](float X,float Y,float A,float B,float Width,FLinearColor C) {
        DrawLine(X0+X*K,Y0+Y*K,X0+A*K,Y0+B*K,C,Width*K);
    };
    auto Ring=[&](float X,float Y,float R,float Width,FLinearColor C) {
        for (int J=0; J<44; ++J)
        {
            double A=J*PI/22, B=(J+1)*PI/22;
            Line(X+R*cos(A),Y+.588*R*sin(A),X+R*cos(B),Y+.588*R*sin(B),Width,C);
        }
    };
    auto Facing=[](Spillway::Point V){ return (int(std::round(4*atan2(V.X,V.Y)/PI))+8)%8; };
    auto Sprite=[&](int Sheet,int Cell,int Rows,float X,float Y,float Scale,FLinearColor Tint=FLinearColor::White) {
        DrawTexture(DrillArt[Sheet],X0+(X-96*Scale)*K,Y0+(Y-137*Scale)*K,192*Scale*K,192*Scale*K,
            Cell%16/16.f,float(Cell/16)/Rows,1.f/16,1.f/Rows,Tint);
    };
    auto Hero=[&](const Spillway::Player& P,int Kind,FLinearColor C) {
        bool Cat=Kind==4;
        float X=P.At.X,Y=P.At.Y;
        const auto& T=Spillway::Takes[Kind];
        int Frame=5-std::abs(int(G.Time*7)%10-5);
        if (P.Dodge) Frame=36+int(12*(1-P.Dodge/Spillway::DodgeTime));
        else if (P.Strike) Frame=P.Strike<T.Contact ? 20+int(6*P.Strike/T.Contact) :
            26+int(10*(P.Strike-T.Contact)/(T.End-T.Contact));
        else if (P.Running) Frame=6+int(P.Distance*14/(Cat ? 109 : 118))%14;
        if (P.Hurt) Soft(X,Y-38,165,154,{1,.06,.03,float(P.Hurt*1.9)});
        Sprite(Kind,48*Facing(P.Look)+Frame,24,X,Y,Cat ? 1.17f : 1.54f);
        float H=Y-(Cat ? 114 : 139)-(P.Dodge ? 13 : 0);
        for (int Width : {7,3})
            for (int D : {-1,1})
                for (int B : {-1,1})
                    Line(X,H+9*B,X+7*D,H,Width,Width==7 ? Ink : C);
    };
    struct Actor { Spillway::Point At; int Index; };
    Actor Actors[9]={{G.Jack.At,-2},{G.Cat.At,-1}};
    for (int I=0; const auto& E : G.Mobs)
    {
        float X=E.At.X,Y=E.At.Y,R=G.Radius(I);
        Actors[I+2]={E.At,I};
        Soft(X,Y,112,39,Ink);
        if (E.Pulse<G.Warning || E.Burst>0)
        {
            FLinearColor C=I<5 ? FLinearColor(1,.23,.06) : FLinearColor(.85,.22,1);
            Ring(X,Y,R,6,Ink);
            Ring(X,Y,R,3,C);
            if (E.Pulse<G.Warning) Ring(X,Y,R*(1-E.Pulse/G.Warning),2,White);
            else { C.A=.48; Soft(X,Y,2*R,1.2f*R,C); }
        }
        ++I;
    }
    for (int I : {0,1})
    {
        auto P=Actors[I].At;
        Soft(P.X,P.Y,138,52,Ink);
        Ring(P.X,P.Y,39,5,Ink);
        Ring(P.X,P.Y,39,2,I ? Ice : Gold);
    }
    std::stable_sort(Actors,Actors+9,[](auto A,auto B){ return A.At.Y<B.At.Y; });
    for (auto A : Actors)
    {
        if (A.Index==-2) { Hero(G.Jack,G.Gear,Gold); continue; }
        if (A.Index==-1) { Hero(G.Cat,4,Ice); continue; }
        const auto& E=G.Mobs[A.Index];
        bool Cap=A.Index>=5;
        auto Target=G.Gap(A.At,G.Jack.At)<G.Gap(A.At,G.Cat.At) ? G.Jack.At : G.Cat.At;
        int Frame=E.Flash>0 ? 10+int((.46-E.Flash)*13) : int(G.Time*8+A.Index*3)%10;
        if (Cap && E.Pulse<1) Frame=10+int(6*(1-E.Pulse));
        auto Covers=[&](auto P) {
            return A.At.Y>=P.Y && A.At.Y-P.Y<63 && std::abs(A.At.X-P.X)<61;
        };
        float Alpha=Covers(G.Jack.At) || Covers(G.Cat.At) ? .42f : 1.f;
        Sprite(Cap ? 6 : 5,Cap ? Frame : 16*Facing(G.To(A.At,Target))+Frame,Cap ? 1 : 8,
            A.At.X,A.At.Y,1.16f,{1,1,1,Alpha});
        if (E.Flash>0)
        {
            float V=E.Flash/.46;
            Soft(A.At.X,A.At.Y-33,104,86,{1,.52,.13,V*.84f});
            for (int J=0; J<9; ++J)
            {
                float X=A.At.X+cos(7*J)*(73-47*V),Y=A.At.Y-39+sin(7*J)*(61-47*V);
                Line(X,Y,X+7*V*cos(7*J),Y+7*V*sin(7*J),3*V,White);
            }
        }
    }
    DrawTexture(DrillArt[8],L,Top,1672*S,941*S,0,0,1,1);
    auto Text=[&](FString Str,float X,float Y,float Size,FLinearColor C) {
        auto* Font=GEngine->GetLargeFont();
        float Width,Height;
        GetTextSize(Str,Width,Height,Font,1);
        float Scale=S*Size/Height;
        float Left=L+S*X-Width*Scale/2, Up=Top+S*Y-Size*S/2;
        DrawText(Str,Ink,Left+S,Up+2*S,Font,Scale);
        DrawText(Str,C,Left,Up,Font,Scale);
    };
    const TCHAR* Names[]={TEXT("Sword"),TEXT("Mace"),TEXT("Greatsword"),TEXT("Warhammer")};
    Text(Names[G.Gear],245,851,30,White);
    Text(Pair ? TEXT("Player 2") : TEXT("Companion"),1427,851,30,White);
    Text(FString::Printf(TEXT("x%d"),G.Jack.Streak),325,806,27,Gold);
    if (Pair) Text(FString::Printf(TEXT("x%d"),G.Cat.Streak),1347,806,27,Ice);
    Text(FString::Printf(TEXT("x%d"),G.Links),915,853,25,White);
    Text(W.Pad ? TEXT("LB / RB   Gear") : TEXT("Q / E   Gear"),225,904,23,Gold);
    Text(W.Pad ? TEXT("Stick   Move     X   Strike     B   Dodge") : TEXT("WASD   Move     F   Strike     Space   Dodge"),535,904,23,White);
    Text(Pair ? TEXT("Stick   Move     X   Pounce     B   Dodge") : TEXT("Use a second controller to play as Duchess"),1137,904,23,White);
    Text(Pair ? TEXT("Menu   Leave") : TEXT("Menu   Join"),1463,904,23,Ice);
    Text(G.Together ? TEXT("Team stun!") : TEXT("Teamwork"),836,919,22,Ice);
    Text(W.Pad ? TEXT("Y    Reset       Menu    Rooms") : TEXT("R    Reset       Tab    Rooms"),1475,86,23,White);
    Text(Pair ? TEXT("Hit the same target together to stun the room.") :
        TEXT("Strike before the rings burst."),836,53,26,White);
}
#endif
