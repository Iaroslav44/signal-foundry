#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "OpticsModel.h"
#include "FoundryPawn.generated.h"

class UCameraComponent;
class UFoundryTableView;

UCLASS()
class SIGNALFOUNDRY_API AFoundryPawn : public APawn
{
    GENERATED_BODY()

public:
    AFoundryPawn();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void PawnClientRestart() override;
    const optics::Board& GetBoard() const { return Board; }
    int32 GetStation() const { return Station; }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    void BuildStation();
    void SelectFirstMirror();
    void FitCamera();
    void MoveSelection(int32 DeltaX, int32 DeltaY);
    void MoveUp();
    void MoveDown();
    void MoveLeft();
    void MoveRight();
    void Rotate();
    void Click();
    void ResetStation();
    void NextStation();

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UFoundryTableView> Table;

    optics::Board Board;
    optics::Cell Selection{0, 0};
    int32 Station = 0;
    FDelegateHandle ResizeHandle;
    bool bNeedsInitialCameraFit = true;
};
