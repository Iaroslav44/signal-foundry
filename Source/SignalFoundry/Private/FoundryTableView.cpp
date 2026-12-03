#include "FoundryTableView.h"

#include "Algo/BinarySearch.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FoundryGeometry.h"
#include "FoundryMaterials.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshAttributes.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr double Pitch = 100.0;
constexpr double BeamZ = 28.0;

enum EFinish : int32 { Ink, Enamel, Gunmetal, Nickel, Brass, Glass, Amber, Ice, WhiteHot, FinishCount };
const FLinearColor Finishes[FinishCount] = {
    {0.012f, 0.020f, 0.031f}, {0.027f, 0.063f, 0.085f}, {0.087f, 0.14f, 0.16f},
    {0.38f, 0.50f, 0.52f}, {0.55f, 0.27f, 0.068f}, {0.76f, 0.88f, 0.83f},
    {3.8f, 0.70f, 0.048f}, {0.075f, 2.3f, 1.82f}, {5.0f, 2.8f, 1.04f}
};

struct FAssembly
{
    Foundry::FMeshSection Sections[FinishCount];

    void Upload(UProceduralMeshComponent* Target,
        const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Materials) const
    {
        int32 Slot = 0;
        for (int32 I = 0; I < FinishCount; ++I)
        {
            if (Sections[I].IsEmpty()) continue;
            Sections[I].Upload(Target, Slot);
            Target->SetMaterial(Slot, Materials[I]);
            ++Slot;
        }
        for (; Slot < Target->GetNumSections(); ++Slot) Target->ClearMeshSection(Slot);
    }
};

void MakeBench(FAssembly& A, int32 Columns, int32 Rows)
{
    const double X = Rows * Pitch;
    const double Y = Columns * Pitch;
    A.Sections[Ink].Plate({0, 0, -50}, {5200, 5600, 20}, 12);
    A.Sections[Gunmetal].Plate({0, 0, -21}, {X + 77, Y + 77, 34}, 18);
    A.Sections[Brass].Plate({0, 0, -11}, {X + 80, Y + 80, 3}, 17);
    A.Sections[Enamel].Plate({0, 0, -2}, {X + 73, Y + 73, 14}, 16);
    A.Sections[Ink].Plate({0, 0, 4}, {X + 12, Y + 12, 4}, 7);
    for (const int32 SignX : {-1, 1})
    {
        for (const int32 SignY : {-1, 1})
        {
            const FVector Bolt(SignX * (X / 2 + 20), SignY * (Y / 2 + 20), 5);
            A.Sections[Nickel].Disc(Bolt, 7, 4, 8);
            A.Sections[Ink].Plate(Bolt + FVector(0, 0, 2.2), {7, 1.5, 1}, 0.3, 35);
        }
    }
    for (int32 I = 0; I <= Columns * 2; ++I)
    {
        const double RailY = I * Pitch / 2.0 - Y / 2.0;
        for (const int32 Side : {-1, 1})
        {
            A.Sections[Nickel].Plate({Side * (X / 2 + 17), RailY, 5.4},
                {I % 2 == 0 ? 10.0 : 5.0, 1.6, 1}, 0.3);
        }
    }
}

