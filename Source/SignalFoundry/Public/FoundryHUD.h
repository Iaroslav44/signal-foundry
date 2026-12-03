#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FoundryHUD.generated.h"

UCLASS()
class SIGNALFOUNDRY_API AFoundryHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    int32 CachedStation = INDEX_NONE;
    int32 CachedRotations = INDEX_NONE;
    FString StationTitle;
    FString StationCounter;
    FString RotationCounter;
    FString Status;
    FString Controls;
};
