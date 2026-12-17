#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ColonyViewSwitcher.generated.h"

// Which view the player is looking at. The colony view is a 2D screen overlay drawn by the HUD,
// so switching views never moves a camera and the simulation keeps running either way.
UCLASS()
class FORMICIDAE_API UColonyViewSwitcher : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

    // True when the colony screen is covering the world. Debug text drawn in world space shows through it.
    static bool IsShown(const UWorld* World);

    void ToggleView() { bColonyActive = !bColonyActive; }
    void SetColonyActive(bool bActive) { bColonyActive = bActive; }
    bool IsColonyViewActive() const { return bColonyActive; }

private:
    bool bColonyActive = false;
};
