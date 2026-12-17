#include "ExplorationPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"

AExplorationPawn::AExplorationPawn()
{
    PrimaryActorTick.bCanEverTick = true;

    bUseControllerRotationYaw = false;
    bUseControllerRotationPitch = false;
    bUseControllerRotationRoll = false;

    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Root);
    Camera->bUsePawnControlRotation = false;
    Camera->FieldOfView = 60.f;
}

void AExplorationPawn::BeginPlay()
{
    Super::BeginPlay();

    SetActorLocation(FVector::ZeroVector);
    SetActorRotation(FRotator::ZeroRotator);
    TargetDistance = FMath::Clamp(StartDistance, MinDistance, MaxDistance);
    CurrentDistance = TargetDistance;
    ApplyCamera();
}

void AExplorationPawn::MovePivot(const FVector& Delta)
{
    FVector Location = GetActorLocation() + FVector(Delta.X, Delta.Y, 0.0);
    Location.X = FMath::Clamp(Location.X, -PivotLimit, PivotLimit);
    Location.Y = FMath::Clamp(Location.Y, -PivotLimit, PivotLimit);
    Location.Z = 0.0;
    SetActorLocation(Location);
}

void AExplorationPawn::AddZoom(float Steps)
{
    TargetDistance = FMath::Clamp(TargetDistance * FMath::Pow(1.f + ZoomStepFactor, -Steps), MinDistance, MaxDistance);
}

void AExplorationPawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    CurrentDistance = FMath::FInterpTo(CurrentDistance, TargetDistance, DeltaTime, 10.f);
    ApplyCamera();
}

void AExplorationPawn::ApplyCamera()
{
    const FRotator Rotation(PitchDeg, 0.f, 0.f);
    Camera->SetRelativeRotation(Rotation);
    Camera->SetRelativeLocation(-Rotation.Vector() * CurrentDistance);
}
