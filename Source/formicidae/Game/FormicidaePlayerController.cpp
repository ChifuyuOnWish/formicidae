#include "FormicidaePlayerController.h"
#include "ExplorationPawn.h"
#include "FormicidaeHUD.h"
#include "Ant/AntAgent.h"
#include "Ant/AntHome.h"
#include "Ant/FoodSource.h"
#include "Colony/ColonySession.h"
#include "Colony/ColonyViewSwitcher.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"

namespace
{
    constexpr float AntPickPixels = 22.f;
    constexpr float FoodPickPixels = 45.f;
    constexpr float HomePickPixels = 65.f;
}

AFormicidaePlayerController::AFormicidaePlayerController()
{
    bShowMouseCursor = true;
    DefaultMouseCursor = EMouseCursor::Default;
}

void AFormicidaePlayerController::BeginPlay()
{
    Super::BeginPlay();

    FInputModeGameAndUI Mode;
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);
    bShowMouseCursor = true;
}

void AFormicidaePlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    if (InputComponent)
    {
        InputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &AFormicidaePlayerController::ZoomIn);
        InputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &AFormicidaePlayerController::ZoomOut);
    }
}

void AFormicidaePlayerController::ZoomIn()
{
    if (AExplorationPawn* View = GetPawn<AExplorationPawn>())
    {
        View->AddZoom(1.f);
    }
}

void AFormicidaePlayerController::ZoomOut()
{
    if (AExplorationPawn* View = GetPawn<AExplorationPawn>())
    {
        View->AddZoom(-1.f);
    }
}

bool AFormicidaePlayerController::GetGroundUnderCursor(FVector& OutPoint) const
{
    FVector Origin;
    FVector Direction;
    if (!DeprojectMousePositionToWorld(Origin, Direction) || Direction.Z > -KINDA_SMALL_NUMBER)
    {
        return false;
    }

    const double T = -Origin.Z / Direction.Z;
    OutPoint = Origin + Direction * T;
    return true;
}

AActor* AFormicidaePlayerController::PickActorAtCursor(float MouseX, float MouseY) const
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    const FVector2D Mouse(MouseX, MouseY);
    AActor* Best = nullptr;
    double BestScore = 1.0;

    auto Consider = [&](AActor* Actor, float RadiusPixels)
    {
        FVector2D Screen;
        if (!ProjectWorldLocationToScreen(Actor->GetActorLocation(), Screen, false))
        {
            return;
        }
        const double Score = FVector2D::Distance(Screen, Mouse) / RadiusPixels;
        if (Score < BestScore)
        {
            BestScore = Score;
            Best = Actor;
        }
    };

    for (TActorIterator<AAntHome> It(World); It; ++It)
    {
        Consider(*It, HomePickPixels);
    }
    for (TActorIterator<AFoodSource> It(World); It; ++It)
    {
        Consider(*It, FoodPickPixels);
    }
    for (TActorIterator<AAntAgent> It(World); It; ++It)
    {
        Consider(*It, AntPickPixels);
    }
    return Best;
}

void AFormicidaePlayerController::TryEnterColonyAt(float MouseX, float MouseY)
{
    UWorld* World = GetWorld();
    UColonyViewSwitcher* Switcher = World ? World->GetSubsystem<UColonyViewSwitcher>() : nullptr;
    if (!Switcher)
    {
        return;
    }

    const FVector2D Mouse(MouseX, MouseY);
    for (TActorIterator<AAntHome> It(World); It; ++It)
    {
        FVector2D Screen;
        if (ProjectWorldLocationToScreen(It->GetActorLocation(), Screen, false)
            && FVector2D::Distance(Screen, Mouse) <= HomePickPixels)
        {
            Switcher->SetColonyActive(true);
            Selected = nullptr;
            return;
        }
    }
}

void AFormicidaePlayerController::UpdateExplorationInput(float DeltaTime, float MouseX, float MouseY)
{
    AExplorationPawn* View = GetPawn<AExplorationPawn>();
    if (!View)
    {
        return;
    }

    FVector Move = FVector::ZeroVector;
    if (IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up))    { Move.X += 1.0; }
    if (IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down))  { Move.X -= 1.0; }
    if (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right)) { Move.Y += 1.0; }
    if (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left))  { Move.Y -= 1.0; }
    if (!Move.IsNearlyZero())
    {
        View->MovePivot(Move.GetSafeNormal() * KeyPanSpeed * View->GetDistance() * DeltaTime);
    }

    if (WasInputKeyJustPressed(EKeys::RightMouseButton))
    {
        bPanning = GetGroundUnderCursor(GrabPoint);
        bDragged = false;
        PressPosition = FVector2D(MouseX, MouseY);
    }

    if (bPanning && IsInputKeyDown(EKeys::RightMouseButton))
    {
        if (!bDragged && FVector2D::Distance(PressPosition, FVector2D(MouseX, MouseY)) > DragThresholdPixels)
        {
            bDragged = true;
        }
        FVector Now;
        if (bDragged && GetGroundUnderCursor(Now))
        {
            View->MovePivot(GrabPoint - Now);
        }
    }

    if (WasInputKeyJustReleased(EKeys::RightMouseButton))
    {
        if (bPanning && !bDragged)
        {
            TryEnterColonyAt(MouseX, MouseY);
        }
        bPanning = false;
    }
}

void AFormicidaePlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);

    UWorld* World = GetWorld();
    UGameInstance* Instance = GetGameInstance();
    UColonySession* Session = Instance ? Instance->GetSubsystem<UColonySession>() : nullptr;
    UColonyViewSwitcher* Switcher = World ? World->GetSubsystem<UColonyViewSwitcher>() : nullptr;
    AFormicidaeHUD* Hud = GetHUD<AFormicidaeHUD>();

    float MouseX = 0.f;
    float MouseY = 0.f;
    if (!GetMousePosition(MouseX, MouseY))
    {
        bPanning = false;
        return;
    }

    const bool bLeftPressed = WasInputKeyJustPressed(EKeys::LeftMouseButton);
    if (bLeftPressed && Hud && Hud->HandleClick(MouseX, MouseY))
    {
        bPanning = false;
        return;
    }

    if (!Session || !Session->IsPlaying() || !Switcher)
    {
        bPanning = false;
        Selected = nullptr;
        return;
    }

    if (WasInputKeyJustPressed(EKeys::Tab) || WasInputKeyJustPressed(EKeys::SpaceBar))
    {
        Switcher->ToggleView();
    }

    if (Switcher->IsColonyViewActive())
    {
        bPanning = false;
        return;
    }

    if (bLeftPressed)
    {
        Selected = PickActorAtCursor(MouseX, MouseY);
    }
    UpdateExplorationInput(DeltaTime, MouseX, MouseY);
}
