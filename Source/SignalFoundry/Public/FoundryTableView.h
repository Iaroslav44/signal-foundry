#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "FoundryGeometry.h"
#include "OpticsModel.h"
#include "FoundryTableView.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class SIGNALFOUNDRY_API UFoundryTableView : public USceneComponent
{
    GENERATED_BODY()

public:
    UFoundryTableView();
    void InitializeMeshes();
    void Build(const optics::Board& Board);
    void ResetOptics(const optics::Board& Board);
    void TurnMirror(const optics::Board& Board, optics::Cell Cell, bool bBeamChanged);
    void Select(optics::Cell Cell);
    void AnimatePacket(float DeltaSeconds);
    optics::Cell CellAtPoint(const FVector& LocalPoint) const;

private:
    FVector Center(optics::Cell Cell, double Z = 0.0) const;
    UProceduralMeshComponent* NewMesh(FName Name, bool bShadows);
    void CacheBeam(const optics::Board& Board);
    void RefreshBeam(const optics::Board& Board);
    void PlaceMirror(const optics::Board& Board, optics::Cell Cell);
    void BuildBladeMesh();

    UPROPERTY()
    TObjectPtr<UMaterialInterface> Surface;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> Emissive;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;
    UPROPERTY(Transient)
    TObjectPtr<UProceduralMeshComponent> Housing;
    UPROPERTY(Transient)
    TObjectPtr<UProceduralMeshComponent> Beam;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> BladeMesh;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> BladePool;
    UPROPERTY(Transient)
    TObjectPtr<UProceduralMeshComponent> Cursor;
    UPROPERTY(Transient)
    TObjectPtr<UProceduralMeshComponent> Packet;

    int32 Columns = 0;
    int32 Rows = 0;
    TArray<int32> BladeAtCell;
    TArray<optics::Cell> MirrorCells;
    optics::Cell Receiver{0, 0};
    TArray<FVector> BeamPoints;
    TArray<float> SegmentEnds;
    Foundry::FMeshSection OuterBeam;
    Foundry::FMeshSection CoreBeam;
    float PacketDistance = 0.0f;
};
