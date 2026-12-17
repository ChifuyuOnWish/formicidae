#include "ColonyViewSwitcher.h"
#include "ColonyView.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool UColonyViewSwitcher::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer))
    {
        return false;
    }
    const UWorld* World = Cast<UWorld>(Outer);
    return World && World->IsGameWorld();
}

TStatId UColonyViewSwitcher::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UColonyViewSwitcher, STATGROUP_Tickables);
}

void UColonyViewSwitcher::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);

    const FVector Origin(0.0, 0.0, 100000.0);

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    View = InWorld.SpawnActor<AColonyView>(AColonyView::StaticClass(), Origin, FRotator::ZeroRotator, Params);
    ColonyCamera = InWorld.SpawnActor<ACameraActor>(ACameraActor::StaticClass(),
        Origin + FVector(0.0, -3000.0, 0.0), FRotator(0.0, 90.0, 0.0), Params);

    if (ColonyCamera)
    {
        UCameraComponent* Camera = ColonyCamera->GetCameraComponent();
        Camera->SetProjectionMode(ECameraProjectionMode::Orthographic);
        Camera->SetOrthoWidth(4400.f);
        Camera->bConstrainAspectRatio = false;
    }
}

void UColonyViewSwitcher::ToggleView()
{
    APlayerController* Controller = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    if (!Controller || !ColonyCamera)
    {
        return;
    }

    bColonyActive = !bColonyActive;

    AActor* Target = bColonyActive
        ? static_cast<AActor*>(ColonyCamera.Get())
        : static_cast<AActor*>(Controller->GetPawn());
    if (Target)
    {
        Controller->SetViewTargetWithBlend(Target, 0.25f);
    }

    Controller->SetIgnoreMoveInput(bColonyActive);
    Controller->SetIgnoreLookInput(bColonyActive);

    if (View)
    {
        View->SetViewActive(bColonyActive);
    }
}

void UColonyViewSwitcher::Tick(float DeltaTime)
{
    const APlayerController* Controller = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    if (!Controller)
    {
        return;
    }

    const bool bSwitchDown = Controller->IsInputKeyDown(EKeys::SpaceBar) || Controller->IsInputKeyDown(EKeys::Tab);
    if (bSwitchDown && !bSwitchWasDown)
    {
        ToggleView();
    }
    bSwitchWasDown = bSwitchDown;
}
