#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Colony/ColonyParams.h"
#include "FormicidaeHUD.generated.h"

class UColonySession;
class UColonyViewSwitcher;

// Draws every 2D screen of the game on the canvas: launch menu, exploration overlay and the colony
// view. The colony view is a plain screen, not a second 3D scene, so switching to it moves no camera.
UCLASS()
class FORMICIDAE_API AFormicidaeHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

    // Returns true when the click landed on a button, so the world must not also react to it.
    bool HandleClick(float X, float Y);

private:
    enum class EAction : uint8
    {
        NewColony,
        Continue,
        Settings,
        Quit,
        Back,
        Start,
        Adjust,
        EnterColony,
        ExitColony,
        BuildNursery,
        ToggleEggs,
        ToMenu
    };

    enum class EScreen : uint8
    {
        Main,
        NewColony,
        Settings
    };

    struct FButton
    {
        float X = 0.f;
        float Y = 0.f;
        float W = 0.f;
        float H = 0.f;
        EAction Action = EAction::Back;
        int32 Param = 0;
        int32 Delta = 0;
        bool bEnabled = true;
    };

    void DrawMenu(UColonySession* Session);
    void DrawNewColonyScreen();
    void DrawSettingsScreen();
    void DrawTopBar(bool bColonyView);
    void DrawExploration();
    void DrawInspector(AActor* Target);
    void DrawSelectionRing(AActor* Target);
    void DrawColonyView();

    void DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale = 1.2f);
    void DrawLabelCentered(const FString& Text, float CenterX, float Y, const FLinearColor& Color, float Scale = 1.2f);
    void DrawButton(const FString& Label, float X, float Y, float W, float H, EAction Action,
        bool bEnabled = true, int32 Param = 0, int32 Delta = 0, float Scale = 1.3f);
    void AdjustParam(int32 Param, int32 Delta);
    void Execute(const FButton& Button);

    TArray<FButton> Buttons;
    EScreen Screen = EScreen::Main;
    FColonyNewGameParams Draft;

    float ScreenW = 0.f;
    float ScreenH = 0.f;
    float MouseX = -1.f;
    float MouseY = -1.f;

    bool bHasSaveCached = false;
    double LastSaveCheck = -100.0;
};
