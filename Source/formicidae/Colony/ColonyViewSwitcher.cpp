#include "ColonyViewSwitcher.h"
#include "Engine/World.h"

bool UColonyViewSwitcher::IsShown(const UWorld* World)
{
    const UColonyViewSwitcher* Switcher = World ? World->GetSubsystem<UColonyViewSwitcher>() : nullptr;
    return Switcher && Switcher->IsColonyViewActive();
}

bool UColonyViewSwitcher::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer))
    {
        return false;
    }
    const UWorld* World = Cast<UWorld>(Outer);
    return World && World->IsGameWorld();
}
