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
    if (CachedStation != Rig->GetStation() || CachedRotations != Board.Moves())
    {
        CachedStation = Rig->GetStation();
        CachedRotations = Board.Moves();
        StationTitle = UTF8_TO_TCHAR(Board.Name());
        StationCounter = FString::Printf(TEXT("STATION  %02d / %02d"), CachedStation + 1,
            optics::LevelCount());
        RotationCounter = FString::Printf(TEXT("%d  ROTATIONS"), CachedRotations);
        Status = Board.IsSolved() ? TEXT("RECEIVER ONLINE")
            : TEXT("Route the amber beam to the cyan receiver.");
        Controls = TEXT("WASD / Arrows  Select     Click / Space  Rotate     R  Reset");
        if (Board.IsSolved())
        {
            Controls = CachedStation + 1 == optics::LevelCount()
                ? TEXT("N  Replay stations    R  Retry") : TEXT("N  Next station    R  Retry");
        }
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
    UFont* Font = GEngine->GetMediumFont();
    UFont* Big = GEngine->GetLargeFont();
    auto RightText = [&](const FString& Text, float Y, FLinearColor Color)
    {
        float TextWidth = 0.0f, TextHeight = 0.0f;
        GetTextSize(Text, TextWidth, TextHeight, Font, Scale);
        DrawText(Text, Color, W - Margin - TextWidth, Y, Font, Scale);
    };

    DrawRect(Panel, 0, 0, W, 85 * Scale);
    DrawRect(Accent, Margin, 19 * Scale, 3 * Scale, 43 * Scale);
    static const FString Nameplate = TEXT("SIGNAL FOUNDRY");
    DrawText(Nameplate, Muted, Margin + 13 * Scale, 15 * Scale, Font, Scale);
    DrawText(StationTitle, Paper, Margin + 12 * Scale, 37 * Scale, Big, Scale * 1.22f);
    RightText(StationCounter, 17 * Scale, Muted);
    RightText(RotationCounter, 44 * Scale, Paper);

    const bool bCompact = W / Scale < 760;
    const float Footer = H - (bCompact ? 72 : 54) * Scale;
    DrawRect(Panel, 0, Footer, W, H - Footer);
    DrawText(Status, Accent, Margin, Footer + 12 * Scale, Font, Scale);
    if (bCompact)
        DrawText(Controls, Muted, Margin, Footer + 38 * Scale, Font, Scale * 0.92f);
    else
        RightText(Controls, Footer + 12 * Scale, Muted);
}
