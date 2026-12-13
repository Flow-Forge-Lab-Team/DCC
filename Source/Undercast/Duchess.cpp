#include "Apartment.h"
#include "Listening.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/MemoryReader.h"

namespace
{
// Portrait right, forward and up in the Blender bake, expressed in sill space.
FVector Sill(float X, float Y, float Z)
{
    return {.766044*X-.642788*Y, .642788*X+.766044*Y, Z};
}

bool ReadSection(FArchive& Input, FProcMeshSection& Part, bool Portrait)
{
    int32 Count = 0, Indices = 0;
    Input << Count << Indices;
    if (Input.IsError() || Count <= 0 || Count > 1000000 || Indices <= 0 || Indices%3 ||
        Input.TotalSize()-Input.Tell() < (11LL*Count+Indices)*4) return false;
    Part.ProcVertexBuffer.SetNum(Count);
    for (auto& V : Part.ProcVertexBuffer)
    {
        float P[11];
        Input.Serialize(P,sizeof(P));
        V.Position = Portrait ? FVector(-45,-43,-6.2) + Sill(P[0],P[1],P[2])
                              : FVector(P[0],P[1],P[2]);
        V.Normal = Portrait ? Sill(P[3],P[4],P[5]) : FVector(P[3],P[4],P[5]);
        V.Tangent = FProcMeshTangent((V.Normal ^ FVector::UpVector).GetSafeNormal(),false);
        V.UV0 = {P[6],P[7]};
        V.UV1 = {P[8],P[9]};
        V.UV2 = {P[0],P[1]};
        V.UV3 = {P[2],P[10]};
        Part.SectionLocalBox += V.Position;
    }
    Part.ProcIndexBuffer.SetNumUninitialized(Indices);
    Input.Serialize(Part.ProcIndexBuffer.GetData(),Indices*4LL);
    for (uint32 I : Part.ProcIndexBuffer)
        if (I >= uint32(Count)) return false;
    return !Input.IsError();
}
}

bool AApartment::SeatCast()
{
    auto Load = [&](const TCHAR* File, bool Portrait, std::initializer_list<const TCHAR*> Parts) {
        TArray<uint8> Data;
        if (!FFileHelper::LoadFileToArray(Data, *(FPaths::ProjectContentDir()/File))) return false;
        FMemoryReader Input(Data);
        for (const TCHAR* Name : Parts)
        {
            FProcMeshSection Part;
            auto* Base = LoadObject<UMaterialInterface>(nullptr,
                *FString::Printf(TEXT("/Game/Apartment/M_%s.M_%s"),Name,Name));
            if (!Base || !ReadSection(Input,Part,Portrait)) return false;
            auto* Mesh = NewObject<UProceduralMeshComponent>(this);
            Mesh->SetupAttachment(RootComponent);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCastShadow(Portrait ? Coat.IsEmpty() : FCString::Strcmp(Name,TEXT("Hair")) != 0);
            Mesh->SetBoundsScale(2.f);
            Mesh->SetProcMeshSection(0,Part);
            auto* Material = UMaterialInstanceDynamic::Create(Base,this);
            if (Portrait) Coat.Add(Material);
            else if (FCString::Strcmp(Name,TEXT("Thermal")) == 0) Thermal = Material;
            else if (FCString::Strcmp(Name,TEXT("Linen")) == 0)
                Material->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.26,.24,.25));
            Mesh->SetMaterial(0,Material);
            Mesh->RegisterComponent();
        }
        return Input.AtEnd();
    };
    if (!Load(TEXT("Cast/Duchess.bin"),true,
              {TEXT("Silver"), TEXT("Locks"), TEXT("Iris"), TEXT("Iris"), TEXT("Guard")}) ||
        !Load(TEXT("Cast/Jack.bin"),false,
              {TEXT("Skin"), TEXT("Thermal"), TEXT("Hair"), TEXT("Linen")}) || !Thermal)
        return false;
    Perform(0);
    return true;
}

void AApartment::Perform(double T)
{
    Thermal->SetScalarParameterValue(TEXT("Inhale"),Apartment::Inhale(T));
    const auto P = Apartment::Listen(T);
    for (auto& M : Coat)
    {
        M->SetVectorParameterValue(TEXT("Pose"),FLinearColor(P.Ear,P.Head,P.Breath));
        M->SetVectorParameterValue(TEXT("Expression"),FLinearColor(P.Lid,P.Gaze,P.Head));
    }
}
