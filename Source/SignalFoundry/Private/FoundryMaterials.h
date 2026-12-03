#pragma once

#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameters.h"

namespace Foundry
{
inline constexpr TCHAR PaintPath[] = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
inline constexpr TCHAR EmissivePath[] = TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial");

inline FName FindTint(const UMaterialInterface* Material)
{
    if (!Material) return NAME_None;
    TArray<FMaterialParameterInfo> Parameters;
    TArray<FGuid> Ids;
    Material->GetAllVectorParameterInfo(Parameters, Ids);
    for (const FMaterialParameterInfo& Parameter : Parameters)
    {
        if (Parameter.Name == TEXT("Color")) return Parameter.Name;
    }
    // Some engine distributions rename the tint on a single-parameter parent.
    return Parameters.Num() == 1 ? Parameters[0].Name : NAME_None;
}
}