void MakeFixture(FAssembly& A, FVector P, optics::Tile Tile, optics::Direction Direction)
{
    A.Sections[Enamel].Plate(P + FVector(0, 0, 7), {96, 96, 5}, 5);
    if (Tile == optics::Tile::Empty)
    {
        A.Sections[Gunmetal].Disc(P + FVector(0, 0, 10), 1.8, 1, 8);
        return;
    }
    if (Tile == optics::Tile::Wall)
    {
        A.Sections[Ink].Plate(P + FVector(0, 0, 14), {80, 80, 10}, 8);
        A.Sections[Gunmetal].Plate(P + FVector(0, 0, 26), {75, 75, 21}, 9);
        for (int32 I = -2; I <= 2; ++I)
        {
            A.Sections[Ink].Plate(P + FVector(I * 10, 0, 36.6), {4, 47, 1}, 1);
        }
        return;
    }
    if (Tile == optics::Tile::Slash || Tile == optics::Tile::Backslash)
    {
        A.Sections[Ink].Disc(P + FVector(0, 0, 13), 34, 6);
        A.Sections[Brass].Disc(P + FVector(0, 0, 17), 30, 4);
        A.Sections[Gunmetal].Disc(P + FVector(0, 0, 20), 26, 5);
        return;
    }

    const bool bSource = Tile == optics::Tile::Emitter;
    A.Sections[Gunmetal].Plate(P + FVector(0, 0, 17), {77, 77, 14}, 10);
    A.Sections[Brass].Disc(P + FVector(0, 0, 24), 28, 3);
    A.Sections[Ink].Disc(P + FVector(0, 0, 26), 25, 4);
    A.Sections[bSource ? Amber : Ice].Disc(P + FVector(0, 0, 29), 20, 3);
    A.Sections[Gunmetal].Disc(P + FVector(0, 0, 31), 15, 3);
    A.Sections[bSource ? WhiteHot : Ice].Disc(P + FVector(0, 0, 33), bSource ? 7 : 5, 2);
    if (bSource)
    {
        const double Yaw = 90.0 * static_cast<int32>(Direction);
        const FVector Front = FRotator(0, Yaw, 0).Vector();
        A.Sections[Brass].Plate(P + Front * 28.0 + FVector(0, 0, 24), {25, 12, 9}, 2, Yaw);
    }
}
}

UFoundryTableView::UFoundryTableView()
{
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(Foundry::PaintPath);
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(Foundry::EmissivePath);
    Surface = Paint.Object;
    Emissive = Glow.Object;
}

UProceduralMeshComponent* UFoundryTableView::NewMesh(FName Name, bool bShadows)
{
    auto* Mesh = NewObject<UProceduralMeshComponent>(GetOwner(), Name);
    Mesh->SetupAttachment(this);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(bShadows);
    Mesh->RegisterComponent();
    return Mesh;
}

void UFoundryTableView::InitializeMeshes()
{
    Housing = NewMesh(TEXT("CaseAndFixtures"), true);
    Beam = NewMesh(TEXT("SignalPath"), false);
    Cursor = NewMesh(TEXT("IndexBrackets"), false);
    Packet = NewMesh(TEXT("TravellingPulse"), false);
    const FName SurfaceTint = Foundry::FindTint(Surface);
    const FName GlowTint = Foundry::FindTint(Emissive);
    Materials.Reserve(FinishCount);
    for (int32 I = 0; I < FinishCount; ++I)
    {
        auto* Material = UMaterialInstanceDynamic::Create(I >= Amber ? Emissive.Get() : Surface.Get(), this);
        if (Material) Material->SetVectorParameterValue(I >= Amber ? GlowTint : SurfaceTint, Finishes[I]);
        Materials.Add(Material);
    }
    Beam->SetMaterial(0, Materials[Amber]);
    Beam->SetMaterial(1, Materials[WhiteHot]);
    Beam->SetMaterial(2, Materials[Ice]);
    BuildBladeMesh();

    FAssembly Brackets;
    for (const int32 X : {-1, 1})
    {
        for (const int32 Y : {-1, 1})
        {
            Brackets.Sections[Ice].Plate({X * 43.0, Y * 36.0, 12}, {2.8, 16, 2});
            Brackets.Sections[Ice].Plate({X * 36.0, Y * 43.0, 12}, {16, 2.8, 2});
        }
    }
    Brackets.Upload(Cursor, Materials);

    FAssembly Pulse;
    Pulse.Sections[Amber].Disc({0, 0, 1.8}, 6.8, 2, 16);
    Pulse.Sections[WhiteHot].Disc({0, 0, 3}, 4, 2, 16);
    Pulse.Upload(Packet, Materials);
    auto* Spill = NewObject<UPointLightComponent>(GetOwner(), TEXT("PulseSpill"));
    Spill->SetupAttachment(Packet);
    Spill->SetRelativeLocation(FVector(0, 0, 23));
    Spill->SetMobility(EComponentMobility::Movable);
    Spill->SetCastShadows(false);
    Spill->SetLightColor(FLinearColor(1.0f, 0.38f, 0.065f));
    Spill->SetIntensity(90.0f);
    Spill->SetAttenuationRadius(85.0f);
    Spill->RegisterComponent();
}

