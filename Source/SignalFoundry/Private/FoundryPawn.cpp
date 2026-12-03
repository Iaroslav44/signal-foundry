#include "FoundryPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "FoundryTableView.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"

AFoundryPawn::AFoundryPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    Table = CreateDefaultSubobject<UFoundryTableView>(TEXT("Table"));
    SetRootComponent(Table);
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(RootComponent);
    Camera->ProjectionMode = ECameraProjectionMode::Orthographic;
    Camera->bConstrainAspectRatio = false;
    Camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    const FRotator Look(-71.0, 0.0, 0.0);
    Camera->SetRelativeLocationAndRotation(-Look.Vector() * 1800.0, Look);
    Camera->PostProcessSettings.bOverride_BloomIntensity = true;
    Camera->PostProcessSettings.BloomIntensity = 0.35f;

    auto* KeyLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("KeyLight"));
    KeyLight->SetupAttachment(RootComponent);
    KeyLight->SetMobility(EComponentMobility::Movable);
    KeyLight->SetRelativeRotation(FRotator(-50.0, 32.0, 0.0));
    KeyLight->SetIntensity(3.0f);
    KeyLight->SetLightColor(FLinearColor(1.0f, 0.89f, 0.76f));

    auto* Fill = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("CoolFill"));
    Fill->SetupAttachment(RootComponent);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetRelativeRotation(FRotator(-30.0, 205.0, 0.0));
    Fill->SetIntensity(1.15f);
    Fill->SetCastShadows(false);
    Fill->SetLightColor(FLinearColor(0.53f, 0.72f, 1.0f));
}

void AFoundryPawn::BeginPlay()
{
    Super::BeginPlay();
    Table->InitializeMeshes();
    ResizeHandle = FViewport::ViewportResizedEvent.AddWeakLambda(this,
        [this](FViewport*, uint32) { FitCamera(); });
    BuildStation();
}

void AFoundryPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    FViewport::ViewportResizedEvent.Remove(ResizeHandle);
    Super::EndPlay(Reason);
}

void AFoundryPawn::PawnClientRestart()
{
    Super::PawnClientRestart();
    if (auto* PC = Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor = true;
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Mode);
    }
}

void AFoundryPawn::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindKey(EKeys::Up, IE_Pressed, this, &AFoundryPawn::MoveUp);
    Input->BindKey(EKeys::W, IE_Pressed, this, &AFoundryPawn::MoveUp);
    Input->BindKey(EKeys::Down, IE_Pressed, this, &AFoundryPawn::MoveDown);
    Input->BindKey(EKeys::S, IE_Pressed, this, &AFoundryPawn::MoveDown);
    Input->BindKey(EKeys::Left, IE_Pressed, this, &AFoundryPawn::MoveLeft);
    Input->BindKey(EKeys::A, IE_Pressed, this, &AFoundryPawn::MoveLeft);
    Input->BindKey(EKeys::Right, IE_Pressed, this, &AFoundryPawn::MoveRight);
    Input->BindKey(EKeys::D, IE_Pressed, this, &AFoundryPawn::MoveRight);
    Input->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AFoundryPawn::Rotate);
    Input->BindKey(EKeys::Enter, IE_Pressed, this, &AFoundryPawn::Rotate);
    Input->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AFoundryPawn::Click);
    Input->BindKey(EKeys::R, IE_Pressed, this, &AFoundryPawn::ResetStation);
    Input->BindKey(EKeys::N, IE_Pressed, this, &AFoundryPawn::NextStation);
}

void AFoundryPawn::BuildStation()
{
    Table->Build(Board);
    SelectFirstMirror();
    FitCamera();
}

void AFoundryPawn::SelectFirstMirror()
{
    Selection = {0, 0};
    for (optics::Cell Cell : Board.Path())
    {
        const optics::Tile Tile = Board.At(Cell);
        if (Tile == optics::Tile::Slash || Tile == optics::Tile::Backslash)
        {
            Selection = Cell;
            break;
        }
    }
    Table->Select(Selection);
}

void AFoundryPawn::FitCamera()
{
    const UGameViewportClient* Client = GetWorld()->GetGameViewport();
    if (!Client || !Client->Viewport) return;
    const FIntPoint Size = Client->Viewport->GetSizeXY();
    if (Size.X <= 0 || Size.Y <= 0) return;
    const float Aspect = static_cast<float>(Size.X) / Size.Y;
    Camera->SetOrthoWidth(FMath::Max(Board.Width() * 100.0f + 155.0f,
        (Board.Height() * 100.0f + 165.0f) * Aspect / 0.78f));
    bNeedsInitialCameraFit = false;
}

void AFoundryPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bNeedsInitialCameraFit) FitCamera();
    Table->AnimatePacket(DeltaSeconds);
}

void AFoundryPawn::MoveSelection(int32 DeltaX, int32 DeltaY)
{
    Selection.x = FMath::Clamp(Selection.x + DeltaX, 0, Board.Width() - 1);
    Selection.y = FMath::Clamp(Selection.y + DeltaY, 0, Board.Height() - 1);
    Table->Select(Selection);
}

void AFoundryPawn::MoveUp()    { MoveSelection(0, -1); }
void AFoundryPawn::MoveDown()  { MoveSelection(0, 1); }
void AFoundryPawn::MoveLeft()  { MoveSelection(-1, 0); }
void AFoundryPawn::MoveRight() { MoveSelection(1, 0); }

void AFoundryPawn::Rotate()
{
    const auto PreviousTrace = Board.TraceRevision();
    if (!Board.IsSolved() && Board.Rotate(Selection))
    {
        Table->TurnMirror(Board, Selection, Board.TraceRevision() != PreviousTrace);
    }
}

void AFoundryPawn::Click()
{
    const auto* PC = Cast<APlayerController>(GetController());
    FVector Origin, Ray;
    if (!PC || !PC->DeprojectMousePositionToWorld(Origin, Ray)) return;

    const FTransform& Transform = Table->GetComponentTransform();
    const FVector LocalOrigin = Transform.InverseTransformPosition(Origin);
    const FVector LocalRay = Transform.InverseTransformVector(Ray);
    if (FMath::IsNearlyZero(LocalRay.Z)) return;
    const double Distance = (22.0 - LocalOrigin.Z) / LocalRay.Z;
    if (Distance < 0.0) return;
    const optics::Cell Hit = Table->CellAtPoint(LocalOrigin + LocalRay * Distance);
    if (Hit.x < 0 || Hit.x >= Board.Width() || Hit.y < 0 || Hit.y >= Board.Height()) return;
    Selection = Hit;
    Table->Select(Selection);
    Rotate();
}

void AFoundryPawn::ResetStation()
{
    Board.Load(Station);
    Table->ResetOptics(Board);
    SelectFirstMirror();
}

void AFoundryPawn::NextStation()
{
    if (!Board.IsSolved()) return;
    Station = (Station + 1) % optics::LevelCount();
    Board.Load(Station);
    BuildStation();
}
