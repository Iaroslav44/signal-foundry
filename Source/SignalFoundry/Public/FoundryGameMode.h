#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FoundryGameMode.generated.h"

UCLASS()
class SIGNALFOUNDRY_API AFoundryGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AFoundryGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
};
