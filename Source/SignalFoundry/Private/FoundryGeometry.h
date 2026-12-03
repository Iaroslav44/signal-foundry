#pragma once

#include "CoreMinimal.h"

class UProceduralMeshComponent;
struct FMeshDescription;

namespace Foundry
{
// Convex machined parts. Faces duplicate their vertices to retain flat bevel normals.
struct FMeshSection
{
    void Plate(FVector Center, FVector Size, double Corner = 2.0, double Yaw = 0.0);
    void Disc(FVector Center, double Radius, double Height, int32 Sides = 24);
    void Upload(UProceduralMeshComponent* Mesh, int32 Index) const;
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
