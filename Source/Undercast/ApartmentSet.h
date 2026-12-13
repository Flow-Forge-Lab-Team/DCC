#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Apartment
{
// The origin is on the sill, +X looks out into the street. All dimensions in cm.
inline FLinearColor Color(uint32 RGB)
{
    return FLinearColor::FromSRGBColor(FColor(RGB >> 16, RGB >> 8, RGB));
}

struct FSet
{
    AActor& Owner;
    UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Apartment/M_Finish.M_Finish"));
    UMaterialInterface* Glass = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Apartment/M_Mist.M_Mist"));
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    UMaterialInterface* Finish(uint32 RGB, float Rough = .4, float Glow = 0, bool Wood = false)
    {
        auto* M = UMaterialInstanceDynamic::Create(Master, &Owner);
        M->SetVectorParameterValue(TEXT("Tint"), Color(RGB));
        M->SetVectorParameterValue(TEXT("Glow"), Color(RGB)*Glow);
        M->SetScalarParameterValue(TEXT("Rough"), Rough);
        M->SetScalarParameterValue(TEXT("Wood"), Wood);
        return M;
    }

    UInstancedStaticMeshComponent* Batch(UStaticMesh* Mesh, UMaterialInterface* M, bool Shadow = false)
    {
        auto* Parts = NewObject<UInstancedStaticMeshComponent>(&Owner);
        Parts->SetupAttachment(Owner.GetRootComponent());
        Parts->SetStaticMesh(Mesh);
        Parts->SetMaterial(0,M);
        Parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Parts->SetCastShadow(Shadow);
        Parts->RegisterComponent();
        return Parts;
    }

    // Join successive rings of a surface, sharing normals across the seam.
    void Surface(UMaterialInterface* M, int Sides, int Rows, TFunctionRef<FVector(int,int)> Point)
    {
        TArray<FVector> Vertices, Normals;
        TArray<int32> Indices;
        for (int J = 0; J <= Rows; ++J)
        {
            for (int I = 0; I < Sides; ++I)
            {
                const int Next = (I+1)%Sides;
                const auto Along = Point(Next,J) - Point((I+Sides-1)%Sides,J);
                const auto Across = Point(I,FMath::Min(J+1,Rows)) - Point(I,FMath::Max(J-1,0));
                Normals.Add((Along ^ Across).GetSafeNormal());
                const int A = Vertices.Add(Point(I,J)), B = J*Sides+Next;
                if (J < Rows) Indices.Append({A,A+Sides,B, B,A+Sides,B+Sides});
            }
        }
        auto* Part = NewObject<UProceduralMeshComponent>(&Owner);
        Part->SetupAttachment(Owner.GetRootComponent());
        Part->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,{},{},{},false);
        Part->SetMaterial(0,M);
        Part->RegisterComponent();
    }

    // Rounded rectangular section swept from the front to the back of the case.
    void Case(UMaterialInterface* M, FVector Center, FVector Half, double Radius)
    {
        const double Edge = FMath::Min(.18,Half.X*.8);
        auto Outline = [&](int I, double R) {
            const double A = (I/9 + (I%9)/8.)*HALF_PI;
            return FVector(0,
                (I/9==0 || I/9==3 ? 1:-1)*(Half.Y-Radius)+R*FMath::Cos(A),
                (I/9<2 ? 1:-1)*(Half.Z-Radius)+R*FMath::Sin(A));
        };
        Surface(M,36,7,[&](int I, int J) {
            const double B = FMath::Min(J,7-J)*PI/6;
            const double X = (J<4?-1:1)*(Half.X-Edge*(1-FMath::Cos(B)));
            return Center + FVector(X,0,0) + Outline(I, Radius-Edge*(1-FMath::Sin(B)));
        });
        for (int Sign : {-1,1})
        {
            Surface(M,36,1,[&](int I,int J) {
                const double Scale = (J == (Sign<0)) ? 1. : .0001;
                return Center + FVector(Sign*Half.X,0,0) + Scale*Outline(I,Radius-Edge);
            });
        }
    }
};

inline void Place(UInstancedStaticMeshComponent* Parts, FVector At, FVector Size, FRotator Angle = FRotator::ZeroRotator)
{
    Parts->AddInstance(FTransform(Angle, At, Size/100.));
}

bool Furnish(FSet& Set);
}
