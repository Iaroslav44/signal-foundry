#include "FoundryHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "FoundryPawn.h"
#include "GameFramework/PlayerController.h"

void AFoundryHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* PC = GetOwningPlayerController();
    const auto* Rig = PC ? Cast<AFoundryPawn>(PC->GetPawn()) : nullptr;
    if (!Canvas || !Rig || !GEngine) return;

    const optics::Board& Board = Rig->GetBoard();
    UFont* Font = GEngine->GetMediumFont();
    if (CachedStation != Rig->GetStation())
    {
        CachedStation = Rig->GetStation();
        StationTitle = UTF8_TO_TCHAR(Board.Name());
        StationCounter = FString::Printf(TEXT("SIGNAL FOUNDRY   /   %02d OF %02d"),
            CachedStation + 1, optics::LevelCount());
    }
    if (CachedRotations != Board.Moves())
    {
        CachedRotations = Board.Moves();
        RotationCounter = FString::Printf(TEXT("%d %s"), CachedRotations,
            CachedRotations == 1 ? TEXT("TURN") : TEXT("TURNS"));
        float TextHeight;
        GetTextSize(RotationCounter, CounterWidth, TextHeight, Font, 1.0f);
    }
    const float W = Canvas->ClipX;
    const float H = Canvas->ClipY;
    const float Scale = FMath::Clamp(FMath::Min(W / 1152.0f, H / 720.0f), 0.54f, 2.5f);
    const float Margin = 28.0f * Scale;
    const FLinearColor Paper(0.85f, 0.89f, 0.86f);
    const FLinearColor Muted(0.52f, 0.65f, 0.68f);
    const FLinearColor Accent = Board.IsSolved()
        ? FLinearColor(0.26f, 0.97f, 0.78f) : FLinearColor(1.0f, 0.65f, 0.27f);
    const FLinearColor Panel(0.013f, 0.029f, 0.041f, 0.98f);
    DrawRect(Panel, 0, 0, W, 85 * Scale);
    DrawRect(Accent, Margin, 19 * Scale, 3 * Scale, 43 * Scale);
    DrawText(StationCounter, Muted, Margin + 13 * Scale, 15 * Scale, Font, Scale);
    DrawText(StationTitle, Paper, Margin + 12 * Scale, 37 * Scale, GEngine->GetLargeFont(), Scale * 1.22f);
    DrawText(RotationCounter, Paper, W - Margin - CounterWidth * Scale, 44 * Scale, Font, Scale);

    static const FString Goal = TEXT("Connect the amber beam to the cyan receiver.");
    static const FString Online = TEXT("Receiver online");
    static const FString Playing = TEXT("WASD / Arrows  Select     Click / Space  Rotate     R  Reset");
    static const FString Next = TEXT("N  Next station     R  Retry");
    static const FString Replay = TEXT("N  Replay stations     R  Retry");
    const FString& Instructions = Board.IsSolved()
        ? (CachedStation + 1 == optics::LevelCount() ? Replay : Next) : Playing;
    const float Footer = H - 68 * Scale;
    DrawRect(Panel, 0, Footer, W, H - Footer);
    DrawText(Board.IsSolved() ? Online : Goal, Accent, Margin, Footer + 8 * Scale, Font, Scale);
    DrawText(Instructions, Muted, Margin, Footer + 35 * Scale, Font, Scale * 0.92f);
}
