#pragma once

#include "CoreMinimal.h"

class UProceduralMeshComponent;
struct FMeshDescription;

namespace Foundry
{
struct SIGNALFOUNDRY_API FMeshSection
{
    void Plate(FVector Center, FVector Size, double Corner = 2.0, double Yaw = 0.0);
    void Disc(FVector Center, double Radius, double Height, int32 Sides = 24);
    void Reset();
    void Upload(UProceduralMeshComponent* Mesh, int32 Index, bool bSameTopology = false) const;
    void AppendTo(FMeshDescription& Mesh, FName Slot) const;
    bool IsEmpty() const { return Vertices.IsEmpty(); }

private:
    void Prism(TArrayView<const FVector2D> Outline, FVector Center, double Height,
        double Bevel, double Yaw);
    void Face(TArrayView<const FVector> Points);
    TArray<FVector> Vertices;
    TArray<FVector> Normals;
    TArray<int32> Indices;
};
}
