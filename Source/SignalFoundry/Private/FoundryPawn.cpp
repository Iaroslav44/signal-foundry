#include "FoundryPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "FoundryTableView.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

AFoundryPawn::AFoundryPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rig"));
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(RootComponent);
    Camera->ProjectionMode = ECameraProjectionMode::Orthographic;
    Camera->bConstrainAspectRatio = false;
    Camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    const FRotator Look(-71.0, 0.0, 0.0);
    Camera->SetRelativeLocationAndRotation(-Look.Vector() * 1800.0, Look);
    Camera->PostProcessSettings.bOverride_BloomIntensity = true;
    Camera->PostProcessSettings.BloomIntensity = 0.35f;

    Table = CreateDefaultSubobject<UFoundryTableView>(TEXT("Table"));
    Table->SetupAttachment(RootComponent);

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
    LoadStation(0);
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

void AFoundryPawn::LoadStation(int32 Index)
{
    const bool bNewStation = Index != Station;
    Station = Index;
    Board = optics::Board(Station);
    Selection = {0, 0};
    for (optics::Cell Cell : Board.Path())
    {
        if (Board.At(Cell) == optics::Tile::Slash || Board.At(Cell) == optics::Tile::Backslash)
        {
            Selection = Cell;
            break;
        }
    }
    if (bNewStation) Table->Build(Board);
    else Table->ResetOptics(Board);
    Table->Select(Selection);
    FitCamera();
}

void AFoundryPawn::FitCamera()
{
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC) return;
    int32 W = 0, H = 0;
    PC->GetViewportSize(W, H);
    if (W <= 0 || H <= 0) return;
    const float Aspect = static_cast<float>(W) / H;
    // Leave space above and below the case for the station readout and input strip.
    const float Width = FMath::Max(Board.Width() * 100.0f + 155.0f,
        (Board.Height() * 100.0f + 165.0f) * Aspect / 0.78f);
    if (!FMath::IsNearlyEqual(Camera->OrthoWidth, Width))
    {
        Camera->SetOrthoWidth(Width);
    }
}

void AFoundryPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    FitCamera();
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
    if (!PC || !PC->DeprojectMousePositionToWorld(Origin, Ray) || FMath::IsNearlyZero(Ray.Z))
        return;

    const FVector LocalOrigin = GetActorTransform().InverseTransformPosition(Origin);
    const FVector LocalRay = GetActorTransform().InverseTransformVectorNoScale(Ray);
    // Intersect the plane of the raised optics, then index directly into the lattice.
    const FVector Point = LocalOrigin + LocalRay * ((22.0 - LocalOrigin.Z) / LocalRay.Z);
    const optics::Cell Hit = Table->CellAtPoint(Point);
    if (Hit.x < 0 || Hit.x >= Board.Width() || Hit.y < 0 || Hit.y >= Board.Height()) return;
    Selection = Hit;
    Table->Select(Selection);
    Rotate();
}

void AFoundryPawn::ResetStation() { LoadStation(Station); }

void AFoundryPawn::NextStation()
{
    if (Board.IsSolved()) LoadStation((Station + 1) % optics::LevelCount());
}
