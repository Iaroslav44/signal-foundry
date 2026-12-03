#include "FoundryGameMode.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "FoundryHUD.h"
#include "FoundryPawn.h"
#include "GameFramework/PlayerStart.h"

AFoundryGameMode::AFoundryGameMode()
{
    DefaultPawnClass = AFoundryPawn::StaticClass();
    HUDClass = AFoundryHUD::StaticClass();
}

void AFoundryGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
    // Entry is also used in standalone, where PIE does not supply a start marker.
    UWorld* World = GetWorld();
    if (!TActorIterator<APlayerStart>(World))
    {
        World->SpawnActor<APlayerStart>(FVector::ZeroVector, FRotator::ZeroRotator);
    }
}
