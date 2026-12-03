#include "FoundryGeometry.h"

#include "MeshDescription.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshAttributes.h"

namespace Foundry
{
void FMeshSection::Face(TArrayView<const FVector> Points)
{
    const int32 Base = Vertices.Num();
    const FVector Normal = FVector::CrossProduct(Points[1] - Points[0],
        Points[2] - Points[0]).GetSafeNormal();
    for (const FVector& Point : Points)
    {
        Vertices.Add(Point);
        Normals.Add(Normal);
    }
    for (int32 I = 2; I < Points.Num(); ++I)
    {
        Indices.Append({Base, Base + I, Base + I - 1});
    }
}

void FMeshSection::Prism(TArrayView<const FVector2D> Outline, FVector Center,
    double Height, double Bevel, double Yaw)
{
    TArray<FVector, TInlineAllocator<32>> Bottom, Shoulder, Top;
    const double Angle = FMath::DegreesToRadians(Yaw);
    const double Cos = FMath::Cos(Angle), Sin = FMath::Sin(Angle);
    const double LowZ = Center.Z - Height * 0.5;
    const double HighZ = Center.Z + Height * 0.5;
    auto AtHeight = [&](FVector2D P, double Z)
    {
        return FVector(Center.X + Cos * P.X - Sin * P.Y, Center.Y + Sin * P.X + Cos * P.Y, Z);
    };
    const int32 N = Outline.Num();
    FVector2D Incoming = (Outline[0] - Outline[N - 1]).GetSafeNormal();
    for (int32 I = 0; I < N; ++I)
    {
        const FVector2D P = Outline[I];
        const FVector2D Outgoing = (Outline[(I + 1) % N] - P).GetSafeNormal();
        const FVector2D A(-Incoming.Y, Incoming.X);
        const FVector2D B(-Outgoing.Y, Outgoing.X);
        const FVector2D Inset = P + (A + B) * (Bevel / (1.0 + FVector2D::DotProduct(A, B)));
        const FVector Base = AtHeight(P, LowZ);
        Bottom.Add(Base);
        Shoulder.Emplace(Base.X, Base.Y, HighZ - Bevel);
        Top.Add(AtHeight(Inset, HighZ));
        Incoming = Outgoing;
    }
    Face(Top);
    for (int32 I = 0; I < Outline.Num(); ++I)
    {
        const int32 J = (I + 1) % Outline.Num();
        const FVector Side[] = { Bottom[I], Bottom[J], Shoulder[J], Shoulder[I] };
        const FVector Rim[] = { Shoulder[I], Shoulder[J], Top[J], Top[I] };
        Face(Side);
        Face(Rim);
    }
}

void FMeshSection::Plate(FVector Center, FVector Size, double Corner, double Yaw)
{
    const double X = Size.X * 0.5;
    const double Y = Size.Y * 0.5;
    const double C = FMath::Clamp(Corner, 0.05, 0.8 * FMath::Min(X, Y));
    const FVector2D Outline[] = {
        {-X + C, -Y}, {X - C, -Y}, {X, -Y + C}, {X, Y - C},
        {X - C, Y}, {-X + C, Y}, {-X, Y - C}, {-X, -Y + C}
    };
    Prism(Outline, Center, Size.Z, FMath::Min3(1.6, Size.Z * 0.18, C * 0.6), Yaw);
}

void FMeshSection::Disc(FVector Center, double Radius, double Height, int32 Sides)
{
    TArray<FVector2D, TInlineAllocator<32>> Ring;
    for (int32 I = 0; I < Sides; ++I)
    {
        const double Angle = 2.0 * PI * I / Sides;
        Ring.Emplace(Radius * FMath::Cos(Angle), Radius * FMath::Sin(Angle));
    }
    Prism(Ring, Center, Height, FMath::Min(Height * 0.2, Radius * 0.08), 0.0);
}

void FMeshSection::Reset()
{
    Vertices.Reset();
    Normals.Reset();
    Indices.Reset();
}

void FMeshSection::Upload(UProceduralMeshComponent* Mesh, int32 Index, bool bSameTopology) const
{
    if (bSameTopology)
        Mesh->UpdateMeshSection(Index, Vertices, Normals, {}, {}, {});
    else
        Mesh->CreateMeshSection(Index, Vertices, Indices, Normals, {}, {}, {}, false);
}

void FMeshSection::AppendTo(FMeshDescription& Mesh, FName Slot) const
{
    FStaticMeshAttributes Attributes(Mesh);
    const FPolygonGroupID Group = Mesh.CreatePolygonGroup();
    Attributes.GetPolygonGroupMaterialSlotNames()[Group] = Slot;
    auto Positions = Attributes.GetVertexPositions();
    auto Directions = Attributes.GetVertexInstanceNormals();
    auto Tangents = Attributes.GetVertexInstanceTangents();
    auto Signs = Attributes.GetVertexInstanceBinormalSigns();
    auto UVs = Attributes.GetVertexInstanceUVs();
    UVs.SetNumChannels(1);
    TArray<FVertexInstanceID> Corners;
    Corners.Reserve(Vertices.Num());
    for (int32 I = 0; I < Vertices.Num(); ++I)
    {
        const FVertexID Vertex = Mesh.CreateVertex();
        const FVertexInstanceID Corner = Mesh.CreateVertexInstance(Vertex);
        Positions[Vertex] = FVector3f(Vertices[I]);
        Directions[Corner] = FVector3f(Normals[I]);
        FVector Tangent, Bitangent;
        Normals[I].FindBestAxisVectors(Tangent, Bitangent);
        Tangents[Corner] = FVector3f(Tangent);
        Signs[Corner] = 1.0f;
        UVs.Set(Corner, 0, FVector2f::ZeroVector);
        Corners.Add(Corner);
    }
    for (int32 I = 0; I < Indices.Num(); I += 3)
    {
        const FVertexInstanceID Triangle[] = {
            Corners[Indices[I]], Corners[Indices[I + 1]], Corners[Indices[I + 2]]
        };
        Mesh.CreateTriangle(Group, Triangle, nullptr);
    }
}
}
