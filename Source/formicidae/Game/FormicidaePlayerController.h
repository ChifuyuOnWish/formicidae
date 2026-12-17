#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "FormicidaePlayerController.generated.h"

class AExplorationPawn;
class AFormicidaeHUD;

UCLASS()
class FORMICIDAE_API AFormicidaePlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    AFormicidaePlayerController();

    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DeltaTime) override;

    AActor* GetSelected() const { return Selected.Get(); }
    void ClearSelection() { Selected = nullptr; }

    UPROPERTY(EditAnywhere, Category = "Input")
    float KeyPanSpeed = 1.2f;

    UPROPERTY(EditAnywhere, Category = "Input")
    float DragThresholdPixels = 6.f;

private:
    void ZoomIn();
    void ZoomOut();

    bool GetGroundUnderCursor(FVector& OutPoint) const;
    AActor* PickActorAtCursor(float MouseX, float MouseY) const;
    void UpdateExplorationInput(float DeltaTime, float MouseX, float MouseY);
    void TryEnterColonyAt(float MouseX, float MouseY);

    TWeakObjectPtr<AActor> Selected;

    bool bPanning = false;
    bool bDragged = false;
    FVector GrabPoint = FVector::ZeroVector;
    FVector2D PressPosition = FVector2D::ZeroVector;
};
