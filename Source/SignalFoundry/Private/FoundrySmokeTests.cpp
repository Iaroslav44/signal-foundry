#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "FoundryGameMode.h"
#include "FoundryGeometry.h"
#include "FoundryHUD.h"
#include "FoundryMaterials.h"
#include "FoundryPawn.h"
#include "MeshDescription.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshAttributes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFoundryStartupTest, "SignalFoundry.Startup",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFoundryStartupTest::RunTest(const FString& Parameters)
{
    const auto* Mode = GetDefault<AFoundryGameMode>();
    TestTrue(TEXT("Game mode supplies the table pawn"), Mode->DefaultPawnClass == AFoundryPawn::StaticClass());
    TestTrue(TEXT("Game mode supplies the readout"), Mode->HUDClass == AFoundryHUD::StaticClass());

    const TCHAR* Maps = TEXT("/Script/EngineSettings.GameMapsSettings");
    FString ModePath, EntryMap;
    GConfig->GetString(Maps, TEXT("GlobalDefaultGameMode"), ModePath, GEngineIni);
    GConfig->GetString(Maps, TEXT("GameDefaultMap"), EntryMap, GEngineIni);
    TestEqual(TEXT("Startup selects the native game mode"), ModePath, Mode->GetClass()->GetPathName());
    TestTrue(TEXT("Startup map is installed"), FPackageName::DoesPackageExist(EntryMap));

    const TCHAR* MaterialPaths[] = {Foundry::PaintPath, Foundry::EmissivePath};
    for (const TCHAR* Path : MaterialPaths)
    {
        auto* Material = LoadObject<UMaterialInterface>(nullptr, Path);
        if (!TestNotNull(Path, Material)) continue;
        TestTrue(FString::Printf(TEXT("%s exposes its tint"), Path),
            !Foundry::FindTint(Material).IsNone());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFoundryMeshTest, "SignalFoundry.Geometry.Bevel",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFoundryMeshTest::RunTest(const FString& Parameters)
{
    auto* Mesh = NewObject<UProceduralMeshComponent>();
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Foundry::FMeshSection Section;
    Section.Plate(FVector::ZeroVector, FVector(70, 12, 7), 2, 45);
    Section.Disc(FVector(0, 0, 12), 5, 2, 8);
    Section.Upload(Mesh, 0);
    const FProcMeshSection* Data = Mesh->GetProcMeshSection(0);
    if (!TestNotNull(TEXT("Merged section was uploaded"), Data)) return false;
    TestFalse(TEXT("Decorative geometry has no collision"), Data->bEnableCollision);
    TestTrue(TEXT("Contains triangles"), Data->ProcIndexBuffer.Num() >= 3);
    FMeshDescription Description;
    FStaticMeshAttributes Attributes(Description);
    Attributes.Register();
    Section.AppendTo(Description, TEXT("Nickel"));
    TestEqual(TEXT("Shared mesh uses the same triangles as the procedural section"),
        Description.Triangles().Num(), Data->ProcIndexBuffer.Num() / 3);
    for (int32 I = 0; I + 2 < Data->ProcIndexBuffer.Num(); I += 3)
    {
        const FProcMeshVertex& A = Data->ProcVertexBuffer[Data->ProcIndexBuffer[I]];
        const FProcMeshVertex& B = Data->ProcVertexBuffer[Data->ProcIndexBuffer[I + 1]];
        const FProcMeshVertex& C = Data->ProcVertexBuffer[Data->ProcIndexBuffer[I + 2]];
        const FVector Winding = FVector::CrossProduct(C.Position - A.Position, B.Position - A.Position);
        if (FVector::DotProduct(Winding.GetSafeNormal(), A.Normal) < 0.999)
        {
            AddError(FString::Printf(TEXT("Inward or degenerate triangle at index %d"), I));
            return false;
        }
    }
    return true;
}

#endif
