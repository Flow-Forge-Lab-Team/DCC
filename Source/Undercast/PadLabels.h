#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SpillwayPads.h"

// Names follow the same physical positions as the extended gamepad inputs.
struct PadLabels
{
    const TCHAR *A, *B, *X, *Y, *LB, *RB, *Menu, *Power;
    static PadLabels For(bool PlayStation)
    {
        if (PlayStation)
            return {TEXT("✕"),TEXT("○"),TEXT("□"),TEXT("△"),TEXT("L1"),TEXT("R1"),TEXT("Options"),TEXT("R2")};
        return {TEXT("A"),TEXT("B"),TEXT("X"),TEXT("Y"),TEXT("LB"),TEXT("RB"),TEXT("Menu"),TEXT("RT")};
    }
    static PadLabels Current() { return For(SpillwayPad::CurrentPlayStation()); }

    // Keep the font's advances for centering and fitting. Its fallback
    // shapes are too small to distinguish at the shared camera distance.
    template<class HUD>
    static void Draw(HUD& Hud,const FString& Text,FLinearColor Color,float Left,float Top,
                     UFont* Font,float Scale,bool Shadow=false)
    {
        int Start=0;
        float Cursor=Left;
        for (int I=0; I<Text.Len(); ++I)
        {
            TCHAR Shape=Text[I];
            if (Shape!=TEXT('✕') && Shape!=TEXT('○') && Shape!=TEXT('□') && Shape!=TEXT('△')) continue;
            if (I>Start) Hud.DrawText(Text.Mid(Start,I-Start),Color,Cursor,Top,Font,Scale);
            Start=I+1;
            float Width,Slot,Height;
            Hud.GetTextSize(Text.Mid(I,1),Slot,Height,Font);
            Hud.GetTextSize(Text.Left(Start),Width,Height,Font);
            Cursor=Left+Width*Scale;
            float CX=Cursor-.5f*Slot*Scale,CY=Top+.51f*Height*Scale;
            float R=.33f*Height*Scale, Pen=FMath::Max(1.6f,.31f*R);
            FLinearColor Tint=Shadow ? Color : Shape==TEXT('✕') ? FLinearColor(.21,.65,1) :
                Shape==TEXT('○') ? FLinearColor(1,.26,.19) : Shape==TEXT('□') ? FLinearColor(1,.38,.76) : FLinearColor(.25,1,.67);
            auto Line=[&](float U,float V,float ToU,float ToV) {
                Hud.DrawLine(CX+U*R,CY+V*R,CX+ToU*R,CY+ToV*R,Tint,Pen);
            };
            if (Shape==TEXT('✕'))
            {
                Line(-.88,-.88,.88,.88);
                Line(-.88,.88,.88,-.88);
            }
            else if (Shape==TEXT('□'))
                for (int D : {-1,1})
                {
                    Line(-1,D,1,D);
                    Line(D,-1,D,1);
                }
            else if (Shape==TEXT('△'))
            {
                Line(-1.08,.85,0,-1.06);
                Line(0,-1.06,1.08,.85);
                Line(1.08,.85,-1.08,.85);
            }
            else for (int J=0; J<20; ++J)
                Line(cos(J*PI/10),sin(J*PI/10),cos((J+1)*PI/10),sin((J+1)*PI/10));
        }
        if (!Start) Hud.DrawText(Text,Color,Left,Top,Font,Scale);
        else if (Start<Text.Len()) Hud.DrawText(Text.Mid(Start),Color,Cursor,Top,Font,Scale);
    }
};