void UFoundryTableView::BuildBladeMesh()
{
    FAssembly Blade;
    Blade.Sections[Nickel].Plate({0, 0, 28}, {76, 12, 12}, 3);
    Blade.Sections[Glass].Plate({0, 0, 35}, {66, 5, 3}, 1);
    for (const int32 Side : {-1, 1})
        Blade.Sections[Brass].Disc({Side * 34.0, 0, 35}, 3.4, 3, 8);

    BladeMesh = NewObject<UStaticMesh>(this, TEXT("MirrorBlade"), RF_Transient);
    FMeshDescription Description;
    FStaticMeshAttributes Attributes(Description);
    Attributes.Register();
    for (const EFinish Finish : {Nickel, Glass, Brass})
    {
        const FName Slot = Materials[Finish] ? Materials[Finish]->GetFName() : NAME_None;
        BladeMesh->GetStaticMaterials().Emplace(Materials[Finish].Get(), Slot);
        Blade.Sections[Finish].AppendTo(Description, Slot);
    }
    UStaticMesh::FBuildMeshDescriptionsParams Settings;
    Settings.bFastBuild = true;
    Settings.bBuildSimpleCollision = false;
    Settings.bCommitMeshDescription = false;
    Settings.bMarkPackageDirty = false;
    BladeMesh->BuildFromMeshDescriptions({&Description}, Settings);
}

FVector UFoundryTableView::Center(optics::Cell Cell, double Z) const
{
    return FVector(((Rows - 1) * 0.5 - Cell.y) * Pitch,
        (Cell.x - (Columns - 1) * 0.5) * Pitch, Z);
}

optics::Cell UFoundryTableView::CellAtPoint(const FVector& Point) const
{
    return {FMath::FloorToInt(Point.Y / Pitch + Columns * 0.5),
        FMath::FloorToInt(Rows * 0.5 - Point.X / Pitch)};
}

void UFoundryTableView::Build(const optics::Board& Board)
{
    Columns = Board.Width();
    Rows = Board.Height();
    MirrorCells.Reset();
    BladeAtCell.Init(INDEX_NONE, Columns * Rows);
    FAssembly Case;
    MakeBench(Case, Columns, Rows);
    for (int32 Y = 0; Y < Rows; ++Y)
    {
        for (int32 X = 0; X < Columns; ++X)
        {
            const optics::Cell Cell{X, Y};
            const optics::Tile Tile = Board.At(Cell);
            MakeFixture(Case, Center(Cell), Tile, Board.SourceDirection());
            if (Tile == optics::Tile::Receiver) Receiver = Cell;
            if (Tile == optics::Tile::Slash || Tile == optics::Tile::Backslash)
                BladeAtCell[Y * Columns + X] = MirrorCells.Add(Cell);
        }
    }
    Case.Upload(Housing, Materials);
    Foundry::FMeshSection ReceiverLamp;
    ReceiverLamp.Disc(Center(Receiver, 34), 14, 3);
    ReceiverLamp.Upload(Beam, 2);
    while (BladePool.Num() < MirrorCells.Num())
    {
        auto* Blade = NewObject<UStaticMeshComponent>(GetOwner());
        Blade->SetupAttachment(this);
        Blade->SetMobility(EComponentMobility::Movable);
        Blade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Blade->SetCanEverAffectNavigation(false);
        Blade->SetCastShadow(false);
        Blade->SetStaticMesh(BladeMesh);
        Blade->RegisterComponent();
        BladePool.Add(Blade);
    }
    for (int32 I = 0; I < BladePool.Num(); ++I)
        BladePool[I]->SetVisibility(I < MirrorCells.Num());
    ResetOptics(Board);
}

void UFoundryTableView::PlaceMirror(const optics::Board& Board, optics::Cell Cell)
{
    const int32 Index = BladeAtCell[Cell.y * Columns + Cell.x];
    const double Yaw = Board.At(Cell) == optics::Tile::Slash ? 45.0 : -45.0;
    BladePool[Index]->SetRelativeLocationAndRotation(Center(Cell), FRotator(0, Yaw, 0));
}

