#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "ExplorationPawn.generated.h"

class UCameraComponent;

// Fixed-angle, top-down-ish camera for the exploration view. The actor location is the point on the
// ground the camera looks at; the camera sits behind and above it at a constant pitch.
UCLASS()
class FORMICIDAE_API AExplorationPawn : public APawn
{
    GENERATED_BODY()

public:
    AExplorationPawn();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    void MovePivot(const FVector& Delta);
    void AddZoom(float Steps);
    float GetDistance() const { return CurrentDistance; }

    UPROPERTY(EditAnywhere, Category = "Camera")
    float PitchDeg = -55.f;

    UPROPERTY(EditAnywhere, Category = "Camera")
    float MinDistance = 600.f;

    UPROPERTY(EditAnywhere, Category = "Camera")
    float MaxDistance = 3500.f;

    UPROPERTY(EditAnywhere, Category = "Camera")
    float StartDistance = 1600.f;

    UPROPERTY(EditAnywhere, Category = "Camera")
    float ZoomStepFactor = 0.12f;

    UPROPERTY(EditAnywhere, Category = "Camera")
    float PivotLimit = 3500.f;

private:
    void ApplyCamera();

    UPROPERTY()
    TObjectPtr<UCameraComponent> Camera;

    float TargetDistance = 1600.f;
    float CurrentDistance = 1600.f;
};