void UFoundryTableView::ResetOptics(const optics::Board& Board)
{
    for (optics::Cell Cell : MirrorCells) PlaceMirror(Board, Cell);
    RefreshBeam(Board);
}

void UFoundryTableView::TurnMirror(const optics::Board& Board, optics::Cell Cell, bool bBeamChanged)
{
    PlaceMirror(Board, Cell);
    if (bBeamChanged) RefreshBeam(Board);
}

void UFoundryTableView::CacheBeam(const optics::Board& Board)
{
    BeamPoints.Reset();
    SegmentEnds.Reset();
    PacketDistance = 0.0f;
    const auto& Path = Board.Path();
    if (Path.size() < 2) return;

    BeamPoints.Add(Center(Path.front(), BeamZ));
    for (size_t I = 1; I + 1 < Path.size(); ++I)
    {
        const bool bChangesAxis = (Path[I - 1].x == Path[I].x) != (Path[I].x == Path[I + 1].x);
        if (bChangesAxis) BeamPoints.Add(Center(Path[I], BeamZ));
    }
    FVector End = Center(Path.back(), BeamZ);
    if (Board.At(Path.back()) == optics::Tile::Wall)
    {
        End -= (End - Center(Path[Path.size() - 2], BeamZ)).GetSafeNormal() * 38.0;
    }
    BeamPoints.Add(End);
    BeamPoints[0] += (BeamPoints[1] - BeamPoints[0]).GetSafeNormal() * 32.0;

    float Length = 0.0f;
    for (int32 I = 1; I < BeamPoints.Num(); ++I)
    {
        Length += FVector::Distance(BeamPoints[I - 1], BeamPoints[I]);
        SegmentEnds.Add(Length);
    }
}

void UFoundryTableView::RefreshBeam(const optics::Board& Board)
{
    const int32 PreviousRuns = SegmentEnds.Num();
    CacheBeam(Board);
    OuterBeam.Reset();
    CoreBeam.Reset();
    for (int32 I = 1; I < BeamPoints.Num(); ++I)
    {
        const FVector Delta = BeamPoints[I] - BeamPoints[I - 1];
        const FVector Midpoint = (BeamPoints[I] + BeamPoints[I - 1]) * 0.5;
        const double Yaw = Delta.Rotation().Yaw;
        const double Length = Delta.GetAbsMax();
        OuterBeam.Plate(Midpoint, {Length, 5.2, 3}, 0.5, Yaw);
        CoreBeam.Plate(Midpoint + FVector(0, 0, 2), {Length, 1.4, 1.4}, 0.3, Yaw);
    }
    const bool bSameTopology = PreviousRuns > 0 && PreviousRuns == SegmentEnds.Num();
    OuterBeam.Upload(Beam, 0, bSameTopology);
    CoreBeam.Upload(Beam, 1, bSameTopology);
    if (Beam->IsMeshSectionVisible(2) != Board.IsSolved())
        Beam->SetMeshSectionVisible(2, Board.IsSolved());
    Packet->SetVisibility(!SegmentEnds.IsEmpty(), true);
    AnimatePacket(0.0f);
}

void UFoundryTableView::Select(optics::Cell Cell) { Cursor->SetRelativeLocation(Center(Cell)); }

void UFoundryTableView::AnimatePacket(float DeltaSeconds)
{
    if (SegmentEnds.IsEmpty()) return;
    PacketDistance += DeltaSeconds * 285.0f;
    if (PacketDistance >= SegmentEnds.Last())
        PacketDistance = FMath::Fmod(PacketDistance, SegmentEnds.Last());
    const int32 I = Algo::UpperBound(SegmentEnds, PacketDistance);
    const float Start = I == 0 ? 0.0f : SegmentEnds[I - 1];
    const float Alpha = (PacketDistance - Start) / (SegmentEnds[I] - Start);
    Packet->SetRelativeLocation(FMath::Lerp(BeamPoints[I], BeamPoints[I + 1], Alpha));
}
